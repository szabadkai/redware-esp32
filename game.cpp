#include "game.h"
#include "game_colors.h"
#include "display_rm67162.h"
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

void RedWareGame::loadPrefs() {
    Preferences prefs;
    if (prefs.begin("redware", true)) {
        _bestScore  = prefs.getInt("best", 0);
        _flipped180 = prefs.getBool("flip", false);
        prefs.getBytes("seen213", _seenMask, SEEN_BYTES);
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

bool RedWareGame::isSeen(MicrogameId id) const {
    if (id >= MG_TOTAL_COUNT) return true;
    return (_seenMask[id >> 3] & (1u << (id & 7))) != 0;
}

void RedWareGame::markSeen(MicrogameId id) {
    if (id >= MG_TOTAL_COUNT || isSeen(id)) return;
    _seenMask[id >> 3] |= (uint8_t)(1u << (id & 7));
    Preferences prefs;
    if (prefs.begin("redware", false)) {
        prefs.putBytes("seen213", _seenMask, SEEN_BYTES);
        prefs.end();
    }
}

int RedWareGame::countSeen() const {
    int c = 0;
    for (int i = 0; i < MG_TOTAL_COUNT; ++i) {
        if (isSeen((MicrogameId)i)) c++;
    }
    return c;
}

void RedWareGame::begin(DisplayRM67162* display) {
    _display = display;
    memset(_particles, 0, sizeof(_particles));
    memset(_ripples, 0, sizeof(_ripples));
    memset(&_m, 0, sizeof(_m));
    memset(_seenMask, 0, sizeof(_seenMask));
    loadPrefs();
    _phase = GamePhase::TITLE;
    _stageTheme = STAGE_ALL_MIX;
    _phaseTime = 0.0f;
    _globalTime = 0.0f;
}

void RedWareGame::startNewRun() {
    _lives       = MAX_LIVES;
    _score       = 0;
    _stageNum    = 1;
    _speedLevel  = 0;
    _speedMult   = 1.0f;
    _diffLevel   = 1;
    _bossCycle   = 0;
    _newRecord   = false;
    _lastRegular = MG_TOTAL_COUNT;
    refillDeck();
    bool firstBoss = (_stageTheme == STAGE_BOSS_RUSH);
    startIntermission(false, firstBoss, true, true);
}

void RedWareGame::refillDeck() {
    int lo = 0, hi = MG_REGULAR_COUNT;
    switch (_stageTheme) {
        case STAGE_FOREST:    lo = 0;   hi = 24;  break;
        case STAGE_COTTAGE:   lo = 24;  hi = 34;  break;
        case STAGE_CAMP:      lo = 34;  hi = 44;  break;
        case STAGE_WITCH:     lo = 44;  hi = 54;  break;
        case STAGE_HUNTER:    lo = 54;  hi = 64;  break;
        case STAGE_CARNIVAL:  lo = 64;  hi = 74;  break;
        case STAGE_RETRO:     lo = 74;  hi = 83;  break;
        case STAGE_ABSURD:    lo = 83;  hi = 92;  break;
        case STAGE_BAKERY:    lo = 92;  hi = 104; break;
        case STAGE_WOODS2:    lo = 104; hi = 116; break;
        case STAGE_SPORTS:    lo = 116; hi = 128; break;
        case STAGE_SPOOKY:    lo = 128; hi = 140; break;
        case STAGE_MUSIC:     lo = 140; hi = 152; break;
        case STAGE_BRAIN:     lo = 152; hi = 164; break;
        case STAGE_SEA:       lo = 164; hi = 176; break;
        case STAGE_RETRO2:    lo = 176; hi = 188; break;
        case STAGE_ABSURD2:   lo = 188; hi = 200; break;
        case STAGE_BOSS_RUSH: lo = 0;   hi = 0;   break;
        default:              lo = 0;   hi = MG_REGULAR_COUNT; break;
    }

    int unseenCnt = 0;
    int seenCnt = 0;
    uint16_t seenBuf[MG_REGULAR_COUNT];
    for (int id = lo; id < hi; ++id) {
        if (!isSeen((MicrogameId)id)) _deck[unseenCnt++] = (uint16_t)id;
        else                          seenBuf[seenCnt++] = (uint16_t)id;
    }
    auto shuffleSlice = [](uint16_t* arr, int n) {
        for (int i = n - 1; i > 0; --i) {
            int j = (int)(esp_random() % (uint32_t)(i + 1));
            uint16_t tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
        }
    };
    shuffleSlice(_deck, unseenCnt);
    shuffleSlice(seenBuf, seenCnt);
    for (int i = 0; i < seenCnt; ++i) _deck[unseenCnt + i] = seenBuf[i];
    _deckLen = unseenCnt + seenCnt;

    if (_deckLen > 1 && _lastRegular < MG_REGULAR_COUNT && _deck[0] == (uint16_t)_lastRegular) {
        uint16_t tmp = _deck[0];
        _deck[0] = _deck[_deckLen - 1];
        _deck[_deckLen - 1] = tmp;
    }
    _deckPos = 0;
}

MicrogameId RedWareGame::pickNextMicrogame() {
    if (_stageTheme == STAGE_BOSS_RUSH || (_stageNum % 6) == 0) {
        int idx = _bossCycle % NUM_BOSSES;
        if (_stageTheme >= STAGE_FOREST && _stageTheme <= STAGE_ABSURD2) {
            idx = ((int)_stageTheme - 1 + _bossCycle) % NUM_BOSSES;
        }
        _bossCycle++;
        return (MicrogameId)(MG_BOSS_WOLF + idx);
    }
    if (_deckPos >= _deckLen) refillDeck();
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

    float baseDur = (showSpeedUp || showBossBanner) ? 1.45f : (wasFirst ? 1.00f : 1.10f);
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

    markSeen(id);
    memset(&_m, 0, sizeof(_m));
    memset(_particles, 0, sizeof(_particles));
    initMicrogameState();
}

void RedWareGame::initMicrogameState() {
    if (_curMg < 10)       { initPack1(); return; }
    if (_curMg < 17)       { initPack2(); return; }
    if (_curMg < 24)       { initPack3(); return; }
    if (_curMg < 34)       { initStageCottage(); return; }
    if (_curMg < 44)       { initStageCamp(); return; }
    if (_curMg < 54)       { initStageWitch(); return; }
    if (_curMg < 64)       { initStageHunter(); return; }
    if (_curMg < 74)       { initStageCarnival(); return; }
    if (_curMg < 83)       { initStageRetro(); return; }
    if (_curMg < 92)       { initStageAbsurd(); return; }
    if (_curMg < 104)      { initStageBakery(); return; }
    if (_curMg < 116)      { initStageWoods2(); return; }
    if (_curMg < 128)      { initStageSports(); return; }
    if (_curMg < 140)      { initStageSpooky(); return; }
    if (_curMg < 152)      { initStageMusic(); return; }
    if (_curMg < 164)      { initStageBrain(); return; }
    if (_curMg < 176)      { initStageSea(); return; }
    if (_curMg < 188)      { initStageRetro2(); return; }
    if (_curMg < 200)      { initStageAbsurd2(); return; }
    initBosses();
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

void RedWareGame::addShake(float amount) { if (amount > _shakeMag) _shakeMag = amount; }
void RedWareGame::addFlash(uint16_t colBE, float dur) { _flashCol = colBE; _flashTime = dur; }
void RedWareGame::addHitstop(float dur) { if (dur > _hitstopTime) _hitstopTime = dur; }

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
        if (_ripples[i].alpha <= 0.0f) { _ripples[i] = {(float)x, (float)y, 3.0f, 1.0f}; return; }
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
        if (_ripples[i].alpha > 0.0f) { _ripples[i].r += 65.0f * dt; _ripples[i].alpha -= 3.5f * dt; }
    }
}

void RedWareGame::renderParticles(GfxCanvas& gfx) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        const Particle& p = _particles[i];
        if (p.life <= 0.0f) continue;
        int sz = (p.life < p.maxLife * 0.35f && p.size > 1) ? 1 : p.size;
        gfx.fillRect((int)p.x - sz / 2, (int)p.y - sz / 2, sz, sz, p.color);
    }
}

