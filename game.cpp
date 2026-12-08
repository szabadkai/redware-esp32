#include "game.h"
#include "display_rm67162.h"
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Shared vibrant AMOLED palette (big-endian RGB565)
static constexpr uint16_t C_BLACK      = rgb565BE(0, 0, 0);
static constexpr uint16_t C_NIGHT      = rgb565BE(10, 8, 22);
static constexpr uint16_t C_WHITE      = rgb565BE(255, 255, 255);
static constexpr uint16_t C_CREAM      = rgb565BE(255, 244, 214);
static constexpr uint16_t C_CRIMSON    = rgb565BE(232, 32, 58);
static constexpr uint16_t C_RED_BRIGHT = rgb565BE(255, 68, 78);
static constexpr uint16_t C_GOLD       = rgb565BE(255, 212, 48);
static constexpr uint16_t C_AMBER      = rgb565BE(255, 148, 32);
static constexpr uint16_t C_EMERALD    = rgb565BE(48, 232, 118);
static constexpr uint16_t C_CYAN       = rgb565BE(72, 238, 255);
static constexpr uint16_t C_VIOLET     = rgb565BE(186, 82, 255);
static constexpr uint16_t C_PINK       = rgb565BE(255, 112, 186);
static constexpr uint16_t C_PINE       = rgb565BE(16, 36, 32);
static constexpr uint16_t C_PINE_DARK  = rgb565BE(10, 22, 24);
static constexpr uint16_t C_DIRT       = rgb565BE(54, 34, 28);
static constexpr uint16_t C_DIRT_TOP   = rgb565BE(88, 56, 38);
static constexpr uint16_t C_OUTLINE    = rgb565BE(12, 6, 18);

static inline float randf(float lo, float hi) {
    return lo + ((float)(esp_random() & 0xFFFF) / 65535.0f) * (hi - lo);
}

static inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

void RedWareGame::loadPrefs() {
    Preferences prefs;
    if (prefs.begin("redware", true)) {
        _bestScore  = prefs.getInt("best", 0);
        _flipped180 = prefs.getBool("flip", false);
        prefs.end();
    }
    if (_display && _flipped180) {
        _display->setFlipped180(true);
    }
}

void RedWareGame::saveBestScore() {
    Preferences prefs;
    if (prefs.begin("redware", false)) {
        prefs.putInt("best", _bestScore);
        prefs.end();
    }
}

void RedWareGame::saveFlipPref() {
    Preferences prefs;
    if (prefs.begin("redware", false)) {
        prefs.putBool("flip", _flipped180);
        prefs.end();
    }
}

void RedWareGame::begin(DisplayRM67162* display) {
    _display = display;
    memset(_particles, 0, sizeof(_particles));
    memset(_ripples, 0, sizeof(_ripples));
    memset(&_m, 0, sizeof(_m));
    loadPrefs();
    _phase = GamePhase::TITLE;
    _phaseTime = 0.0f;
    _globalTime = 0.0f;
}

void RedWareGame::startNewRun() {
    _lives      = MAX_LIVES;
    _score      = 0;
    _stageNum   = 1;
    _speedLevel = 0;
    _speedMult  = 1.0f;
    _diffLevel  = 1;
    _bossCycle  = 0;
    _newRecord  = false;
    _lastRegular = MG_TOTAL_COUNT;
    refillDeck();
    startIntermission(false, false, true, true);
}

void RedWareGame::refillDeck() {
    for (int i = 0; i < MG_REGULAR_COUNT; ++i) _deck[i] = (uint8_t)i;
    for (int i = MG_REGULAR_COUNT - 1; i > 0; --i) {
        int j = (int)(esp_random() % (uint32_t)(i + 1));
        uint8_t tmp = _deck[i];
        _deck[i] = _deck[j];
        _deck[j] = tmp;
    }
    // Avoid immediate repeat across deck reshuffle
    if (_lastRegular < MG_REGULAR_COUNT && _deck[0] == (uint8_t)_lastRegular) {
        uint8_t tmp = _deck[0];
        _deck[0] = _deck[MG_REGULAR_COUNT - 1];
        _deck[MG_REGULAR_COUNT - 1] = tmp;
    }
    _deckPos = 0;
}

MicrogameId RedWareGame::pickNextMicrogame() {
    if ((_stageNum % 8) == 0) {
        MicrogameId boss = (_bossCycle & 1) == 0 ? MG_BOSS_WOLF : MG_BOSS_WIDOW;
        _bossCycle++;
        return boss;
    }
    if (_deckPos >= MG_REGULAR_COUNT) {
        refillDeck();
    }
    MicrogameId pick = (MicrogameId)_deck[_deckPos++];
    _lastRegular = pick;
    return pick;
}

void RedWareGame::startIntermission(bool showSpeedUp, bool showBossBanner, bool prevWon, bool wasFirst) {
    _phase          = GamePhase::INTERMISSION;
    _phaseTime      = 0.0f;
    _interSpeedUp   = showSpeedUp;
    _interBossNext  = showBossBanner;
    _interPrevWon   = prevWon;
    _interFirst     = wasFirst;
    _interHealed    = false;

    float baseDur = (showSpeedUp || showBossBanner) ? 1.55f : (wasFirst ? 1.05f : 1.15f);
    _interDur = baseDur / (0.85f + 0.15f * _speedMult);

    if (!wasFirst) {
        if (prevWon) {
            spawnBurst(CANVAS_CX, 64, 24, C_GOLD, C_EMERALD, 35.0f, 115.0f, true, 2);
        } else {
            addShake(5.0f);
            addFlash(C_CRIMSON, 0.14f);
            spawnBurst(CANVAS_CX, 64, 18, C_CRIMSON, C_AMBER, 30.0f, 95.0f, true, 2);
        }
    }
}

void RedWareGame::startMicrogame(MicrogameId id) {
    _phase        = GamePhase::MICROGAME;
    _phaseTime    = 0.0f;
    _curMg        = id;
    _outcome      = Outcome::PENDING;
    _mgTime       = 0.0f;
    _outcomeTime  = 0.0f;
    _callout      = "";
    _isBossStage  = (id >= MG_REGULAR_COUNT);
    _bannerTimer  = (_isBossStage ? 1.05f : 0.78f) / (0.7f + 0.3f * _speedMult);

    memset(&_m, 0, sizeof(_m));
    memset(_particles, 0, sizeof(_particles));
    initMicrogameState();
}

void RedWareGame::resolveOutcome(bool won, const char* callout) {
    if (_outcome != Outcome::PENDING) return;
    _outcome     = won ? Outcome::WON : Outcome::LOST;
    _outcomeTime = 0.0f;
    _callout     = callout ? callout : (won ? "NICE!" : "OOPS!");

    if (won) {
        addFlash(C_WHITE, 0.09f);
        addShake(3.5f);
        spawnBurst(CANVAS_CX, 54, 28, C_GOLD, C_EMERALD, 45.0f, 130.0f, true, 2);
    } else {
        addFlash(C_CRIMSON, 0.16f);
        addShake(6.5f);
        spawnBurst(CANVAS_CX, 54, 24, C_CRIMSON, C_WHITE, 40.0f, 120.0f, true, 2);
    }
}

// ---------- Visual Juice ----------

void RedWareGame::addShake(float amount) {
    if (amount > _shakeMag) _shakeMag = amount;
}

void RedWareGame::addFlash(uint16_t colBE, float dur) {
    _flashCol  = colBE;
    _flashTime = dur;
}

void RedWareGame::addHitstop(float dur) {
    if (dur > _hitstopTime) _hitstopTime = dur;
}

void RedWareGame::spawnBurst(float x, float y, int count, uint16_t colA, uint16_t colB,
                             float speedMin, float speedMax, bool grav, uint8_t size) {
    int spawned = 0;
    for (int i = 0; i < MAX_PARTICLES && spawned < count; ++i) {
        if (_particles[i].life > 0.0f) continue;
        float ang = randf(0.0f, 6.283185f);
        float spd = randf(speedMin, speedMax);
        _particles[i].x       = x + randf(-3.0f, 3.0f);
        _particles[i].y       = y + randf(-3.0f, 3.0f);
        _particles[i].vx      = cosf(ang) * spd;
        _particles[i].vy      = sinf(ang) * spd - (grav ? 28.0f : 0.0f);
        _particles[i].maxLife = randf(0.28f, 0.65f);
        _particles[i].life    = _particles[i].maxLife;
        _particles[i].color   = (spawned & 1) ? colA : colB;
        _particles[i].size    = size;
        _particles[i].gravity = grav;
        spawned++;
    }
}

void RedWareGame::spawnRipple(int x, int y) {
    for (int i = 0; i < MAX_RIPPLES; ++i) {
        if (_ripples[i].alpha <= 0.0f) {
            _ripples[i].x     = (float)x;
            _ripples[i].y     = (float)y;
            _ripples[i].r     = 3.0f;
            _ripples[i].alpha = 1.0f;
            return;
        }
    }
    _ripples[0] = {(float)x, (float)y, 3.0f, 1.0f};
}

void RedWareGame::updateParticles(float dt) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        Particle& p = _particles[i];
        if (p.life <= 0.0f) continue;
        p.life -= dt;
        if (p.gravity) p.vy += 240.0f * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
    }
    for (int i = 0; i < MAX_RIPPLES; ++i) {
        if (_ripples[i].alpha > 0.0f) {
            _ripples[i].r     += 65.0f * dt;
            _ripples[i].alpha -= 3.5f * dt;
        }
    }
}

void RedWareGame::renderParticles(GfxCanvas& gfx) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        const Particle& p = _particles[i];
        if (p.life <= 0.0f) continue;
        int sz = p.size;
        if (p.life < p.maxLife * 0.35f && sz > 1) sz = 1;
        gfx.fillRect((int)p.x - sz / 2, (int)p.y - sz / 2, sz, sz, p.color);
    }
}

void RedWareGame::renderRipples(GfxCanvas& gfx) {
    for (int i = 0; i < MAX_RIPPLES; ++i) {
        if (_ripples[i].alpha <= 0.0f) continue;
        uint16_t col = (_ripples[i].alpha > 0.5f) ? C_WHITE : C_GOLD;
        gfx.drawCircle((int)_ripples[i].x, (int)_ripples[i].y, (int)_ripples[i].r, col);
    }
}

// ---------- Main Update / Render Dispatch ----------