void RedWareGame::renderRipples(GfxCanvas& gfx) {
    for (int i = 0; i < MAX_RIPPLES; ++i) {
        if (_ripples[i].alpha <= 0.0f) continue;
        gfx.drawCircle((int)_ripples[i].x, (int)_ripples[i].y, (int)_ripples[i].r,
                       (_ripples[i].alpha > 0.5f) ? C_WHITE : C_GOLD);
    }
}

void RedWareGame::update(float dt, const InputState& in) {
    _globalTime += dt;
    _btnDownVisual = in.down;
    if (in.touchJustPressed) spawnRipple(in.touchX, in.touchY);

    if (_flipToastTimer > 0.0f) _flipToastTimer -= dt;
    if (_flashTime > 0.0f)      _flashTime -= dt;
    if (_shakeMag > 0.0f) { _shakeMag -= 24.0f * dt; if (_shakeMag < 0.0f) _shakeMag = 0.0f; }

    updateParticles(dt);
    if (_hitstopTime > 0.0f) { _hitstopTime -= dt; return; }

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
    gfx.resetOffset();
    renderRipples(gfx);

    if (_flashTime > 0.0f) gfx.flashOverlay(_flashCol);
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

// ---------- TITLE SCREEN (ALL 213 MIX + 18 STAGES + SEEN XXX/213!) ----------

void RedWareGame::updateTitle(float dt, const InputState& in) {
    (void)dt;
    if ((esp_random() % 18) == 0) {
        spawnBurst(randf(24.0f, 244.0f), randf(18.0f, 92.0f), 1, C_GOLD, C_CRIMSON, 4.0f, 16.0f, false, 1);
    }
    if (_phaseTime < 0.25f) return;

    if (in.btnAltJustPressed) {
        _stageTheme = (StageTheme)(((int)_stageTheme + 1) % STAGE_THEME_COUNT);
        _m.flagB = true;
        spawnBurst(CANVAS_CX, 54, 10, C_GOLD, C_CYAN, 20.0f, 65.0f, false, 1);
        return;
    }
    if (in.touchJustPressed) {
        if (in.touchX >= 224 && in.touchY <= 22) {
            _flipped180 = !_flipped180;
            if (_display) _display->setFlipped180(_flipped180);
            saveFlipPref(); _flipToastTimer = 1.2f; _m.flagB = true;
            return;
        }
        if (in.touchY >= 44 && in.touchY <= 64) {
            _stageTheme = (StageTheme)(((int)_stageTheme + 1) % STAGE_THEME_COUNT);
            _m.flagB = true;
            return;
        }
    }
    if (in.down && in.holdMs >= 800 && !_m.flagA) {
        _m.flagA = true;
        _flipped180 = !_flipped180;
        if (_display) _display->setFlipped180(_flipped180);
        saveFlipPref(); _flipToastTimer = 1.2f;
        return;
    }
    if (in.justReleased) {
        if (_m.flagA || _m.flagB) { _m.flagA = false; _m.flagB = false; return; }
        startNewRun();
    }
}

void RedWareGame::renderTitle(GfxCanvas& gfx) {
    drawNightForestBg(gfx, _globalTime * 16.0f, C_CRIMSON);

    for (int x = 0; x < 16; ++x) {
        uint16_t fold = ((x & 3) < 2) ? rgb565BE(118, 12, 28) : rgb565BE(74, 8, 20);
        gfx.drawVLine(x, 0, CANVAS_H, fold);
        gfx.drawVLine(CANVAS_W - 1 - x, 0, CANVAS_H, fold);
    }
    gfx.drawVLine(16, 0, CANVAS_H, C_GOLD);
    gfx.drawVLine(CANVAS_W - 17, 0, CANVAS_H, C_GOLD);

    static const SpriteId STAGE_MASCOT[STAGE_THEME_COUNT] = {
        SPR_WOLF, SPR_STAG, SPR_GRANDMA, SPR_WOODCUTTER, SPR_WITCH,
        SPR_HUNTER, SPR_PIP, SPR_GHOST_HUNTER, SPR_WOLF_DISGUISE,
        SPR_MOTHER, SPR_BOAR, SPR_BEAR, SPR_RAVEN, SPR_WREN,
        SPR_STRANGER, SPR_LOST_WISP, SPR_CAT_WOMAN, SPR_WOLF_DISGUISE, SPR_WOLF_BOSS
    };
    SpriteId guest = STAGE_MASCOT[_stageTheme];
    if (_stageTheme == STAGE_ALL_MIX) {
        static const SpriteId PARADE[10] = {
            SPR_WOLF, SPR_WOLF_DISGUISE, SPR_STAG, SPR_HUNTER, SPR_WITCH,
            SPR_WOODCUTTER, SPR_BEAR, SPR_GRANDMA, SPR_MOTHER, SPR_PIP
        };
        guest = PARADE[((int)(_globalTime / 1.8f)) % 10];
    }

    uint8_t redFr   = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _globalTime * 1.15f);
    uint8_t guestFr = GfxCanvas::animFrame(guest,   ANIM_IDLE, _globalTime * 1.15f);
    int gScale = (guest == SPR_WOLF_BOSS || guest == SPR_CAT_WOMAN) ? 1 : 2;
    gfx.fillEllipseShadow(44, 104, 18, 5);
    gfx.fillEllipseShadow(224, 104, 20, 5);
    gfx.drawSpriteFeet(SPR_RED, redFr,   44, 104, 2, false);
    gfx.drawSpriteFeet(guest,   guestFr, 224, 104, gScale, true);

    static const char* TITLE = "REDWARE!";
    int baseX = CANVAS_CX - gfx.textWidth(TITLE, 3) / 2;
    for (int i = 0; TITLE[i]; ++i) {
        char ch[2] = { TITLE[i], 0 };
        int bounce = (int)(sinf(_globalTime * 5.8f + i * 0.55f) * 3.0f);
        uint16_t col = (i < 3) ? C_RED_BRIGHT : (i < 7 ? C_GOLD : C_WHITE);
        gfx.drawTextOutlined(baseX + i * 18, 13 + bounce, ch, col, C_OUTLINE, 3);
    }

    gfx.fillRect(54, 46, 160, 15, rgb565BE(26, 12, 38));
    gfx.drawRect(54, 46, 160, 15, (_stageTheme == STAGE_ALL_MIX) ? C_GOLD : C_CYAN);
    char stgBuf[32];
    snprintf(stgBuf, sizeof(stgBuf), "< %s >", stageThemeName(_stageTheme));
    gfx.drawTextCentered(CANVAS_CX, 50, stgBuf, (_stageTheme == STAGE_ALL_MIX) ? C_CREAM : C_CYAN, 1, false);

    char statBuf[36];
    snprintf(statBuf, sizeof(statBuf), "BEST:%02d  SEEN:%03d/213", _bestScore, countSeen());
    gfx.drawTextOutlinedCentered(CANVAS_CX, 68, statBuf, C_GOLD, C_OUTLINE, 1);

    if (((int)(_globalTime * 3.2f) & 1) == 0) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 87, "BTN1:PLAY  BTN2:STAGE", C_WHITE, C_CRIMSON, 1);
    } else {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 87, "BTN1:PLAY  BTN2:STAGE", C_GOLD, C_OUTLINE, 1);
    }
    gfx.drawTextCentered(CANVAS_CX, 104, "HOLD TO FLIP 180", rgb565BE(155, 145, 180), 1, false);
}