void RedWareGame::update(float dt, const InputState& in) {
    _globalTime += dt;
    _btnDownVisual = in.down;

    if (in.touchJustPressed) {
        spawnRipple(in.touchX, in.touchY);
    }

    if (_flipToastTimer > 0.0f) _flipToastTimer -= dt;
    if (_flashTime > 0.0f)      _flashTime -= dt;
    if (_shakeMag > 0.0f) {
        _shakeMag -= 24.0f * dt;
        if (_shakeMag < 0.0f) _shakeMag = 0.0f;
    }

    updateParticles(dt);

    // Hitstop freeze frame for juicy crunchy impacts!
    if (_hitstopTime > 0.0f) {
        _hitstopTime -= dt;
        return;
    }

    _phaseTime += dt;

    switch (_phase) {
        case GamePhase::TITLE:        updateTitle(dt, in); break;
        case GamePhase::INTERMISSION: updateIntermission(dt, in); break;
        case GamePhase::MICROGAME:    updateMicrogame(dt, in); break;
        case GamePhase::GAME_OVER:    updateGameOver(dt, in); break;
    }
}

void RedWareGame::render(GfxCanvas& gfx) {
    int sx = 0, sy = 0;
    if (_shakeMag > 0.2f) {
        int mag = (int)ceilf(_shakeMag);
        sx = (int)(esp_random() % (uint32_t)(mag * 2 + 1)) - mag;
        sy = (int)(esp_random() % (uint32_t)(mag * 2 + 1)) - mag;
    }
    gfx.setOffset(sx, sy);

    switch (_phase) {
        case GamePhase::TITLE:        renderTitle(gfx); break;
        case GamePhase::INTERMISSION: renderIntermission(gfx); break;
        case GamePhase::MICROGAME:    renderMicrogame(gfx); break;
        case GamePhase::GAME_OVER:    renderGameOver(gfx); break;
    }

    renderParticles(gfx);

    // Fixed HUD overlays (unshaken)
    gfx.resetOffset();
    renderRipples(gfx);

    if (_flashTime > 0.0f) {
        gfx.flashOverlay(_flashCol);
    }

    // Subtle crisp tactile input indicator dot in top-right when button/touch is active
    if (_phase == GamePhase::MICROGAME && _btnDownVisual) {
        gfx.fillCircle(260, 7, 3, C_GOLD);
        gfx.drawCircle(260, 7, 4, C_WHITE);
    }

    if (_flipToastTimer > 0.0f) {
        gfx.fillRect(88, 96, 92, 16, C_OUTLINE);
        gfx.drawRect(88, 96, 92, 16, C_GOLD);
        gfx.drawTextCentered(CANVAS_CX, 100, "FLIPPED 180!", C_GOLD, 1, false);
    }
}

// ---------- TITLE SCREEN ----------

void RedWareGame::updateTitle(float dt, const InputState& in) {
    (void)dt;
    // Ambient firefly sparkles on title screen
    if ((esp_random() % 18) == 0) {
        spawnBurst(randf(24.0f, 244.0f), randf(18.0f, 92.0f), 1, C_GOLD, C_CRIMSON, 4.0f, 16.0f, false, 1);
    }

    if (_phaseTime < 0.25f) return;

    // Top-right [180] tap (if touch variant) OR hold button >= 0.8s on title screen flips 180 deg!
    if (in.touchJustPressed && in.touchX >= 224 && in.touchY <= 22) {
        _flipped180 = !_flipped180;
        if (_display) _display->setFlipped180(_flipped180);
        saveFlipPref();
        _flipToastTimer = 1.2f;
        return;
    }

    if (in.down && in.holdMs >= 800 && !_m.flagA) {
        _m.flagA = true;
        _flipped180 = !_flipped180;
        if (_display) _display->setFlipped180(_flipped180);
        saveFlipPref();
        _flipToastTimer = 1.2f;
        return;
    }

    if (in.justReleased) {
        if (_m.flagA) {
            _m.flagA = false;
            return;
        }
        startNewRun();
    }
}

void RedWareGame::renderTitle(GfxCanvas& gfx) {
    // Rich moonlit fairy-tale storybook theatre backdrop
    drawNightForestBg(gfx, _globalTime * 14.0f, C_CRIMSON);

    // Velvet crimson theater curtains framing the 536x240 widescreen
    for (int x = 0; x < 16; ++x) {
        uint16_t fold = ((x & 3) < 2) ? rgb565BE(118, 12, 28) : rgb565BE(74, 8, 20);
        gfx.drawVLine(x, 0, CANVAS_H, fold);
        gfx.drawVLine(CANVAS_W - 1 - x, 0, CANVAS_H, fold);
    }
    gfx.drawVLine(16, 0, CANVAS_H, C_GOLD);
    gfx.drawVLine(CANVAS_W - 17, 0, CANVAS_H, C_GOLD);

    // Heroic Red Riding Hood (left, scale 2!) vs Big Bad Wolf (right, scale 2!)
    uint8_t redFr  = GfxCanvas::animFrame(SPR_RED,  ANIM_RUN,  _globalTime * 1.1f);
    uint8_t wolfFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE, _globalTime * 1.1f);
    gfx.fillEllipseShadow(44, 104, 18, 5);
    gfx.fillEllipseShadow(224, 104, 22, 5);
    gfx.drawSpriteFeet(SPR_RED,  redFr,  44, 104, 2, false);
    gfx.drawSpriteFeet(SPR_WOLF, wolfFr, 224, 104, 2, true);

    // Bouncing WarioWare-style pixel title "REDWARE!"
    static const char* TITLE = "REDWARE!";
    int baseX = CANVAS_CX - gfx.textWidth(TITLE, 3) / 2;
    for (int i = 0; TITLE[i]; ++i) {
        char ch[2] = { TITLE[i], 0 };
        int bounce = (int)(sinf(_globalTime * 5.8f + i * 0.55f) * 3.0f);
        uint16_t col = (i < 3) ? C_RED_BRIGHT : (i < 7 ? C_GOLD : C_WHITE);
        gfx.drawTextOutlined(baseX + i * 18, 18 + bounce, ch, col, C_OUTLINE, 3);
    }

    // Crisp tagline ribbon
    gfx.fillRect(68, 52, 132, 13, rgb565BE(26, 12, 36));
    gfx.drawRect(68, 52, 132, 13, C_GOLD);
    gfx.drawTextCentered(CANVAS_CX, 55, "1-BUTTON MICROGAMES", C_CREAM, 1, false);

    // Best score medal
    char bestBuf[32];
    snprintf(bestBuf, sizeof(bestBuf), "BEST SCORE: %02d", _bestScore);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 72, bestBuf, C_GOLD, C_OUTLINE, 1);

    // Pulsing arcade prompt
    if (((int)(_globalTime * 3.2f) & 1) == 0) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 92, "PRESS BUTTON TO PLAY!", C_WHITE, C_CRIMSON, 1);
    } else {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 92, "PRESS BUTTON TO PLAY!", C_GOLD, C_OUTLINE, 1);
    }

    // Subtle 1-button orientation hint in top-right
    gfx.drawText(206, 4, "HOLD:180", rgb565BE(150, 140, 175), 1, false);
}

// ---------- INTERMISSION STAGE ----------

void RedWareGame::updateIntermission(float dt, const InputState& in) {
    (void)dt;
    // Allow veteran players to tap after 0.65s to skip straight into the next microgame!
    bool earlySkip = (_phaseTime > 0.65f && !_interSpeedUp && !_interBossNext && in.justPressed);

    if (_phaseTime >= _interDur || earlySkip) {
        if (_lives <= 0) {
            _phase = GamePhase::GAME_OVER;
            _phaseTime = 0.0f;
            if (_score > _bestScore) {
                _bestScore = _score;
                _newRecord = true;
                saveBestScore();
            }
            return;
        }
        MicrogameId next = pickNextMicrogame();
        startMicrogame(next);
    }
}