// ---------- INTERMISSION ----------

void RedWareGame::updateIntermission(float dt, const InputState& in) {
    (void)dt;
    bool earlySkip = (_phaseTime > 0.65f && !_interSpeedUp && !_interBossNext && in.justPressed);
    if (_phaseTime >= _interDur || earlySkip) {
        if (_lives <= 0) {
            _phase = GamePhase::GAME_OVER;
            _phaseTime = 0.0f;
            if (_score > _bestScore) { _bestScore = _score; _newRecord = true; saveBestScore(); }
            return;
        }
        startMicrogame(pickNextMicrogame());
    }
}

void RedWareGame::renderIntermission(GfxCanvas& gfx) {
    if (_interBossNext) {
        gfx.fillGradientV(0, CANVAS_H, 28, 6, 36, 10, 2, 16);
        bool flash = (((int)(_phaseTime * 10.0f)) & 1) == 0;
        for (int x = -16; x < CANVAS_W + 16; x += 16) {
            int sx = x + (int)(_phaseTime * 60.0f) % 16;
            gfx.fillRect(sx, 0, 8, 9, flash ? C_CRIMSON : C_GOLD);
            gfx.fillRect(sx, CANVAS_H - 9, 8, 9, flash ? C_CRIMSON : C_GOLD);
        }
        static const SpriteId BOSS_PREV[NUM_BOSSES] = {
            SPR_WOLF_BOSS, SPR_BELL_WIDOW, SPR_TOLLKEEPER, SPR_BRIAR_HART,
            SPR_WITCH, SPR_HUNTER, SPR_WOLF_BOSS, SPR_WOLF_BOSS,
            SPR_BEAR, SPR_TREE, SPR_GHOST_HUNTER, SPR_CAT_WOMAN, SPR_BRIAR_HART
        };
        int idx = _bossCycle % NUM_BOSSES;
        if (_stageTheme >= STAGE_FOREST && _stageTheme <= STAGE_ABSURD2) {
            idx = ((int)_stageTheme - 1 + _bossCycle) % NUM_BOSSES;
        }
        SpriteId previewBoss = BOSS_PREV[idx];
        int bScale = (previewBoss == SPR_BRIAR_HART || previewBoss == SPR_CAT_WOMAN) ? 1 : 2;
        uint8_t bFr = GfxCanvas::animFrame(previewBoss, ANIM_SPECIAL, _phaseTime);
        gfx.drawSprite(previewBoss, bFr, CANVAS_CX, 64, bScale, true, flash ? TINT_CRIMSON : TINT_SILHOUETTE);

        int yOff = (int)(sinf(_phaseTime * 16.0f) * 2.0f);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 20 + yOff, "BOSS STAGE!", flash ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 3);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 94, "WIN TO RESTORE +1 HEART!", C_WHITE, C_OUTLINE, 1);
        return;
    }

    if (_interSpeedUp) {
        gfx.fillGradientV(0, CANVAS_H, 44, 14, 10, 18, 6, 26);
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

    drawNightForestBg(gfx, _stageNum * 32.0f + _phaseTime * 20.0f, C_GOLD);

    gfx.fillRect(0, 0, CANVAS_W, 18, rgb565BE(14, 10, 26));
    gfx.drawHLine(0, 18, CANVAS_W, rgb565BE(74, 52, 92));
    for (int i = 0; i < MAX_LIVES; ++i) {
        bool justLost = (!_interFirst && !_interPrevWon && i == _lives);
        gfx.drawHeart(18 + i * 16, 9, i < _lives, justLost);
    }

    char hudBuf[32];
    snprintf(hudBuf, sizeof(hudBuf), "SCORE %02d  %.1fX", _score, _speedMult);
    gfx.drawText(152, 6, hudBuf, C_GOLD, 1, false);

    char stgBuf[20];
    snprintf(stgBuf, sizeof(stgBuf), "STAGE %02d", _stageNum);
    float pop = clampf(_phaseTime * 5.0f, 0.0f, 1.0f);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 25 + (int)((1.0f - pop) * -14.0f), stgBuf, C_WHITE, C_OUTLINE, 2);

    if (_interFirst) {
        uint8_t fr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _phaseTime * 1.3f);
        gfx.fillEllipseShadow(CANVAS_CX, 104, 16, 4);
        gfx.drawSpriteFeet(SPR_RED, fr, CANVAS_CX, 104, 2, false);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 46, stageThemeName(_stageTheme), C_GOLD, C_OUTLINE, 1);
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