void RedWareGame::renderIntermission(GfxCanvas& gfx) {
    if (_interBossNext) {
        // Dramatic Boss Warning Stage!
        gfx.fillGradientV(0, CANVAS_H, 28, 6, 36, 10, 2, 16);
        bool flash = (((int)(_phaseTime * 10.0f)) & 1) == 0;
        // Hazard stripes top & bottom
        for (int x = -16; x < CANVAS_W + 16; x += 16) {
            int sx = x + (int)(_phaseTime * 60.0f) % 16;
            gfx.fillRect(sx, 0, 8, 9, flash ? C_CRIMSON : C_GOLD);
            gfx.fillRect(sx, CANVAS_H - 9, 8, 9, flash ? C_CRIMSON : C_GOLD);
        }
        SpriteId previewBoss = ((_bossCycle & 1) == 0) ? SPR_WOLF_BOSS : SPR_BELL_WIDOW;
        uint8_t bFr = GfxCanvas::animFrame(previewBoss, ANIM_SPECIAL, _phaseTime);
        gfx.drawSprite(previewBoss, bFr, CANVAS_CX, 64, 2, true, flash ? TINT_CRIMSON : TINT_SILHOUETTE);

        int yOff = (int)(sinf(_phaseTime * 16.0f) * 2.0f);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22 + yOff, "BOSS STAGE!", flash ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 3);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 92, "WIN TO RESTORE +1 HEART!", C_WHITE, C_OUTLINE, 1);
        return;
    }

    if (_interSpeedUp) {
        // Electric WarioWare SPEED UP! transition!
        gfx.fillGradientV(0, CANVAS_H, 44, 14, 10, 18, 6, 26);
        // Blazing horizontal speed lines
        for (int i = 0; i < 14; ++i) {
            int ly = 8 + i * 8;
            int lx = (int)(268 - fmodf(_phaseTime * (360.0f + i * 22.0f) + i * 47.0f, 340.0f));
            gfx.fillRect(lx, ly, 42 + (i % 3) * 18, 2, (i & 1) ? C_GOLD : C_RED_BRIGHT);
        }
        uint8_t redFr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _phaseTime * 2.4f);
        gfx.drawSpriteFeet(SPR_RED, redFr, 46 + (int)(_phaseTime * 120.0f), 104, 2, false);

        bool blink = (((int)(_phaseTime * 12.0f)) & 1) == 0;
        gfx.drawTextOutlinedCentered(CANVAS_CX, 26, "SPEED UP!!", blink ? C_GOLD : C_WHITE, C_CRIMSON, 3);
        char spdBuf[24];
        snprintf(spdBuf, sizeof(spdBuf), "FASTER! %.2fX", _speedMult);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 62, spdBuf, C_CREAM, C_OUTLINE, 2);
        return;
    }

    // Standard WarioWare Fairy-Tale Stage Hub
    drawNightForestBg(gfx, _stageNum * 32.0f + _phaseTime * 20.0f, C_GOLD);

    // Top HUD strip: 4 Lives Hearts on left, Score & Speed on right
    gfx.fillRect(0, 0, CANVAS_W, 18, rgb565BE(14, 10, 26));
    gfx.drawHLine(0, 18, CANVAS_W, rgb565BE(74, 52, 92));
    for (int i = 0; i < MAX_LIVES; ++i) {
        bool justLost = (!_interFirst && !_interPrevWon && i == _lives);
        bool filled = (i < _lives);
        gfx.drawHeart(18 + i * 16, 9, filled, justLost);
    }

    char hudBuf[32];
    snprintf(hudBuf, sizeof(hudBuf), "SCORE %02d  %.1fX", _score, _speedMult);
    gfx.drawText(152, 6, hudBuf, C_GOLD, 1, false);

    // Big Stage Counter Signpost!
    char stgBuf[20];
    snprintf(stgBuf, sizeof(stgBuf), "STAGE %02d", _stageNum);
    float pop = clampf(_phaseTime * 5.0f, 0.0f, 1.0f);
    int yPop = (int)((1.0f - pop) * -14.0f);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 25 + yPop, stgBuf, C_WHITE, C_OUTLINE, 2);

    // Red's emotional reaction in the clearing!
    if (_interFirst) {
        uint8_t fr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _phaseTime * 1.3f);
        gfx.fillEllipseShadow(CANVAS_CX, 104, 16, 4);
        gfx.drawSpriteFeet(SPR_RED, fr, CANVAS_CX, 104, 2, false);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 46, "GET READY!", C_GOLD, C_OUTLINE, 1);
    } else if (_interPrevWon) {
        int hop = (int)(fabsf(sinf(_phaseTime * 11.0f)) * 12.0f);
        uint8_t fr = GfxCanvas::animFrame(SPR_RED, ANIM_SPECIAL, _phaseTime * 1.4f);
        gfx.fillEllipseShadow(CANVAS_CX, 104, 14, 4);
        gfx.drawSpriteFeet(SPR_RED, fr, CANVAS_CX, 104 - hop, 2, false);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 46, _interHealed ? "BOSS CLEAR! +1 HEART!" : "CLEAR!", C_EMERALD, C_OUTLINE, 1);
    } else {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  ANIM_HIT,  _phaseTime, false);
        uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE, _phaseTime * 1.5f);
        gfx.fillEllipseShadow(106, 104, 16, 4);
        gfx.fillEllipseShadow(172, 104, 20, 4);
        gfx.drawSpriteFeet(SPR_RED,  rFr, 106, 104, 2, false, TINT_CRIMSON);
        gfx.drawSpriteFeet(SPR_WOLF, wFr, 172, 104, 2, true);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 46, _lives > 0 ? "OUCH! -1 HEART" : "OUT OF HEARTS!", C_RED_BRIGHT, C_OUTLINE, 1);
    }
}

// ---------- GAME OVER SCREEN ----------

void RedWareGame::updateGameOver(float dt, const InputState& in) {
    (void)dt;
    if (_phaseTime > 0.75f && in.justPressed) {
        startNewRun();
    }
}

void RedWareGame::renderGameOver(GfxCanvas& gfx) {
    gfx.fillGradientV(0, CANVAS_H, 28, 6, 18, 8, 4, 12);

    uint8_t wolfFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_ATTACK, _phaseTime * 0.9f);
    uint8_t redFr  = GfxCanvas::animFrame(SPR_RED,  ANIM_DEATH,  _phaseTime * 0.7f, false);
    gfx.drawSpriteFeet(SPR_RED,  redFr,  52, 106, 2, false);
    gfx.drawSpriteFeet(SPR_WOLF, wolfFr, 218, 106, 2, true);

    gfx.drawTextOutlinedCentered(CANVAS_CX, 14, "GAME OVER", C_RED_BRIGHT, C_OUTLINE, 3);

    char scBuf[32];
    snprintf(scBuf, sizeof(scBuf), "SCORE: %02d", _score);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 48, scBuf, C_WHITE, C_OUTLINE, 2);

    char hiBuf[32];
    snprintf(hiBuf, sizeof(hiBuf), _newRecord ? "NEW BEST: %02d!" : "BEST: %02d", _bestScore);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 72, hiBuf, _newRecord ? C_EMERALD : C_GOLD, C_OUTLINE, 1);

    if (_phaseTime > 0.75f && (((int)(_phaseTime * 3.5f)) & 1) == 0) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 94, "PRESS BUTTON TO RETRY", C_CREAM, C_CRIMSON, 1);
    }
}

// ---------- MICROGAME SHELL ----------

void RedWareGame::updateMicrogame(float dt, const InputState& in) {
    if (_bannerTimer > 0.0f) _bannerTimer -= dt;

    if (_outcome != Outcome::PENDING) {
        _outcomeTime += dt;
        // Let win/fail visual reaction breathe for 0.68s (0.95s for bosses)
        float endHold = _isBossStage ? 0.95f : 0.65f;
        if (_outcomeTime >= endHold) {
            bool won = (_outcome == Outcome::WON);
            bool healed = false;
            if (won) {
                _score++;
                if (_score > _bestScore) {
                    _bestScore = _score;
                    _newRecord = true;
                    saveBestScore();
                }
                if (_isBossStage && _lives < MAX_LIVES) {
                    _lives++;
                    healed = true;
                }
            } else {
                _lives--;
            }

            _stageNum++;
            _diffLevel = (_stageNum >= 16) ? 3 : ((_stageNum >= 8) ? 2 : 1);

            bool triggerSpeed = false;
            if (_lives > 0 && !_isBossStage && ((_stageNum - 1) % 4) == 0 && _speedLevel < 5) {
                _speedLevel++;
                _speedMult = 1.0f + 0.16f * (float)_speedLevel;
                triggerSpeed = true;
            }
            bool nextIsBoss = (_lives > 0 && (_stageNum % 8) == 0);

            startIntermission(triggerSpeed, nextIsBoss, won, false);
            _interHealed = healed;
        }
        return;
    }

    _mgTime += dt;

    switch (_curMg) {
        case MG_JUMP:       updateMgJump(dt, in); break;
        case MG_SLASH:      updateMgSlash(dt, in); break;
        case MG_HIDE:       updateMgHide(dt, in); break;
        case MG_CHOP:       updateMgChop(dt, in); break;
        case MG_IMPOSTOR:   updateMgImpostor(dt, in); break;
        case MG_MASH:       updateMgMash(dt, in); break;
        case MG_WISP:       updateMgWisp(dt, in); break;
        case MG_FLAPPY:     updateMgFlappy(dt, in); break;
        case MG_SPORES:     updateMgSpores(dt, in); break;
        case MG_BEAR:       updateMgBear(dt, in); break;
        case MG_BOSS_WOLF:  updateMgBossWolf(dt, in); break;
        case MG_BOSS_WIDOW: updateMgBossWidow(dt, in); break;
        default: break;
    }
}

void RedWareGame::renderMicrogame(GfxCanvas& gfx) {
    switch (_curMg) {
        case MG_JUMP:       renderMgJump(gfx); break;
        case MG_SLASH:      renderMgSlash(gfx); break;
        case MG_HIDE:       renderMgHide(gfx); break;
        case MG_CHOP:       renderMgChop(gfx); break;
        case MG_IMPOSTOR:   renderMgImpostor(gfx); break;
        case MG_MASH:       renderMgMash(gfx); break;
        case MG_WISP:       renderMgWisp(gfx); break;
        case MG_FLAPPY:     renderMgFlappy(gfx); break;
        case MG_SPORES:     renderMgSpores(gfx); break;
        case MG_BEAR:       renderMgBear(gfx); break;
        case MG_BOSS_WOLF:  renderMgBossWolf(gfx); break;
        case MG_BOSS_WIDOW: renderMgBossWidow(gfx); break;
        default: break;
    }

    // Bomb Fuse bar along the bottom edge (unshaken)
    float rem = (_mgDuration > 0.01f) ? (1.0f - _mgTime / _mgDuration) : 0.0f;
    gfx.drawBombFuse(rem, millis(), _isBossStage);

    // Big WarioWare verb command slam-in (or compact top-left reminder)
    drawCommandBanner(gfx);

    // Win/Loss callout stamp
    if (_outcome != Outcome::PENDING) {
        drawOutcomeOverlay(gfx);
    }
}

void RedWareGame::drawNightForestBg(GfxCanvas& gfx, float scrollX, uint16_t moonCol) {
    gfx.fillGradientV(0, 92, 10, 8, 28, 28, 16, 46);

    // Twinkling pixel stars
    for (int i = 0; i < 18; ++i) {
        int sx = (i * 53 + 17) % CANVAS_W;
        int sy = 6 + ((i * 29) % 44);
        bool bright = (((int)(_globalTime * 4.0f) + i) & 3) == 0;
        gfx.putPixel(sx, sy, bright ? C_WHITE : rgb565BE(110, 118, 160));
    }

    // Glowing moon
    gfx.fillCircle(216, 26, 15, moonCol);
    gfx.fillCircle(222, 22, 12, rgb565BE(14, 10, 32));

    // Parallax pine tree silhouettes
    int offFar = ((int)(scrollX * 0.35f)) % 28;
    for (int x = -28; x < CANVAS_W + 28; x += 28) {
        int px = x - offFar;
        gfx.fillTriangle(px + 14, 48, px + 2, 92, px + 26, 92, C_PINE_DARK);
    }
    int offNear = ((int)(scrollX * 0.7f)) % 42;
    for (int x = -42; x < CANVAS_W + 42; x += 42) {
        int px = x - offNear;
        gfx.fillTriangle(px + 20, 58, px + 4, 94, px + 36, 94, C_PINE);
    }

    // Forest dirt trail
    gfx.fillRect(0, 92, CANVAS_W, 28, C_DIRT);
    gfx.drawHLine(0, 92, CANVAS_W, C_DIRT_TOP);
    gfx.drawHLine(0, 93, CANVAS_W, rgb565BE(44, 72, 42));
}

void RedWareGame::drawCommandBanner(GfxCanvas& gfx) {
    gfx.resetOffset();
    if (_bannerTimer > 0.0f && _outcome == Outcome::PENDING) {
        // Dramatic WarioWare slam-in ribbon!
        int ribbonY = 26;
        gfx.fillRectBlend50(0, ribbonY - 4, CANVAS_W, 28, C_BLACK);
        gfx.drawHLine(0, ribbonY - 4, CANVAS_W, _isBossStage ? C_VIOLET : C_GOLD);
        gfx.drawHLine(0, ribbonY + 23, CANVAS_W, _isBossStage ? C_VIOLET : C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, ribbonY, _cmdText, C_GOLD, C_OUTLINE, 2);
        if (_hintText && _hintText[0]) {
            gfx.drawTextOutlinedCentered(CANVAS_CX, ribbonY + 16, _hintText, C_WHITE, C_OUTLINE, 1);
        }
    } else if (_outcome == Outcome::PENDING && _hintText && _hintText[0]) {
        // Non-intrusive top-left compact reminder
        gfx.drawTextOutlined(5, 3, _cmdText, C_GOLD, C_OUTLINE, 1);
    }
}

void RedWareGame::drawOutcomeOverlay(GfxCanvas& gfx) {
    gfx.resetOffset();
    bool won = (_outcome == Outcome::WON);
    uint16_t mainCol = won ? C_EMERALD : C_RED_BRIGHT;
    int pop = (int)(sinf(clampf(_outcomeTime * 8.0f, 0.0f, 1.57f)) * 4.0f);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 38 - pop, _callout, mainCol, C_OUTLINE, 2);
}

// =========================================================================
//                       MICROGAME INITIALIZATION
// =========================================================================

void RedWareGame::initMicrogameState() {
    switch (_curMg) {
        case MG_JUMP: {
            _cmdText    = "JUMP!";
            _hintText   = "TAP TO LEAP";
            _mgDuration = 3.7f / _speedMult;
            _m.px       = 56.0f;
            _m.py       = 92.0f;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.count    = (_diffLevel == 1) ? 1 : 2;
            float baseSpd = (132.0f + _diffLevel * 18.0f) * _speedMult;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i]    = 258.0f + i * (124.0f - _diffLevel * 8.0f);
                _m.ey[i]    = 92.0f;
                _m.evx[i]   = -baseSpd;
                _m.eAlive[i]= true;
                _m.eType[i] = (i == 1 && _diffLevel == 3) ? 1 : 0; // Boar or Bramble
            }
            break;
        }
        case MG_SLASH: {
            _cmdText    = "WAIT... SLASH!";
            _hintText   = "TAP WHEN ! FLASHES";
            _mgDuration = 3.9f / _speedMult;
            _m.px       = 58.0f;
            _m.ex[0]    = 210.0f;
            _m.step     = 0; // 0=waiting, 1=draw!
            _m.timerA   = randf(1.05f, 1.95f) / _speedMult;
            _m.timerB   = (0.60f - 0.09f * (_diffLevel - 1)) / (0.85f + 0.15f * _speedMult);
            break;
        }
        case MG_HIDE: {
            _cmdText    = "HIDE IN LIGHT!";
            _hintText   = "HOLD=HIDE  LET GO=RUN";
            _mgDuration = 4.6f / _speedMult;
            _m.px       = 30.0f;
            _m.py       = 94.0f;
            _m.ex[0]    = 134.0f; // Witch X
            _m.step     = 0;      // 0=safe, 1=warn, 2=beam ON
            _m.timerA   = 0.80f / _speedMult;
            _m.timerB   = 0.0f;
            break;
        }
        case MG_CHOP: {
            _cmdText    = "CHOP!";
            _hintText   = "TAP IN GOLD ZONE";
            _mgDuration = 3.6f / _speedMult;
            _m.valueA   = 34.0f; // cursor X (34..234)
            _m.valueB   = (215.0f + _diffLevel * 40.0f) * _speedMult; // cursor velocity
            float zW    = 52.0f - (_diffLevel - 1) * 10.0f;
            _m.ex[0]    = randf(78.0f, 188.0f - zW); // zone left
            _m.ex[1]    = zW;                         // zone width
            _m.actionDone = false;
            break;
        }
        case MG_IMPOSTOR: {
            _cmdText    = "BONK WOLF!";
            _hintText   = "SPARE REAL GRANDMA!";
            _mgDuration = 2.95f / _speedMult;
            _m.flagA    = ((esp_random() % 100) < 55); // true = Wolf in Disguise, false = Real Grandma
            _m.px       = 74.0f;
            _m.ex[0]    = 166.0f;
            _m.ey[0]    = 96.0f;
            _m.valueA   = 0.0f; // curtain opening 0..1
            break;
        }
        case MG_MASH: {
            _cmdText       = "BREAK FREE!";
            _hintText      = "MASH THE BUTTON!";
            _mgDuration    = 3.6f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 6 + (_diffLevel - 1) * 2;
            _m.ex[0]       = 244.0f; // Creeping wolf X
            break;
        }
        case MG_WISP: {
            _cmdText    = "CATCH WISP!";
            _hintText   = "TAP IN GOLD RING";
            _mgDuration = 3.8f / _speedMult;
            bool fromLeft = (esp_random() & 1) == 0;
            _m.ex[0]    = fromLeft ? 14.0f : 254.0f;
            _m.evx[0]   = (fromLeft ? 1.0f : -1.0f) * (145.0f + _diffLevel * 22.0f) * _speedMult;
            _m.ey[0]    = 46.0f;
            _m.valueA   = 21.0f - (_diffLevel - 1) * 3.0f; // catch ring radius
            break;
        }
        case MG_FLAPPY: {
            _cmdText    = "GLIDE! DODGE!";
            _hintText   = "TAP TO FLAP";
            _mgDuration = 4.0f / _speedMult;
            _m.px       = 56.0f;
            _m.py       = 50.0f;
            _m.pvy      = -35.0f;
            _m.count    = 3 + (_diffLevel - 1);
            if (_m.count > 5) _m.count = 5;
            float spd = (106.0f + _diffLevel * 14.0f) * _speedMult;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i]    = 225.0f + i * (74.0f - _diffLevel * 4.0f);
                // Alternating clear upper/lower/middle heights so every path is cleanly weaveable
                static const float LANES[5] = { 26.0f, 68.0f, 40.0f, 74.0f, 30.0f };
                _m.ey[i]    = LANES[(i + (esp_random() % 5)) % 5];
                _m.evx[i]   = -spd;
                _m.eAlive[i]= true;
            }
            break;
        }
        case MG_SPORES: {
            _cmdText    = "POP ALL!";
            _hintText   = "TAP ON MUSHROOM";
            _mgDuration = 4.1f / _speedMult;
            _m.count    = (_diffLevel == 1) ? 2 : 3;
            _m.targetCount = _m.count;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i]     = (_m.count == 2) ? (84.0f + i * 100.0f) : (64.0f + i * 70.0f);
                _m.ey[i]     = 84.0f;
                _m.eAlive[i] = true;
            }
            _m.valueA   = 32.0f; // sweeping reticle X
            _m.valueB   = (175.0f + _diffLevel * 32.0f) * _speedMult;
            _m.cooldown = 0.0f;
            break;
        }
        case MG_BEAR: {
            _cmdText    = "SNEAK PAST!";
            _hintText   = "HOLD=RUN  RELEASE=STOP";
            _mgDuration = 4.6f / _speedMult;
            _m.px       = 26.0f;
            _m.py       = 92.0f;
            _m.step     = 0; // 0=sleep, 1=warn !, 2=awake!
            _m.timerA   = 0.90f / _speedMult;
            _m.timerB   = 0.0f;
            break;
        }
        case MG_BOSS_WOLF: {
            _cmdText    = "BOSS: PARRY!";
            _hintText   = "TAP WHEN WOLF LUNGES";
            _mgDuration = 11.5f;
            _m.count    = 3; // 3 Boss HP
            _m.px       = 42.0f;
            _m.ex[0]    = 206.0f;
            _m.step     = 0; // 0=coil, 1=lunge, 2=recoil
            _m.timerA   = 0.95f;
            _m.cooldown = 0.0f;
            break;
        }
        case MG_BOSS_WIDOW: {
            _cmdText    = "BOSS: REFLECT!";
            _hintText   = "BAT ORBS BACK!";
            _mgDuration = 12.0f;
            _m.count    = 3; // 3 Boss HP
            _m.px       = 42.0f;
            _m.ex[0]    = 208.0f; // Widow X
            _m.step     = 0; // 0=charge, 1=orb incoming, 2=orb reflected, 3=widow hit stun
            _m.timerA   = 0.85f;
            _m.cooldown = 0.0f;
            break;
        }
        default: break;
    }
}

// =========================================================================
//                        1. MG_JUMP (BRIAR BOAR HURDLE)
// =========================================================================

void RedWareGame::updateMgJump(float dt, const InputState& in) {
    const float groundY = 92.0f;
    if (in.justPressed && _m.onGround) {
        _m.pvy      = -220.0f;
        _m.onGround = false;
        spawnBurst(_m.px, groundY, 7, C_CREAM, C_DIRT_TOP, 20.0f, 65.0f, true, 1);
    }

    if (!_m.onGround) {
        _m.pvy += 640.0f * dt;
        _m.py  += _m.pvy * dt;
        if (_m.py >= groundY) {
            _m.py       = groundY;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            spawnBurst(_m.px, groundY, 5, C_DIRT_TOP, C_CREAM, 15.0f, 45.0f, true, 1);
        }
    }

    bool anyAhead = false;
    for (int i = 0; i < _m.count; ++i) {
        _m.ex[i] += _m.evx[i] * dt;
        if (_m.ex[i] > 14.0f) anyAhead = true;

        // Forgiving inner collision box
        float dx = fabsf(_m.ex[i] - _m.px);
        float dy = fabsf((_m.ey[i] - 9.0f) - (_m.py - 11.0f));
        if (dx < 11.0f && dy < 11.0f) {
            resolveOutcome(false, "GORED!");
            return;
        }
    }

    if (!anyAhead || _mgTime >= _mgDuration) {
        resolveOutcome(true, "CLEAR!");
    }
}