// ---------- GAME OVER ----------

void RedWareGame::updateGameOver(float dt, const InputState& in) {
    (void)dt;
    if (_phaseTime < 0.70f) return;
    if (in.btnAltJustPressed) { _phase = GamePhase::TITLE; _phaseTime = 0.0f; return; }
    if (in.justPressed) startNewRun();
}

void RedWareGame::renderGameOver(GfxCanvas& gfx) {
    gfx.fillGradientV(0, CANVAS_H, 28, 6, 18, 8, 4, 12);
    uint8_t wolfFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_ATTACK, _phaseTime * 0.9f);
    uint8_t redFr  = GfxCanvas::animFrame(SPR_RED,  ANIM_DEATH,  _phaseTime * 0.7f, false);
    gfx.drawSpriteFeet(SPR_RED,  redFr,  52, 106, 2, false);
    gfx.drawSpriteFeet(SPR_WOLF, wolfFr, 218, 106, 2, true);

    gfx.drawTextOutlinedCentered(CANVAS_CX, 12, "GAME OVER", C_RED_BRIGHT, C_OUTLINE, 3);
    char scBuf[32];
    snprintf(scBuf, sizeof(scBuf), "SCORE: %02d", _score);
    gfx.drawTextOutlinedCentered(CANVAS_CX, 44, scBuf, C_WHITE, C_OUTLINE, 2);

    char hiBuf[40];
    snprintf(hiBuf, sizeof(hiBuf), _newRecord ? "NEW BEST:%02d! SEEN:%03d/213" : "BEST:%02d  SEEN:%03d/213",
             _bestScore, countSeen());
    gfx.drawTextOutlinedCentered(CANVAS_CX, 68, hiBuf, _newRecord ? C_EMERALD : C_GOLD, C_OUTLINE, 1);

    if (_phaseTime > 0.70f && (((int)(_phaseTime * 3.5f)) & 1) == 0) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 92, "BTN1:RETRY  BTN2:MENU", C_CREAM, C_CRIMSON, 1);
    }
}