void RedWareGame::renderMgJump(GfxCanvas& gfx) {
    drawNightForestBg(gfx, _mgTime * 110.0f * _speedMult, C_CREAM);

    // Shadow under Red
    int shRx = _m.onGround ? 9 : 6;
    gfx.fillEllipseShadow((int)_m.px, 93, shRx, 3);

    AnimId redAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_m.onGround ? ANIM_RUN : ANIM_SPECIAL);
    uint8_t redFr = GfxCanvas::animFrame(SPR_RED, redAnim, _mgTime * 1.6f);
    gfx.drawSpriteFeet(SPR_RED, redFr, (int)_m.px, (int)_m.py, 1, false,
                       _outcome == Outcome::LOST ? TINT_CRIMSON : TINT_NONE);

    for (int i = 0; i < _m.count; ++i) {
        SpriteId sp = (_m.eType[i] == 1) ? SPR_BRAMBLE : SPR_BOAR;
        uint8_t fr = GfxCanvas::animFrame(sp, ANIM_RUN, _mgTime * 1.8f);
        gfx.fillEllipseShadow((int)_m.ex[i], 93, 10, 3);
        gfx.drawSpriteFeet(sp, fr, (int)_m.ex[i], (int)_m.ey[i], 1, true);
    }
}

// =========================================================================
//                     2. MG_SLASH (MIDNIGHT QUICK-DRAW)
// =========================================================================

void RedWareGame::updateMgSlash(float dt, const InputState& in) {
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_mgTime > 0.22f && in.justPressed) {
            _m.flagA = true; // tripped early!
            resolveOutcome(false, "TOO SOON!");
            return;
        }
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            addFlash(C_WHITE, 0.06f);
            addShake(2.5f);
        }
    } else if (_m.step == 1) {
        _m.timerB -= dt;
        if (in.justPressed) {
            _m.step = 2; // Slashed!
            _m.px   = 228.0f;
            addHitstop(0.085f);
            spawnBurst(208.0f, 64.0f, 32, C_WHITE, C_RED_BRIGHT, 60.0f, 165.0f, false, 2);
            resolveOutcome(true, "SLASHED!");
            return;
        }
        if (_m.timerB <= 0.0f || _mgTime >= _mgDuration) {
            _m.ex[0] = 68.0f;
            resolveOutcome(false, "TOO SLOW!");
        }
    }
}

void RedWareGame::renderMgSlash(GfxCanvas& gfx) {
    // Dramatic crimson blood-moon cinema backdrop!
    gfx.fillGradientV(0, 106, 18, 4, 16, 46, 8, 22);
    // Giant Blood Moon center
    gfx.fillCircle(CANVAS_CX, 56, 36, rgb565BE(142, 18, 34));
    gfx.fillCircle(CANVAS_CX, 56, 31, rgb565BE(190, 26, 44));

    // Cinema letterbox bars
    gfx.fillRect(0, 0, CANVAS_W, 13, C_BLACK);
    gfx.fillRect(0, 92, CANVAS_W, 15, C_BLACK);

    // Draw Red & Wolf at dramatic 2x scale!
    AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    AnimId wAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_outcome == Outcome::LOST ? ANIM_ATTACK : ANIM_SPECIAL);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  rAnim, _mgTime * 1.4f, _outcome == Outcome::PENDING);
    uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, wAnim, _mgTime * 1.4f, _outcome == Outcome::PENDING);

    gfx.drawSpriteFeet(SPR_RED,  rFr, (int)_m.px,    92, 2, _outcome == Outcome::WON);
    gfx.drawSpriteFeet(SPR_WOLF, wFr, (int)_m.ex[0], 92, 2, true,
                       (_outcome == Outcome::WON && _outcomeTime < 0.14f) ? TINT_WHITE : TINT_NONE);

    // Anime slash streak on win!
    if (_outcome == Outcome::WON) {
        gfx.drawLine(30, 74, 248, 38, C_WHITE, 3);
        gfx.drawLine(30, 77, 248, 41, C_CRIMSON, 2);
    }

    // Blazing "!" reflex flash!
    if (_m.step == 1 && _outcome == Outcome::PENDING) {
        // Radial anime speed beams
        gfx.drawLine(CANVAS_CX, 54, 10, 14, C_GOLD, 1);
        gfx.drawLine(CANVAS_CX, 54, 258, 14, C_GOLD, 1);
        gfx.drawLine(CANVAS_CX, 54, 10, 90, C_GOLD, 1);
        gfx.drawLine(CANVAS_CX, 54, 258, 90, C_GOLD, 1);
        gfx.fillCircle(CANVAS_CX, 52, 20, C_CRIMSON);
        gfx.drawCircle(CANVAS_CX, 52, 21, C_WHITE);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 41, "!", C_GOLD, C_OUTLINE, 3);
    } else if (_m.step == 0 && _outcome == Outcome::PENDING && _bannerTimer <= 0.0f) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "WAIT...", C_CREAM, C_OUTLINE, 1);
    }
}

// =========================================================================
//                      3. MG_HIDE (WITCH'S LANTERN SWEEP)
// =========================================================================

void RedWareGame::updateMgHide(float dt, const InputState& in) {
    _m.hiding = in.down;
    // Witch hovers slightly above Red
    _m.ex[0] = clampf(_m.px + 28.0f + sinf(_mgTime * 3.0f) * 18.0f, 60.0f, 210.0f);

    if (!_m.hiding) {
        _m.px += (88.0f + _diffLevel * 6.0f) * _speedMult * dt;
    }

    _m.timerA -= dt;
    if (_m.step == 0 && _m.timerA <= 0.0f) {
        _m.step   = 1; // Warning!
        _m.timerA = 0.50f / _speedMult;
    } else if (_m.step == 1 && _m.timerA <= 0.0f) {
        _m.step   = 2; // Beam active!
        _m.timerA = 0.68f / _speedMult;
        _m.timerB = 0.0f; // grace timer
    } else if (_m.step == 2) {
        _m.timerB += dt;
        if (!_m.hiding && _m.timerB > 0.075f) {
            resolveOutcome(false, "SPOTTED!");
            return;
        }
        if (_m.timerA <= 0.0f) {
            _m.step   = 0;
            _m.timerA = 0.72f / _speedMult;
        }
    }

    if (_m.px >= 220.0f) {
        resolveOutcome(true, "SAFE!");
        return;
    }
    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "TOO LATE!");
    }
}

void RedWareGame::renderMgHide(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 94, 8, 20, 22, 16, 40, 34);
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(34, 46, 32));
    gfx.drawHLine(0, 94, CANVAS_W, rgb565BE(70, 110, 62));

    // Cozy Grandma's Cottage goal door on the right!
    gfx.fillRect(222, 54, 42, 40, rgb565BE(78, 46, 32));
    gfx.fillTriangle(216, 54, 243, 32, 268, 54, rgb565BE(132, 34, 40));
    gfx.fillRect(230, 68, 14, 26, C_GOLD); // glowing open doorway
    gfx.drawRect(230, 68, 14, 26, rgb565BE(46, 26, 18));

    // Witch's spotlight cone!
    int wx = (int)_m.ex[0];
    int wy = 28;
    if (_m.step == 2) {
        gfx.fillTriangle(wx, wy + 8, (int)_m.px - 32, 95, (int)_m.px + 32, 95, C_EMERALD, true);
    } else if (_m.step == 1) {
        // Dotted preview + flashing !
        gfx.drawLine(wx, wy + 8, (int)_m.px, 94, C_GOLD, 1);
        gfx.drawTextOutlined(wx - 4, 6, "!", C_GOLD, C_OUTLINE, 2);
    }

    // Hovering Forest Witch
    uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, _m.step == 2 ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.4f);
    gfx.drawSprite(SPR_WITCH, wFr, wx, wy, 1, _m.px < _m.ex[0]);

    // Red Riding Hood (crouched dark silhouette under cloak when hiding!)
    gfx.fillEllipseShadow((int)_m.px, 95, 9, 3);
    if (_m.hiding) {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_IDLE, _mgTime);
        gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 98, 1, false, TINT_SILHOUETTE);
        gfx.drawCircle((int)_m.px, 84, 12, C_CYAN);
        gfx.drawTextOutlinedCentered((int)_m.px, 64, "HIDE", C_CYAN, C_OUTLINE, 1);
    } else {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _mgTime * 1.8f);
        gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 94, 1, false,
                           _outcome == Outcome::LOST ? TINT_CRIMSON : TINT_NONE);
    }
}

// =========================================================================
//                    4. MG_CHOP (WOODCUTTER TIMBER TIMING)
// =========================================================================

void RedWareGame::updateMgChop(float dt, const InputState& in) {
    if (!_m.actionDone) {
        _m.valueA += _m.valueB * dt;
        if (_m.valueA >= 234.0f) {
            _m.valueA = 234.0f;
            _m.valueB = -fabsf(_m.valueB);
        } else if (_m.valueA <= 34.0f) {
            _m.valueA = 34.0f;
            _m.valueB = fabsf(_m.valueB);
        }

        if (_mgTime > 0.20f && in.justPressed) {
            _m.actionDone = true;
            float z0 = _m.ex[0];
            float z1 = _m.ex[0] + _m.ex[1];
            if (_m.valueA >= z0 - 3.0f && _m.valueA <= z1 + 3.0f) {
                addHitstop(0.08f);
                spawnBurst(174.0f, 56.0f, 30, C_AMBER, C_GOLD, 50.0f, 150.0f, true, 2);
                resolveOutcome(true, "TIMBER!");
            } else {
                resolveOutcome(false, "CLANG!");
            }
            return;
        }
    }

    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "TOO SLOW!");
    }
}

void RedWareGame::renderMgChop(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 86, 26, 14, 18, 52, 26, 20);
    gfx.fillRect(0, 82, CANVAS_W, 24, rgb565BE(36, 26, 22));
    gfx.drawHLine(0, 82, CANVAS_W, rgb565BE(88, 62, 42));

    // Giant Woodcutter vs Evil Living Tree (scale 2!)
    AnimId wcAnim = _m.actionDone ? ANIM_ATTACK : ANIM_IDLE;
    AnimId trAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : ANIM_IDLE;
    uint8_t wcFr = GfxCanvas::animFrame(SPR_WOODCUTTER, wcAnim, _mgTime * 1.8f, !_m.actionDone);
    uint8_t trFr = GfxCanvas::animFrame(SPR_TREE,       trAnim, _mgTime * 1.5f, _outcome != Outcome::WON);

    gfx.fillEllipseShadow(98, 84, 18, 4);
    gfx.fillEllipseShadow(176, 84, 22, 5);
    gfx.drawSpriteFeet(SPR_WOODCUTTER, wcFr, 98, 84, 2, false);
    gfx.drawSpriteFeet(SPR_TREE, trFr, 176, 84, 2, true,
                       (_outcome == Outcome::WON && _outcomeTime < 0.14f) ? TINT_WHITE : TINT_NONE);

    if (_outcome == Outcome::WON) {
        gfx.drawLine(142, 26, 204, 78, C_GOLD, 3);
        gfx.drawLine(142, 24, 204, 76, C_WHITE, 1);
    }

    // Crisp Timing Gauge at y = 89..101
    gfx.fillRect(32, 89, 204, 12, C_OUTLINE);
    gfx.drawRect(32, 89, 204, 12, C_CREAM);
    // Sweet-spot gold zone
    int zx = (int)_m.ex[0];
    int zw = (int)_m.ex[1];
    gfx.fillRect(zx, 91, zw, 8, C_GOLD);
    gfx.fillRect(zx + zw / 2 - 2, 91, 4, 8, C_WHITE);
    // Moving axe cursor
    int cx = (int)_m.valueA;
    gfx.fillRect(cx - 2, 86, 5, 18, C_RED_BRIGHT);
    gfx.drawVLine(cx, 86, 18, C_WHITE);
}

// =========================================================================
//                5. MG_IMPOSTOR (REAL GRANDMA OR WOLF?!)
// =========================================================================

void RedWareGame::updateMgImpostor(float dt, const InputState& in) {
    _m.valueA = clampf((_mgTime - 0.10f) * 3.4f, 0.0f, 1.0f);

    if (_mgTime > 0.28f && in.justPressed) {
        _m.actionDone = true;
        if (_m.flagA) {
            // Correctly bonked the Wolf in Disguise!
            addHitstop(0.08f);
            spawnBurst(166.0f, 56.0f, 28, C_GOLD, C_WHITE, 55.0f, 150.0f, true, 2);
            resolveOutcome(true, "BOPPED!");
        } else {
            // Oh no, bonked real Grandma!
            resolveOutcome(false, "POOR GRANDMA!");
        }
        return;
    }

    if (_mgTime >= _mgDuration) {
        if (_m.flagA) {
            resolveOutcome(false, "WOLF GOT YOU!");
        } else {
            resolveOutcome(true, "SWEET GRANDMA!");
        }
    }
}

void RedWareGame::renderMgImpostor(GfxCanvas& gfx) {
    // Cozy candlelit cottage interior
    gfx.fillGradientV(0, 96, 46, 26, 20, 26, 14, 14);
    // Wooden wall planks & warm bed frame
    for (int x = 0; x < CANVAS_W; x += 24) gfx.drawVLine(x, 0, 96, rgb565BE(32, 18, 14));
    gfx.fillRect(0, 92, CANVAS_W, 16, rgb565BE(64, 38, 24));
    // Glowing candle on left shelf
    gfx.fillRect(24, 52, 4, 12, C_CREAM);
    gfx.fillCircle(26, 49, 3, C_AMBER);
    gfx.putPixel(26, 48, C_WHITE);

    // Reveal stage box in center-right
    gfx.fillRect(124, 22, 86, 72, rgb565BE(22, 12, 24));
    gfx.drawRect(123, 21, 88, 74, C_GOLD);

    // Character inside the cottage alcove (HUGE scale 2!)
    SpriteId who = _m.flagA ? SPR_WOLF_DISGUISE : SPR_GRANDMA;
    AnimId anim = ANIM_IDLE;
    if (_outcome == Outcome::WON && _m.flagA)  anim = ANIM_DEATH;
    if (_outcome == Outcome::LOST && !_m.flagA) anim = ANIM_HIT;
    if (_m.flagA && _outcome == Outcome::PENDING && _m.valueA > 0.8f) anim = ANIM_ATTACK;

    uint8_t fr = GfxCanvas::animFrame(who, anim, _mgTime * 1.4f, _outcome == Outcome::PENDING);
    int knockY = (_outcome == Outcome::WON && _m.flagA) ? -(int)(_outcomeTime * 60.0f) : 0;
    gfx.drawSpriteFeet(who, fr, 166, 92 + knockY, 2, true,
                       (_outcome == Outcome::WON && _m.flagA && _outcomeTime < 0.14f) ? TINT_WHITE : TINT_NONE);

    // Unmistakable comic cue once curtains open!
    if (_m.valueA >= 0.85f && _outcome == Outcome::PENDING) {
        if (_m.flagA) {
            if (((int)(_mgTime * 10.0f) & 1) == 0) {
                gfx.drawTextOutlined(186, 26, "GRR!", C_RED_BRIGHT, C_OUTLINE, 1);
            }
        } else {
            int hy = 30 - ((int)(_mgTime * 16.0f) % 10);
            gfx.drawHeart(194, hy, true);
        }
    }

    // Parting velvet curtains
    int curW = (int)((1.0f - _m.valueA) * 44.0f);
    if (curW > 0) {
        gfx.fillRect(124, 22, curW, 72, C_CRIMSON);
        gfx.fillRect(210 - curW, 22, curW, 72, C_CRIMSON);
    }

    // Red Riding Hood ready on the left!
    AnimId redAnim = _m.actionDone ? ANIM_ATTACK : ANIM_IDLE;
    uint8_t redFr = GfxCanvas::animFrame(SPR_RED, redAnim, _mgTime * 1.8f, !_m.actionDone);
    int redX = _m.actionDone ? 114 : 74;
    gfx.drawSpriteFeet(SPR_RED, redFr, redX, 94, 2, false);
}

// =========================================================================
//                     6. MG_MASH (SHAKE OFF THE BRAMBLES)
// =========================================================================

void RedWareGame::updateMgMash(float dt, const InputState& in) {
    (void)dt;
    float prog = clampf(_mgTime / _mgDuration, 0.0f, 1.0f);
    _m.ex[0] = 244.0f - prog * 124.0f;

    if (in.justPressed) {
        _m.count++;
        _m.actionTimer = 0.14f;
        addShake(2.8f);
        spawnBurst(86.0f, 68.0f, 8, C_EMERALD, C_VIOLET, 35.0f, 110.0f, true, 2);
        if (_m.count >= _m.targetCount) {
            addHitstop(0.07f);
            spawnBurst(86.0f, 64.0f, 36, C_GOLD, C_EMERALD, 60.0f, 165.0f, true, 2);
            resolveOutcome(true, "FREE!");
            return;
        }
    }
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "TRAPPED!");
    }
}

void RedWareGame::renderMgMash(GfxCanvas& gfx) {
    drawNightForestBg(gfx, 0.0f, C_VIOLET);

    int jitter = (_m.actionTimer > 0.0f) ? (((int)(_mgTime * 60.0f) & 1) ? 3 : -3) : 0;

    // Red struggling inside Brambles!
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.actionTimer > 0.0f ? ANIM_ATTACK : ANIM_HIT, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_RED, rFr, 86 + jitter, 94, 2, false);

    if (_outcome != Outcome::WON) {
        uint8_t bFr = GfxCanvas::animFrame(SPR_BRAMBLE, ANIM_ATTACK, _mgTime * 1.6f);
        gfx.drawSpriteFeet(SPR_BRAMBLE, bFr, 86 - jitter, 98, 2, false);
    }

    // Creeping Wolf!
    bool wolfFlee = (_outcome == Outcome::WON);
    int wx = wolfFlee ? (int)_m.ex[0] + (int)(_outcomeTime * 220.0f) : (int)_m.ex[0];
    uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_RUN, _mgTime * 1.6f);
    gfx.drawSpriteFeet(SPR_WOLF, wFr, wx, 94, 2, !wolfFlee);

    // Big chunky MASH progress bar above Red!
    int barX = 34, barY = 14, barW = 108, barH = 12;
    gfx.fillRect(barX, barY, barW, barH, C_OUTLINE);
    gfx.drawRect(barX, barY, barW, barH, C_WHITE);
    int fillW = (barW - 4) * _m.count / _m.targetCount;
    if (fillW > barW - 4) fillW = barW - 4;
    gfx.fillRect(barX + 2, barY + 2, fillW, barH - 4, (_m.count * 2 >= _m.targetCount) ? C_EMERALD : C_AMBER);

    if (_outcome == Outcome::PENDING) {
        bool pop = (((int)(_mgTime * 12.0f)) & 1) == 0;
        gfx.drawTextOutlined(150, 14 + (pop ? -2 : 0), "MASH!", pop ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 2);
    }
}

// =========================================================================
//                    7. MG_WISP (CATCH THE WILL-O'-WISP)
// =========================================================================

void RedWareGame::updateMgWisp(float dt, const InputState& in) {
    _m.ex[0] += _m.evx[0] * dt;
    if (_m.ex[0] < 14.0f) { _m.ex[0] = 14.0f; _m.evx[0] = fabsf(_m.evx[0]); }
    if (_m.ex[0] > 254.0f){ _m.ex[0] = 254.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
    _m.ey[0] = 46.0f + sinf(_mgTime * 6.5f) * 9.0f;

    if ((esp_random() % 3) == 0) {
        spawnBurst(_m.ex[0], _m.ey[0], 1, C_CYAN, C_EMERALD, 6.0f, 22.0f, false, 1);
    }

    if (_mgTime > 0.22f && in.justPressed) {
        _m.actionDone = true;
        float dx = _m.ex[0] - (float)CANVAS_CX;
        float dy = _m.ey[0] - 46.0f;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist <= _m.valueA + 8.0f) {
            addHitstop(0.075f);
            spawnBurst(CANVAS_CX, 46.0f, 32, C_CYAN, C_GOLD, 50.0f, 155.0f, false, 2);
            resolveOutcome(true, "CAUGHT!");
        } else {
            resolveOutcome(false, "WHIFF!");
        }
        return;
    }

    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "ESCAPED!");
    }
}