// ---------- MICROGAME DISPATCH (ALL 213!) ----------

void RedWareGame::updateMicrogame(float dt, const InputState& in) {
    if (_bannerTimer > 0.0f) _bannerTimer -= dt;

    if (_outcome != Outcome::PENDING) {
        _outcomeTime += dt;
        float endHold = _isBossStage ? 0.95f : 0.65f;
        if (_outcomeTime >= endHold) {
            bool won = (_outcome == Outcome::WON);
            bool healed = false;
            if (won) {
                _score++;
                if (_score > _bestScore) { _bestScore = _score; _newRecord = true; saveBestScore(); }
                if (_isBossStage && _lives < MAX_LIVES) { _lives++; healed = true; }
            } else {
                _lives--;
            }

            _stageNum++;
            _diffLevel = (_stageNum >= 14) ? 3 : ((_stageNum >= 7) ? 2 : 1);

            bool triggerSpeed = false;
            if (_lives > 0 && !_isBossStage && ((_stageNum - 1) % 4) == 0 && _speedLevel < 5) {
                _speedLevel++;
                _speedMult = 1.0f + 0.16f * (float)_speedLevel;
                triggerSpeed = true;
            }
            bool nextIsBoss = (_lives > 0 && (_stageTheme == STAGE_BOSS_RUSH || (_stageNum % 6) == 0));

            startIntermission(triggerSpeed && !nextIsBoss, nextIsBoss, won, false);
            _interHealed = healed;
        }
        return;
    }

    _mgTime += dt;

    if (_curMg < 24) {
        switch (_curMg) {
            case MG_JUMP:          updateMgJump(dt, in); break;
            case MG_SLASH:         updateMgSlash(dt, in); break;
            case MG_HIDE:          updateMgHide(dt, in); break;
            case MG_CHOP:          updateMgChop(dt, in); break;
            case MG_IMPOSTOR:      updateMgImpostor(dt, in); break;
            case MG_MASH:          updateMgMash(dt, in); break;
            case MG_WISP:          updateMgWisp(dt, in); break;
            case MG_FLAPPY:        updateMgFlappy(dt, in); break;
            case MG_SPORES:        updateMgSpores(dt, in); break;
            case MG_BEAR:          updateMgBear(dt, in); break;
            case MG_STAG_LEAP:     updateMgStagLeap(dt, in); break;
            case MG_HUNTER_DODGE:  updateMgHunterDodge(dt, in); break;
            case MG_GHOST_LANTERN: updateMgGhostLantern(dt, in); break;
            case MG_CAKE_STACK:    updateMgCakeStack(dt, in); break;
            case MG_RAVEN_STEAL:   updateMgRavenSteal(dt, in); break;
            case MG_CAT_BALANCE:   updateMgCatBalance(dt, in); break;
            case MG_PIP_FIND:      updateMgPipFind(dt, in); break;
            case MG_WISP_LANTERN:  updateMgWispLantern(dt, in); break;
            case MG_BRIDGE_DASH:   updateMgBridgeDash(dt, in); break;
            case MG_STRANGER_DOOR: updateMgStrangerDoor(dt, in); break;
            case MG_WOLF_TUG:      updateMgWolfTug(dt, in); break;
            case MG_STAR_WISH:     updateMgStarWish(dt, in); break;
            case MG_BELL_RING:     updateMgBellRing(dt, in); break;
            case MG_BASKET_TOSS:   updateMgBasketToss(dt, in); break;
            default: break;
        }
    } else if (_curMg < 34)  { updateStageCottage(dt, in); }
    else if (_curMg < 44)    { updateStageCamp(dt, in); }
    else if (_curMg < 54)    { updateStageWitch(dt, in); }
    else if (_curMg < 64)    { updateStageHunter(dt, in); }
    else if (_curMg < 74)    { updateStageCarnival(dt, in); }
    else if (_curMg < 83)    { updateStageRetro(dt, in); }
    else if (_curMg < 92)    { updateStageAbsurd(dt, in); }
    else if (_curMg < 104)   { updateStageBakery(dt, in); }
    else if (_curMg < 116)   { updateStageWoods2(dt, in); }
    else if (_curMg < 128)   { updateStageSports(dt, in); }
    else if (_curMg < 140)   { updateStageSpooky(dt, in); }
    else if (_curMg < 152)   { updateStageMusic(dt, in); }
    else if (_curMg < 164)   { updateStageBrain(dt, in); }
    else if (_curMg < 176)   { updateStageSea(dt, in); }
    else if (_curMg < 188)   { updateStageRetro2(dt, in); }
    else if (_curMg < 200)   { updateStageAbsurd2(dt, in); }
    else                     { updateBosses(dt, in); }
}