void RedWareGame::renderMgWisp(GfxCanvas& gfx) {
    drawNightForestBg(gfx, 10.0f, C_CYAN);

    // Glowing catch ring above Red
    float dx = _m.ex[0] - (float)CANVAS_CX;
    float dy = _m.ey[0] - 46.0f;
    bool inZone = (dx * dx + dy * dy) <= (_m.valueA + 8.0f) * (_m.valueA + 8.0f);
    uint16_t ringCol = inZone ? C_EMERALD : C_GOLD;
    gfx.drawCircle(CANVAS_CX, 46, (int)_m.valueA, ringCol);
    gfx.drawCircle(CANVAS_CX, 46, (int)_m.valueA - 1, inZone ? C_WHITE : ringCol);

    // Red Riding Hood ready in center
    int jumpY = (_outcome == Outcome::WON) ? -14 : 0;
    AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.6f);
    gfx.fillEllipseShadow(CANVAS_CX, 100, 14, 4);
    gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, 100 + jumpY, 2, _m.evx[0] < 0);

    // Glowing Will-o'-Wisp
    if (_outcome != Outcome::WON) {
        uint8_t wFr = GfxCanvas::animFrame(SPR_WISP, ANIM_RUN, _mgTime * 1.8f);
        gfx.drawSprite(SPR_WISP, wFr, (int)_m.ex[0], (int)_m.ey[0], 1, _m.evx[0] < 0);
    }
}

// =========================================================================
//                     8. MG_FLAPPY (CLOAK GLIDE VS CROWS)
// =========================================================================

void RedWareGame::updateMgFlappy(float dt, const InputState& in) {
    if (in.justPressed) {
        _m.pvy = -126.0f;
        spawnBurst(_m.px - 6.0f, _m.py + 4.0f, 5, C_CRIMSON, C_WHITE, 18.0f, 55.0f, false, 1);
    }

    _m.pvy += 335.0f * dt;
    if (_m.pvy > 145.0f) _m.pvy = 145.0f;
    _m.py += _m.pvy * dt;

    if (_m.py < 12.0f) {
        _m.py = 12.0f;
        _m.pvy = 15.0f;
    }
    if (_m.py > 96.0f) {
        resolveOutcome(false, "THORNS!");
        return;
    }

    for (int i = 0; i < _m.count; ++i) {
        _m.ex[i] += _m.evx[i] * dt;
        float cy = _m.ey[i] + sinf(_mgTime * 5.0f + i * 1.7f) * 5.0f;
        float dx = fabsf(_m.ex[i] - _m.px);
        float dy = fabsf(cy - _m.py);
        if (dx < 11.0f && dy < 10.0f) {
            resolveOutcome(false, "PECKED!");
            return;
        }
    }

    if (_mgTime >= _mgDuration) {
        resolveOutcome(true, "SOARED!");
    }
}

void RedWareGame::renderMgFlappy(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 12, 12, 34, 34, 22, 56);

    // Scrolling misty cliffs
    int off = ((int)(_mgTime * 90.0f)) % 44;
    for (int x = -44; x < CANVAS_W + 44; x += 44) {
        gfx.fillTriangle(x - off, 96, x - off + 22, 62, x - off + 44, 96, rgb565BE(20, 16, 36));
    }

    // Spiky thorn floor at y = 96..106
    gfx.fillRect(0, 98, CANVAS_W, 9, rgb565BE(24, 14, 28));
    for (int x = -8; x < CANVAS_W + 8; x += 8) {
        int sx = x - (((int)(_mgTime * 110.0f)) % 8);
        gfx.fillTriangle(sx, 98, sx + 4, 91, sx + 8, 98, rgb565BE(130, 38, 62));
    }

    // Gliding Red Riding Hood
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.pvy < 0 ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
    gfx.drawSprite(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                   _outcome == Outcome::LOST ? TINT_CRIMSON : TINT_NONE);

    // Swooping Forest Crows!
    for (int i = 0; i < _m.count; ++i) {
        float cy = _m.ey[i] + sinf(_mgTime * 5.0f + i * 1.7f) * 5.0f;
        uint8_t cFr = GfxCanvas::animFrame(SPR_CROW, ANIM_RUN, _mgTime * 2.4f + i * 0.3f);
        gfx.drawSprite(SPR_CROW, cFr, (int)_m.ex[i], (int)cy, 1, true);
    }
}

// =========================================================================
//                    9. MG_SPORES (POP THE POISON SPORES)
// =========================================================================

void RedWareGame::updateMgSpores(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) {
        _m.cooldown -= dt;
    } else {
        _m.valueA += _m.valueB * dt;
        if (_m.valueA >= 234.0f) { _m.valueA = 234.0f; _m.valueB = -fabsf(_m.valueB); }
        if (_m.valueA <= 34.0f)  { _m.valueA = 34.0f;  _m.valueB = fabsf(_m.valueB); }
    }

    if (_mgTime > 0.18f && _m.cooldown <= 0.0f && in.justPressed) {
        int hitIdx = -1;
        for (int i = 0; i < _m.count; ++i) {
            if (!_m.eAlive[i]) continue;
            if (fabsf(_m.valueA - _m.ex[i]) <= 22.0f) {
                hitIdx = i;
                break;
            }
        }
        if (hitIdx >= 0) {
            _m.eAlive[hitIdx] = false;
            _m.targetCount--;
            _m.px = _m.ex[hitIdx];
            _m.actionTimer = 0.22f;
            addShake(3.0f);
            spawnBurst(_m.ex[hitIdx], 72.0f, 18, C_VIOLET, C_EMERALD, 35.0f, 115.0f, true, 2);
            if (_m.targetCount <= 0) {
                addHitstop(0.06f);
                resolveOutcome(true, "POPPED!");
                return;
            }
        } else {
            _m.cooldown = 0.18f;
            addShake(1.8f);
        }
    }

    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "SPORED!");
    }
}

void RedWareGame::renderMgSpores(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 86, 12, 10, 28, 22, 14, 42);
    // Giant horizontal mossy log
    gfx.fillRect(16, 84, 236, 18, rgb565BE(74, 46, 28));
    gfx.fillRect(16, 84, 236, 4,  rgb565BE(52, 128, 58));
    gfx.drawRect(16, 84, 236, 18, C_OUTLINE);

    // Live Spore Mushrooms!
    for (int i = 0; i < _m.count; ++i) {
        if (!_m.eAlive[i]) continue;
        int hop = (int)(fabsf(sinf(_mgTime * 6.0f + i * 1.4f)) * 4.0f);
        uint8_t mFr = GfxCanvas::animFrame(SPR_MUSHROOM, ANIM_IDLE, _mgTime * 1.5f + i * 0.2f);
        gfx.drawSpriteFeet(SPR_MUSHROOM, mFr, (int)_m.ex[i], 85 - hop, 1, false);
    }

    // Flash-stomp Red when popping!
    if (_m.actionTimer > 0.0f) {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_ATTACK, _mgTime * 2.0f);
        gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 76, 1, false);
    }

    // Bright sweeping target reticle!
    int rx = (int)_m.valueA;
    int ry = 72;
    bool lockedOn = false;
    for (int i = 0; i < _m.count; ++i) {
        if (_m.eAlive[i] && fabsf(_m.valueA - _m.ex[i]) <= 22.0f) lockedOn = true;
    }
    uint16_t retCol = (_m.cooldown > 0.0f) ? C_CRIMSON : (lockedOn ? C_EMERALD : C_GOLD);
    gfx.drawCircle(rx, ry, 14, retCol);
    gfx.drawCircle(rx, ry, 13, lockedOn ? C_WHITE : retCol);
    gfx.drawHLine(rx - 18, ry, 8, retCol);
    gfx.drawHLine(rx + 11, ry, 8, retCol);
    gfx.drawVLine(rx, ry - 18, 8, retCol);
    gfx.drawVLine(rx, ry + 11, 8, retCol);
}

// =========================================================================
//                    10. MG_BEAR (SLEEPING BEAR SNEAK)
// =========================================================================

void RedWareGame::updateMgBear(float dt, const InputState& in) {
    bool running = in.down;
    if (running) {
        _m.px += (94.0f + _diffLevel * 6.0f) * _speedMult * dt;
    }

    _m.timerA -= dt;
    if (_m.step == 0 && _m.timerA <= 0.0f) {
        _m.step   = 1; // Twitching / waking up!
        _m.timerA = 0.48f / _speedMult;
    } else if (_m.step == 1 && _m.timerA <= 0.0f) {
        _m.step   = 2; // AWAKE & GLARING!
        _m.timerA = 0.68f / _speedMult;
        _m.timerB = 0.0f;
        addShake(2.0f);
    } else if (_m.step == 2) {
        _m.timerB += dt;
        if (running && _m.timerB > 0.085f) {
            resolveOutcome(false, "ROAAAR!");
            return;
        }
        if (_m.timerA <= 0.0f) {
            _m.step   = 0;
            _m.timerA = 0.85f / _speedMult;
        }
    }

    if (_m.px >= 224.0f) {
        resolveOutcome(true, "SNEAKY!");
        return;
    }
    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "TOO SLOW!");
    }
}

void RedWareGame::renderMgBear(GfxCanvas& gfx) {
    drawNightForestBg(gfx, 0.0f, C_AMBER);

    // Finish goal golden basket / checkered post at x = 232
    gfx.fillRect(234, 58, 3, 35, C_GOLD);
    gfx.fillTriangle(237, 58, 256, 65, 237, 72, C_EMERALD);

    // Giant Brown Bear in midground (scale 2!)
    AnimId bAnim = (_m.step == 2) ? ANIM_ATTACK : (_m.step == 1 ? ANIM_SPECIAL : ANIM_IDLE);
    uint8_t bFr = GfxCanvas::animFrame(SPR_BEAR, bAnim, _mgTime * (_m.step == 2 ? 1.8f : 0.7f));
    gfx.fillEllipseShadow(152, 88, 26, 5);
    gfx.drawSpriteFeet(SPR_BEAR, bFr, 152, 88, 2, true,
                       (_m.step == 2) ? TINT_CRIMSON : TINT_NONE);

    if (_m.step == 0) {
        int zy = 26 - ((int)(_mgTime * 14.0f) % 10);
        gfx.drawTextOutlined(168, zy, "ZZZ", C_CYAN, C_OUTLINE, 1);
    } else if (_m.step == 1) {
        gfx.drawTextOutlined(148, 16, "?!", C_GOLD, C_OUTLINE, 2);
    } else {
        gfx.drawTextOutlinedCentered(152, 14, "STOP!!", C_RED_BRIGHT, C_OUTLINE, 2);
    }

    // Red sneaking along the foreground path!
    AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_btnDownVisual ? ANIM_RUN : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 9, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false);
}

// =========================================================================
//               11. BOSS 1: BIG BAD WOLF BOSS (3-HIT PARRY!)
// =========================================================================