void RedWareGame::renderMicrogame(GfxCanvas& gfx) {
    if (_curMg < 24) {
        switch (_curMg) {
            case MG_JUMP:          renderMgJump(gfx); break;
            case MG_SLASH:         renderMgSlash(gfx); break;
            case MG_HIDE:          renderMgHide(gfx); break;
            case MG_CHOP:          renderMgChop(gfx); break;
            case MG_IMPOSTOR:      renderMgImpostor(gfx); break;
            case MG_MASH:          renderMgMash(gfx); break;
            case MG_WISP:          renderMgWisp(gfx); break;
            case MG_FLAPPY:        renderMgFlappy(gfx); break;
            case MG_SPORES:        renderMgSpores(gfx); break;
            case MG_BEAR:          renderMgBear(gfx); break;
            case MG_STAG_LEAP:     renderMgStagLeap(gfx); break;
            case MG_HUNTER_DODGE:  renderMgHunterDodge(gfx); break;
            case MG_GHOST_LANTERN: renderMgGhostLantern(gfx); break;
            case MG_CAKE_STACK:    renderMgCakeStack(gfx); break;
            case MG_RAVEN_STEAL:   renderMgRavenSteal(gfx); break;
            case MG_CAT_BALANCE:   renderMgCatBalance(gfx); break;
            case MG_PIP_FIND:      renderMgPipFind(gfx); break;
            case MG_WISP_LANTERN:  renderMgWispLantern(gfx); break;
            case MG_BRIDGE_DASH:   renderMgBridgeDash(gfx); break;
            case MG_STRANGER_DOOR: renderMgStrangerDoor(gfx); break;
            case MG_WOLF_TUG:      renderMgWolfTug(gfx); break;
            case MG_STAR_WISH:     renderMgStarWish(gfx); break;
            case MG_BELL_RING:     renderMgBellRing(gfx); break;
            case MG_BASKET_TOSS:   renderMgBasketToss(gfx); break;
            default: break;
        }
    } else if (_curMg < 34)  { renderStageCottage(gfx); }
    else if (_curMg < 44)    { renderStageCamp(gfx); }
    else if (_curMg < 54)    { renderStageWitch(gfx); }
    else if (_curMg < 64)    { renderStageHunter(gfx); }
    else if (_curMg < 74)    { renderStageCarnival(gfx); }
    else if (_curMg < 83)    { renderStageRetro(gfx); }
    else if (_curMg < 92)    { renderStageAbsurd(gfx); }
    else if (_curMg < 104)   { renderStageBakery(gfx); }
    else if (_curMg < 116)   { renderStageWoods2(gfx); }
    else if (_curMg < 128)   { renderStageSports(gfx); }
    else if (_curMg < 140)   { renderStageSpooky(gfx); }
    else if (_curMg < 152)   { renderStageMusic(gfx); }
    else if (_curMg < 164)   { renderStageBrain(gfx); }
    else if (_curMg < 176)   { renderStageSea(gfx); }
    else if (_curMg < 188)   { renderStageRetro2(gfx); }
    else if (_curMg < 200)   { renderStageAbsurd2(gfx); }
    else                     { renderBosses(gfx); }

    float rem = (_mgDuration > 0.01f) ? (1.0f - _mgTime / _mgDuration) : 0.0f;
    gfx.drawBombFuse(rem, millis(), _isBossStage);
    drawCommandBanner(gfx);
    if (_outcome != Outcome::PENDING) drawOutcomeOverlay(gfx);
}