void RedWareGame::updateMgBossWolf(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_m.step == 0) {
        // Coiling / telegraphing lunge
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.evx[0] = -(225.0f + (3 - _m.count) * 32.0f) * (0.9f + 0.1f * _speedMult);
            addShake(2.2f);
        }
    } else if (_m.step == 1) {
        // Lunging across the widescreen!
        _m.ex[0] += _m.evx[0] * dt;

        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.22f;
            if (_m.ex[0] >= 52.0f && _m.ex[0] <= 126.0f) {
                // PERFECT PARRY!
                _m.count--;
                addHitstop(0.09f);
                addFlash(C_WHITE, 0.08f);
                addShake(5.5f);
                spawnBurst(_m.ex[0] - 10.0f, 66.0f, 30, C_GOLD, C_RED_BRIGHT, 60.0f, 165.0f, true, 2);
                if (_m.count <= 0) {
                    resolveOutcome(true, "WOLF KO!!");
                    return;
                }
                _m.step   = 2; // Recoil back
                _m.timerA = 0.55f;
                return;
            } else {
                // Early whiff
                _m.cooldown = 0.24f;
            }
        }

        if (_m.ex[0] < 52.0f) {
            resolveOutcome(false, "MAULED!");
            return;
        }
    } else if (_m.step == 2) {
        // Knocked back to right side
        _m.ex[0] += (206.0f - _m.ex[0]) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.ex[0]  = 206.0f;
            _m.step   = 0;
            _m.timerA = randf(0.55f, 0.90f);
        }
    }

    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "TIME UP!");
    }
}

void RedWareGame::renderMgBossWolf(GfxCanvas& gfx) {
    // Crimson Boss Arena!
    gfx.fillGradientV(0, 96, 30, 4, 24, 58, 10, 26);
    gfx.fillCircle(CANVAS_CX, 44, 30, rgb565BE(130, 14, 30));
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(34, 18, 28));
    gfx.drawHLine(0, 94, CANVAS_W, C_CRIMSON);

    // Boss HP Gems top-right
    gfx.drawTextOutlined(168, 4, "WOLF", C_RED_BRIGHT, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        uint16_t gem = (i < _m.count) ? C_RED_BRIGHT : rgb565BE(46, 32, 48);
        gfx.fillCircle(206 + i * 14, 7, 4, gem);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    // Glowing Golden PARRY ZONE on the ground in front of Red!
    bool wolfInZone = (_m.step == 1 && _m.ex[0] >= 52.0f && _m.ex[0] <= 126.0f);
    uint16_t zCol = wolfInZone ? C_EMERALD : C_GOLD;
    gfx.fillRectBlend50(58, 89, 54, 6, zCol);
    gfx.drawRect(58, 89, 54, 6, wolfInZone ? C_WHITE : zCol);
    if (wolfInZone) {
        gfx.drawTextOutlined(66, 22, "NOW!!", C_EMERALD, C_OUTLINE, 2);
    }

    // Red Riding Hood (left)
    AnimId rAnim = (_m.actionTimer > 0.0f) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 10, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false,
                       (_m.cooldown > 0.0f) ? TINT_SILHOUETTE : TINT_NONE);

    // Golden slash arc when swinging!
    if (_m.actionTimer > 0.08f) {
        gfx.drawCircle((int)_m.px + 18, 76, 16, C_GOLD);
        gfx.drawCircle((int)_m.px + 19, 76, 15, C_WHITE);
    }

    // GIANT 48x48 WOLF BOSS AT 2x SCALE (96x96 logical = 192x192 physical!)
    AnimId bAnim = ANIM_IDLE;
    if (_outcome == Outcome::WON) bAnim = ANIM_DEATH;
    else if (_m.step == 2)        bAnim = ANIM_HIT;
    else if (_m.step == 1)        bAnim = ANIM_ATTACK;
    else if (_m.timerA < 0.35f)   bAnim = ANIM_SPECIAL;

    uint8_t bFr = GfxCanvas::animFrame(SPR_WOLF_BOSS, bAnim, _mgTime * 1.6f, _outcome != Outcome::WON);
    SpriteTint bTint = (_m.step == 2 && _m.timerA > 0.42f) ? TINT_WHITE : TINT_NONE;
    gfx.fillEllipseShadow((int)_m.ex[0], 96, 28, 6);
    gfx.drawSpriteFeet(SPR_WOLF_BOSS, bFr, (int)_m.ex[0], 96, 2, true, bTint);

    if (_m.step == 0 && _m.timerA < 0.36f) {
        gfx.drawTextOutlined((int)_m.ex[0] - 8, 16, "!", C_GOLD, C_OUTLINE, 2);
    }
}

// =========================================================================
//               12. BOSS 2: BELL WIDOW (3-HIT ORB REFLECT!)
// =========================================================================

void RedWareGame::updateMgBossWidow(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_m.step == 0) {
        // Charging cursed bell orb
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step    = 1; // Fire orb!
            _m.ex[1]   = 176.0f;
            _m.ey[1]   = 72.0f;
            _m.evx[1]  = -(172.0f + (3 - _m.count) * 26.0f) * (0.9f + 0.1f * _speedMult);
            addShake(1.8f);
        }
    } else if (_m.step == 1) {
        // Orb flying toward Red!
        _m.ex[1] += _m.evx[1] * dt;
        if (_m.count <= 2) {
            _m.ey[1] = 72.0f + sinf(_mgTime * 9.0f) * 8.0f;
        }
        if ((esp_random() % 2) == 0) {
            spawnBurst(_m.ex[1], _m.ey[1], 1, C_VIOLET, C_GOLD, 8.0f, 26.0f, false, 1);
        }

        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.22f;
            if (_m.ex[1] >= 44.0f && _m.ex[1] <= 108.0f) {
                // REFLECTED!!
                _m.step   = 2;
                _m.evx[1] = 350.0f;
                addHitstop(0.08f);
                addFlash(C_WHITE, 0.07f);
                addShake(4.0f);
                spawnBurst(_m.ex[1], _m.ey[1], 22, C_GOLD, C_CYAN, 50.0f, 145.0f, false, 2);
                return;
            } else {
                _m.cooldown = 0.24f;
            }
        }

        if (_m.ex[1] < 38.0f) {
            resolveOutcome(false, "CURSED!");
            return;
        }
    } else if (_m.step == 2) {
        // Reflected orb rockets right into Bell Widow!
        _m.ex[1] += _m.evx[1] * dt;
        _m.ey[1] += (64.0f - _m.ey[1]) * clampf(dt * 10.0f, 0.0f, 1.0f);
        if (_m.ex[1] >= 184.0f) {
            _m.count--;
            addHitstop(0.08f);
            addShake(5.5f);
            spawnBurst(198.0f, 64.0f, 32, C_GOLD, C_VIOLET, 60.0f, 165.0f, true, 2);
            if (_m.count <= 0) {
                resolveOutcome(true, "SHATTERED!");
                return;
            }
            _m.step   = 3; // Widow hit stun
            _m.timerA = 0.55f;
        }
    } else if (_m.step == 3) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step   = 0;
            _m.timerA = randf(0.50f, 0.80f);
        }
    }

    if (_mgTime >= _mgDuration) {
        resolveOutcome(false, "TIME UP!");
    }
}

void RedWareGame::renderMgBossWidow(GfxCanvas& gfx) {
    // Haunted violet belfry
    gfx.fillGradientV(0, 96, 18, 6, 36, 38, 12, 62);
    // Gothic arches in background
    for (int x = 24; x < CANVAS_W; x += 64) {
        gfx.drawCircle(x, 42, 22, rgb565BE(60, 26, 86));
        gfx.drawVLine(x - 22, 42, 54, rgb565BE(60, 26, 86));
        gfx.drawVLine(x + 22, 42, 54, rgb565BE(60, 26, 86));
    }
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(26, 16, 40));
    gfx.drawHLine(0, 94, CANVAS_W, C_VIOLET);

    // Boss HP Gems top-right
    gfx.drawTextOutlined(162, 4, "WIDOW", C_VIOLET, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        uint16_t gem = (i < _m.count) ? C_VIOLET : rgb565BE(40, 30, 52);
        gfx.fillCircle(206 + i * 14, 7, 4, gem);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    // Strike ring in front of Red!
    bool orbInZone = (_m.step == 1 && _m.ex[1] >= 44.0f && _m.ex[1] <= 108.0f);
    gfx.drawCircle(72, 74, 18, orbInZone ? C_EMERALD : C_CYAN);
    gfx.drawCircle(72, 74, 17, orbInZone ? C_WHITE : C_GOLD);
    if (orbInZone) {
        gfx.drawTextOutlined(56, 22, "HIT!!", C_GOLD, C_OUTLINE, 2);
    }

    // Red Riding Hood
    AnimId rAnim = (_m.actionTimer > 0.0f) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 10, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false,
                       (_m.cooldown > 0.0f) ? TINT_SILHOUETTE : TINT_NONE);

    // GIANT 48x48 BELL WIDOW AT 2x SCALE!
    AnimId bAnim = ANIM_IDLE;
    if (_outcome == Outcome::WON) bAnim = ANIM_DEATH;
    else if (_m.step == 3)        bAnim = ANIM_HIT;
    else if (_m.step == 0 && _m.timerA < 0.32f) bAnim = ANIM_ATTACK;

    uint8_t bFr = GfxCanvas::animFrame(SPR_BELL_WIDOW, bAnim, _mgTime * 1.5f, _outcome != Outcome::WON);
    int hoverY = 96 - (int)(sinf(_mgTime * 3.5f) * 4.0f);
    SpriteTint bTint = (_m.step == 3 && _m.timerA > 0.40f) ? TINT_WHITE : TINT_NONE;
    gfx.drawSpriteFeet(SPR_BELL_WIDOW, bFr, (int)_m.ex[0], hoverY, 2, true, bTint);

    // Flying Bell Orb!
    if (_m.step == 1 || _m.step == 2) {
        int ox = (int)_m.ex[1];
        int oy = (int)_m.ey[1];
        uint16_t outer = (_m.step == 2) ? C_GOLD : C_VIOLET;
        uint16_t mid   = (_m.step == 2) ? C_RED_BRIGHT : C_PINK;
        gfx.fillCircle(ox, oy, 9, outer);
        gfx.fillCircle(ox, oy, 6, mid);
        gfx.fillCircle(ox, oy, 3, C_WHITE);
    }
}