void RedWareGame::drawNightForestBg(GfxCanvas& gfx, float scrollX, uint16_t moonCol) {
    gfx.fillGradientV(0, 92, 10, 8, 28, 28, 16, 46);
    for (int i = 0; i < 18; ++i) {
        int sx = (i * 53 + 17) % CANVAS_W;
        int sy = 6 + ((i * 29) % 44);
        bool bright = (((int)(_globalTime * 4.0f) + i) & 3) == 0;
        gfx.putPixel(sx, sy, bright ? C_WHITE : rgb565BE(110, 118, 160));
    }
    gfx.fillCircleBlend50(216, 26, 20, moonCol);
    gfx.fillCircle(216, 26, 15, moonCol);
    gfx.fillCircle(222, 22, 12, rgb565BE(14, 10, 32));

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
    gfx.fillRect(0, 92, CANVAS_W, 28, C_DIRT);
    gfx.drawHLine(0, 92, CANVAS_W, C_DIRT_TOP);
    gfx.drawHLine(0, 93, CANVAS_W, rgb565BE(44, 72, 42));
}

void RedWareGame::drawCommandBanner(GfxCanvas& gfx) {
    gfx.resetOffset();
    if (_bannerTimer > 0.0f && _outcome == Outcome::PENDING) {
        int ribbonY = 26;
        gfx.fillRectBlend50(0, ribbonY - 4, CANVAS_W, 28, C_BLACK);
        gfx.drawHLine(0, ribbonY - 4, CANVAS_W, _isBossStage ? C_VIOLET : C_GOLD);
        gfx.drawHLine(0, ribbonY + 23, CANVAS_W, _isBossStage ? C_VIOLET : C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, ribbonY, _cmdText, C_GOLD, C_OUTLINE, 2);
        if (_hintText && _hintText[0]) {
            gfx.drawTextOutlinedCentered(CANVAS_CX, ribbonY + 16, _hintText, C_WHITE, C_OUTLINE, 1);
        }
    } else if (_outcome == Outcome::PENDING && _hintText && _hintText[0]) {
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
