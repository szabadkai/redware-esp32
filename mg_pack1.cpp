#include "game.h"
#include "game_colors.h"
#include <Arduino.h>
#include <math.h>

bool RedWareGame::initPack1() {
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
                _m.eType[i] = (i == 1 && _diffLevel == 3) ? 1 : 0;
            }
            return true;
        }
        case MG_SLASH: {
            _cmdText    = "WAIT... SLASH!";
            _hintText   = "TAP WHEN ! FLASHES";
            _mgDuration = 3.9f / _speedMult;
            _m.px       = 58.0f;
            _m.ex[0]    = 210.0f;
            _m.step     = 0;
            _m.timerA   = randf(1.05f, 1.95f) / _speedMult;
            _m.timerB   = (0.60f - 0.09f * (_diffLevel - 1)) / (0.85f + 0.15f * _speedMult);
            return true;
        }
        case MG_HIDE: {
            _cmdText    = "HIDE IN LIGHT!";
            _hintText   = "HOLD=HIDE  LET GO=RUN";
            _mgDuration = 4.6f / _speedMult;
            _m.px       = 30.0f;
            _m.py       = 94.0f;
            _m.ex[0]    = 134.0f;
            _m.step     = 0;
            _m.timerA   = 0.80f / _speedMult;
            _m.timerB   = 0.0f;
            return true;
        }
        case MG_CHOP: {
            _cmdText    = "CHOP!";
            _hintText   = "TAP IN GOLD ZONE";
            _mgDuration = 3.6f / _speedMult;
            _m.valueA   = 34.0f;
            _m.valueB   = (215.0f + _diffLevel * 40.0f) * _speedMult;
            float zW    = 52.0f - (_diffLevel - 1) * 10.0f;
            _m.ex[0]    = randf(78.0f, 188.0f - zW);
            _m.ex[1]    = zW;
            _m.actionDone = false;
            return true;
        }
        case MG_IMPOSTOR: {
            _cmdText    = "BONK WOLF!";
            _hintText   = "SPARE REAL GRANDMA!";
            _mgDuration = 2.95f / _speedMult;
            _m.flagA    = ((esp_random() % 100) < 55);
            _m.px       = 74.0f;
            _m.ex[0]    = 166.0f;
            _m.ey[0]    = 96.0f;
            _m.valueA   = 0.0f;
            return true;
        }
        case MG_MASH: {
            _cmdText       = "BREAK FREE!";
            _hintText      = "MASH THE BUTTON!";
            _mgDuration    = 3.6f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 6 + (_diffLevel - 1) * 2;
            _m.ex[0]       = 244.0f;
            return true;
        }
        case MG_WISP: {
            _cmdText    = "CATCH WISP!";
            _hintText   = "TAP IN GOLD RING";
            _mgDuration = 3.8f / _speedMult;
            bool fromLeft = (esp_random() & 1) == 0;
            _m.ex[0]    = fromLeft ? 14.0f : 254.0f;
            _m.evx[0]   = (fromLeft ? 1.0f : -1.0f) * (145.0f + _diffLevel * 22.0f) * _speedMult;
            _m.ey[0]    = 46.0f;
            _m.valueA   = 21.0f - (_diffLevel - 1) * 3.0f;
            return true;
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
            static const float LANES[5] = { 26.0f, 68.0f, 40.0f, 74.0f, 30.0f };
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i]    = 225.0f + i * (74.0f - _diffLevel * 4.0f);
                _m.ey[i]    = LANES[(i + (esp_random() % 5)) % 5];
                _m.evx[i]   = -spd;
                _m.eAlive[i]= true;
            }
            return true;
        }
        case MG_SPORES: {
            _cmdText       = "POP ALL!";
            _hintText      = "TAP ON MUSHROOM";
            _mgDuration    = 4.1f / _speedMult;
            _m.count       = (_diffLevel == 1) ? 2 : 3;
            _m.targetCount = _m.count;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i]     = (_m.count == 2) ? (84.0f + i * 100.0f) : (64.0f + i * 70.0f);
                _m.ey[i]     = 84.0f;
                _m.eAlive[i] = true;
            }
            _m.valueA   = 32.0f;
            _m.valueB   = (175.0f + _diffLevel * 32.0f) * _speedMult;
            _m.cooldown = 0.0f;
            return true;
        }
        case MG_BEAR: {
            _cmdText    = "SNEAK PAST!";
            _hintText   = "HOLD=RUN  RELEASE=STOP";
            _mgDuration = 4.6f / _speedMult;
            _m.px       = 26.0f;
            _m.py       = 92.0f;
            _m.step     = 0;
            _m.timerA   = 0.90f / _speedMult;
            _m.timerB   = 0.0f;
            return true;
        }
        default: return false;
    }
}

// 1. MG_JUMP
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
            _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true;
            spawnBurst(_m.px, groundY, 5, C_DIRT_TOP, C_CREAM, 15.0f, 45.0f, true, 1);
        }
    }
    bool anyAhead = false;
    for (int i = 0; i < _m.count; ++i) {
        _m.ex[i] += _m.evx[i] * dt;
        if (_m.ex[i] > 14.0f) anyAhead = true;
        float dx = fabsf(_m.ex[i] - _m.px);
        float dy = fabsf((_m.ey[i] - 9.0f) - (_m.py - 11.0f));
        if (dx < 11.0f && dy < 11.0f) { resolveOutcome(false, "GORED!"); return; }
    }
    if (!anyAhead || _mgTime >= _mgDuration) resolveOutcome(true, "CLEAR!");
}

void RedWareGame::renderMgJump(GfxCanvas& gfx) {
    drawNightForestBg(gfx, _mgTime * 110.0f * _speedMult, C_CREAM);
    gfx.fillEllipseShadow((int)_m.px, 93, _m.onGround ? 9 : 6, 3);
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

// 2. MG_SLASH
void RedWareGame::updateMgSlash(float dt, const InputState& in) {
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_mgTime > 0.22f && in.justPressed) {
            _m.flagA = true;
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
            _m.step = 2;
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
    gfx.fillGradientV(0, 106, 18, 4, 16, 46, 8, 22);
    gfx.fillCircleBlend50(CANVAS_CX, 56, 42, rgb565BE(120, 14, 28));
    gfx.fillCircle(CANVAS_CX, 56, 35, rgb565BE(152, 20, 36));
    gfx.fillCircle(CANVAS_CX, 56, 30, rgb565BE(196, 28, 46));
    gfx.fillRect(0, 0, CANVAS_W, 13, C_BLACK);
    gfx.fillRect(0, 92, CANVAS_W, 15, C_BLACK);

    AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    AnimId wAnim = (_outcome == Outcome::WON) ? ANIM_DEATH  : (_outcome == Outcome::LOST ? ANIM_ATTACK : ANIM_SPECIAL);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  rAnim, _mgTime * 1.4f, _outcome == Outcome::PENDING);
    uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, wAnim, _mgTime * 1.4f, _outcome == Outcome::PENDING);
    gfx.drawSpriteFeet(SPR_RED,  rFr, (int)_m.px,    92, 2, _outcome == Outcome::WON);
    gfx.drawSpriteFeet(SPR_WOLF, wFr, (int)_m.ex[0], 92, 2, true,
                       (_outcome == Outcome::WON && _outcomeTime < 0.14f) ? TINT_WHITE : TINT_NONE);

    if (_outcome == Outcome::WON) {
        gfx.drawLine(30, 74, 248, 38, C_WHITE, 3);
        gfx.drawLine(30, 77, 248, 41, C_CRIMSON, 2);
    }
    if (_m.step == 1 && _outcome == Outcome::PENDING) {
        gfx.drawLine(CANVAS_CX, 54, 10, 14, C_GOLD, 1);
        gfx.drawLine(CANVAS_CX, 54, 258, 14, C_GOLD, 1);
        gfx.drawLine(CANVAS_CX, 54, 10, 90, C_GOLD, 1);
        gfx.drawLine(CANVAS_CX, 54, 258, 90, C_GOLD, 1);
        gfx.fillCircle(CANVAS_CX, 52, 20, C_CRIMSON);
        gfx.drawRingThick(CANVAS_CX, 52, 21, 2, C_WHITE);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 41, "!", C_GOLD, C_OUTLINE, 3);
    } else if (_m.step == 0 && _outcome == Outcome::PENDING && _bannerTimer <= 0.0f) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "WAIT...", C_CREAM, C_OUTLINE, 1);
    }
}

// 3. MG_HIDE
void RedWareGame::updateMgHide(float dt, const InputState& in) {
    _m.hiding = in.down;
    _m.ex[0] = clampf(_m.px + 28.0f + sinf(_mgTime * 3.0f) * 18.0f, 60.0f, 210.0f);
    if (!_m.hiding) _m.px += (88.0f + _diffLevel * 6.0f) * _speedMult * dt;

    _m.timerA -= dt;
    if (_m.step == 0 && _m.timerA <= 0.0f) {
        _m.step = 1; _m.timerA = 0.50f / _speedMult;
    } else if (_m.step == 1 && _m.timerA <= 0.0f) {
        _m.step = 2; _m.timerA = 0.68f / _speedMult; _m.timerB = 0.0f;
    } else if (_m.step == 2) {
        _m.timerB += dt;
        if (!_m.hiding && _m.timerB > 0.075f) { resolveOutcome(false, "SPOTTED!"); return; }
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = 0.72f / _speedMult; }
    }
    if (_m.px >= 220.0f) { resolveOutcome(true, "SAFE!"); return; }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO LATE!");
}

void RedWareGame::renderMgHide(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 94, 8, 20, 22, 16, 40, 34);
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(34, 46, 32));
    gfx.drawHLine(0, 94, CANVAS_W, rgb565BE(70, 110, 62));

    gfx.fillRect(222, 54, 42, 40, rgb565BE(78, 46, 32));
    gfx.fillTriangle(216, 54, 243, 32, 268, 54, rgb565BE(132, 34, 40));
    gfx.fillRect(230, 68, 14, 26, C_GOLD);
    gfx.drawRect(230, 68, 14, 26, rgb565BE(46, 26, 18));

    int wx = (int)_m.ex[0], wy = 28;
    if (_m.step == 2) {
        gfx.fillTriangle(wx, wy + 8, (int)_m.px - 32, 95, (int)_m.px + 32, 95, C_EMERALD, true);
    } else if (_m.step == 1) {
        gfx.drawDottedLine(wx, wy + 8, (int)_m.px, 94, C_GOLD, 4);
        gfx.drawTextOutlined(wx - 4, 6, "!", C_GOLD, C_OUTLINE, 2);
    }
    uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, _m.step == 2 ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.4f);
    gfx.drawSprite(SPR_WITCH, wFr, wx, wy, 1, _m.px < _m.ex[0]);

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

// 4. MG_CHOP
void RedWareGame::updateMgChop(float dt, const InputState& in) {
    if (!_m.actionDone) {
        _m.valueA += _m.valueB * dt;
        if (_m.valueA >= 234.0f) { _m.valueA = 234.0f; _m.valueB = -fabsf(_m.valueB); }
        else if (_m.valueA <= 34.0f) { _m.valueA = 34.0f; _m.valueB = fabsf(_m.valueB); }
        if (_mgTime > 0.20f && in.justPressed) {
            _m.actionDone = true;
            float z0 = _m.ex[0], z1 = _m.ex[0] + _m.ex[1];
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
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
}

void RedWareGame::renderMgChop(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 86, 26, 14, 18, 52, 26, 20);
    gfx.fillRect(0, 82, CANVAS_W, 24, rgb565BE(36, 26, 22));
    gfx.drawHLine(0, 82, CANVAS_W, rgb565BE(88, 62, 42));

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
    gfx.fillRect(32, 89, 204, 12, C_OUTLINE);
    gfx.drawRect(32, 89, 204, 12, C_CREAM);
    int zx = (int)_m.ex[0], zw = (int)_m.ex[1];
    gfx.fillRect(zx, 91, zw, 8, C_GOLD);
    gfx.fillRect(zx + zw / 2 - 2, 91, 4, 8, C_WHITE);
    int cx = (int)_m.valueA;
    gfx.fillRect(cx - 2, 86, 5, 18, C_RED_BRIGHT);
    gfx.drawVLine(cx, 86, 18, C_WHITE);
}

// 5. MG_IMPOSTOR
void RedWareGame::updateMgImpostor(float dt, const InputState& in) {
    (void)dt;
    _m.valueA = clampf((_mgTime - 0.10f) * 3.4f, 0.0f, 1.0f);
    if (_mgTime > 0.28f && in.justPressed) {
        _m.actionDone = true;
        if (_m.flagA) {
            addHitstop(0.08f);
            spawnBurst(166.0f, 56.0f, 28, C_GOLD, C_WHITE, 55.0f, 150.0f, true, 2);
            resolveOutcome(true, "BOPPED!");
        } else {
            resolveOutcome(false, "POOR GRANDMA!");
        }
        return;
    }
    if (_mgTime >= _mgDuration) {
        resolveOutcome(!_m.flagA, _m.flagA ? "WOLF GOT YOU!" : "SWEET GRANDMA!");
    }
}

void RedWareGame::renderMgImpostor(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 46, 26, 20, 26, 14, 14);
    for (int x = 0; x < CANVAS_W; x += 24) gfx.drawVLine(x, 0, 96, rgb565BE(32, 18, 14));
    gfx.fillRect(0, 92, CANVAS_W, 16, rgb565BE(64, 38, 24));
    gfx.fillRect(24, 52, 4, 12, C_CREAM);
    gfx.fillCircleBlend50(26, 49, 8, C_AMBER);
    gfx.fillCircle(26, 49, 3, C_AMBER);
    gfx.putPixel(26, 48, C_WHITE);

    gfx.fillRect(124, 22, 86, 72, rgb565BE(22, 12, 24));
    gfx.drawRect(123, 21, 88, 74, C_GOLD);

    SpriteId who = _m.flagA ? SPR_WOLF_DISGUISE : SPR_GRANDMA;
    AnimId anim = ANIM_IDLE;
    if (_outcome == Outcome::WON && _m.flagA)  anim = ANIM_DEATH;
    if (_outcome == Outcome::LOST && !_m.flagA) anim = ANIM_HIT;
    if (_m.flagA && _outcome == Outcome::PENDING && _m.valueA > 0.8f) anim = ANIM_ATTACK;

    uint8_t fr = GfxCanvas::animFrame(who, anim, _mgTime * 1.4f, _outcome == Outcome::PENDING);
    int knockY = (_outcome == Outcome::WON && _m.flagA) ? -(int)(_outcomeTime * 60.0f) : 0;
    gfx.drawSpriteFeet(who, fr, 166, 92 + knockY, 2, true,
                       (_outcome == Outcome::WON && _m.flagA && _outcomeTime < 0.14f) ? TINT_WHITE : TINT_NONE);

    if (_m.valueA >= 0.85f && _outcome == Outcome::PENDING) {
        if (_m.flagA) {
            if (((int)(_mgTime * 10.0f) & 1) == 0) gfx.drawTextOutlined(186, 26, "GRR!", C_RED_BRIGHT, C_OUTLINE, 1);
        } else {
            gfx.drawHeart(194, 30 - ((int)(_mgTime * 16.0f) % 10), true);
        }
    }
    int curW = (int)((1.0f - _m.valueA) * 44.0f);
    if (curW > 0) {
        gfx.fillRect(124, 22, curW, 72, C_CRIMSON);
        gfx.fillRect(210 - curW, 22, curW, 72, C_CRIMSON);
    }
    uint8_t redFr = GfxCanvas::animFrame(SPR_RED, _m.actionDone ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f, !_m.actionDone);
    gfx.drawSpriteFeet(SPR_RED, redFr, _m.actionDone ? 114 : 74, 94, 2, false);
}

// 6. MG_MASH
void RedWareGame::updateMgMash(float dt, const InputState& in) {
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
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TRAPPED!");
}

void RedWareGame::renderMgMash(GfxCanvas& gfx) {
    drawNightForestBg(gfx, 0.0f, C_VIOLET);
    int jitter = (_m.actionTimer > 0.0f) ? (((int)(_mgTime * 60.0f) & 1) ? 3 : -3) : 0;
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.actionTimer > 0.0f ? ANIM_ATTACK : ANIM_HIT, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_RED, rFr, 86 + jitter, 94, 2, false);
    if (_outcome != Outcome::WON) {
        uint8_t bFr = GfxCanvas::animFrame(SPR_BRAMBLE, ANIM_ATTACK, _mgTime * 1.6f);
        gfx.drawSpriteFeet(SPR_BRAMBLE, bFr, 86 - jitter, 98, 2, false);
    }
    bool wolfFlee = (_outcome == Outcome::WON);
    int wx = wolfFlee ? (int)_m.ex[0] + (int)(_outcomeTime * 220.0f) : (int)_m.ex[0];
    uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_RUN, _mgTime * 1.6f);
    gfx.drawSpriteFeet(SPR_WOLF, wFr, wx, 94, 2, !wolfFlee);

    gfx.fillRect(34, 14, 108, 12, C_OUTLINE);
    gfx.drawRect(34, 14, 108, 12, C_WHITE);
    int fillW = 104 * _m.count / _m.targetCount;
    if (fillW > 104) fillW = 104;
    gfx.fillRect(36, 16, fillW, 8, (_m.count * 2 >= _m.targetCount) ? C_EMERALD : C_AMBER);
    if (_outcome == Outcome::PENDING) {
        bool pop = (((int)(_mgTime * 12.0f)) & 1) == 0;
        gfx.drawTextOutlined(150, 14 + (pop ? -2 : 0), "MASH!", pop ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 2);
    }
}

// 7. MG_WISP
void RedWareGame::updateMgWisp(float dt, const InputState& in) {
    _m.ex[0] += _m.evx[0] * dt;
    if (_m.ex[0] < 14.0f) { _m.ex[0] = 14.0f; _m.evx[0] = fabsf(_m.evx[0]); }
    if (_m.ex[0] > 254.0f){ _m.ex[0] = 254.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
    _m.ey[0] = 46.0f + sinf(_mgTime * 6.5f) * 9.0f;
    if ((esp_random() % 3) == 0) spawnBurst(_m.ex[0], _m.ey[0], 1, C_CYAN, C_EMERALD, 6.0f, 22.0f, false, 1);

    if (_mgTime > 0.22f && in.justPressed) {
        _m.actionDone = true;
        float dx = _m.ex[0] - (float)CANVAS_CX, dy = _m.ey[0] - 46.0f;
        if (sqrtf(dx * dx + dy * dy) <= _m.valueA + 8.0f) {
            addHitstop(0.075f);
            spawnBurst(CANVAS_CX, 46.0f, 32, C_CYAN, C_GOLD, 50.0f, 155.0f, false, 2);
            resolveOutcome(true, "CAUGHT!");
        } else {
            resolveOutcome(false, "WHIFF!");
        }
        return;
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "ESCAPED!");
}

void RedWareGame::renderMgWisp(GfxCanvas& gfx) {
    drawNightForestBg(gfx, 10.0f, C_CYAN);
    float dx = _m.ex[0] - (float)CANVAS_CX, dy = _m.ey[0] - 46.0f;
    bool inZone = (dx * dx + dy * dy) <= (_m.valueA + 8.0f) * (_m.valueA + 8.0f);
    gfx.drawRingThick(CANVAS_CX, 46, (int)_m.valueA, 2, inZone ? C_EMERALD : C_GOLD);

    int jumpY = (_outcome == Outcome::WON) ? -14 : 0;
    AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.6f);
    gfx.fillEllipseShadow(CANVAS_CX, 100, 14, 4);
    gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, 100 + jumpY, 2, _m.evx[0] < 0);

    if (_outcome != Outcome::WON) {
        gfx.fillCircleBlend50((int)_m.ex[0], (int)_m.ey[0], 11, C_CYAN);
        uint8_t wFr = GfxCanvas::animFrame(SPR_WISP, ANIM_RUN, _mgTime * 1.8f);
        gfx.drawSprite(SPR_WISP, wFr, (int)_m.ex[0], (int)_m.ey[0], 1, _m.evx[0] < 0);
    }
}

// 8. MG_FLAPPY
void RedWareGame::updateMgFlappy(float dt, const InputState& in) {
    if (in.justPressed) {
        _m.pvy = -126.0f;
        spawnBurst(_m.px - 6.0f, _m.py + 4.0f, 5, C_CRIMSON, C_WHITE, 18.0f, 55.0f, false, 1);
    }
    _m.pvy += 335.0f * dt;
    if (_m.pvy > 145.0f) _m.pvy = 145.0f;
    _m.py += _m.pvy * dt;
    if (_m.py < 12.0f) { _m.py = 12.0f; _m.pvy = 15.0f; }
    if (_m.py > 96.0f) { resolveOutcome(false, "THORNS!"); return; }

    for (int i = 0; i < _m.count; ++i) {
        _m.ex[i] += _m.evx[i] * dt;
        float cy = _m.ey[i] + sinf(_mgTime * 5.0f + i * 1.7f) * 5.0f;
        if (fabsf(_m.ex[i] - _m.px) < 11.0f && fabsf(cy - _m.py) < 10.0f) {
            resolveOutcome(false, "PECKED!"); return;
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(true, "SOARED!");
}

void RedWareGame::renderMgFlappy(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 12, 12, 34, 34, 22, 56);
    int off = ((int)(_mgTime * 90.0f)) % 44;
    for (int x = -44; x < CANVAS_W + 44; x += 44) {
        gfx.fillTriangle(x - off, 96, x - off + 22, 62, x - off + 44, 96, rgb565BE(20, 16, 36));
    }
    gfx.fillRect(0, 98, CANVAS_W, 9, rgb565BE(24, 14, 28));
    for (int x = -8; x < CANVAS_W + 8; x += 8) {
        int sx = x - (((int)(_mgTime * 110.0f)) % 8);
        gfx.fillTriangle(sx, 98, sx + 4, 91, sx + 8, 98, rgb565BE(130, 38, 62));
    }
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.pvy < 0 ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
    gfx.drawSprite(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                   _outcome == Outcome::LOST ? TINT_CRIMSON : TINT_NONE);
    for (int i = 0; i < _m.count; ++i) {
        float cy = _m.ey[i] + sinf(_mgTime * 5.0f + i * 1.7f) * 5.0f;
        uint8_t cFr = GfxCanvas::animFrame(SPR_CROW, ANIM_RUN, _mgTime * 2.4f + i * 0.3f);
        gfx.drawSprite(SPR_CROW, cFr, (int)_m.ex[i], (int)cy, 1, true);
    }
}

// 9. MG_SPORES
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
            if (_m.eAlive[i] && fabsf(_m.valueA - _m.ex[i]) <= 22.0f) { hitIdx = i; break; }
        }
        if (hitIdx >= 0) {
            _m.eAlive[hitIdx] = false;
            _m.targetCount--;
            _m.px = _m.ex[hitIdx];
            _m.actionTimer = 0.22f;
            addShake(3.0f);
            spawnBurst(_m.ex[hitIdx], 72.0f, 18, C_VIOLET, C_EMERALD, 35.0f, 115.0f, true, 2);
            if (_m.targetCount <= 0) { addHitstop(0.06f); resolveOutcome(true, "POPPED!"); return; }
        } else {
            _m.cooldown = 0.18f;
            addShake(1.8f);
        }
    }
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_mgTime >= _mgDuration) resolveOutcome(false, "SPORED!");
}

void RedWareGame::renderMgSpores(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 86, 12, 10, 28, 22, 14, 42);
    gfx.fillRect(16, 84, 236, 18, rgb565BE(74, 46, 28));
    gfx.fillRect(16, 84, 236, 4,  rgb565BE(52, 128, 58));
    gfx.drawRect(16, 84, 236, 18, C_OUTLINE);

    for (int i = 0; i < _m.count; ++i) {
        if (!_m.eAlive[i]) continue;
        int hop = (int)(fabsf(sinf(_mgTime * 6.0f + i * 1.4f)) * 4.0f);
        uint8_t mFr = GfxCanvas::animFrame(SPR_MUSHROOM, ANIM_IDLE, _mgTime * 1.5f + i * 0.2f);
        gfx.drawSpriteFeet(SPR_MUSHROOM, mFr, (int)_m.ex[i], 85 - hop, 1, false);
    }
    if (_m.actionTimer > 0.0f) {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_ATTACK, _mgTime * 2.0f);
        gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 76, 1, false);
    }
    int rx = (int)_m.valueA, ry = 72;
    bool lockedOn = false;
    for (int i = 0; i < _m.count; ++i) {
        if (_m.eAlive[i] && fabsf(_m.valueA - _m.ex[i]) <= 22.0f) lockedOn = true;
    }
    uint16_t retCol = (_m.cooldown > 0.0f) ? C_CRIMSON : (lockedOn ? C_EMERALD : C_GOLD);
    gfx.drawRingThick(rx, ry, 14, 2, retCol);
    gfx.drawHLine(rx - 18, ry, 8, retCol); gfx.drawHLine(rx + 11, ry, 8, retCol);
    gfx.drawVLine(rx, ry - 18, 8, retCol); gfx.drawVLine(rx, ry + 11, 8, retCol);
}

// 10. MG_BEAR
void RedWareGame::updateMgBear(float dt, const InputState& in) {
    bool running = in.down;
    if (running) _m.px += (94.0f + _diffLevel * 6.0f) * _speedMult * dt;
    _m.timerA -= dt;
    if (_m.step == 0 && _m.timerA <= 0.0f) { _m.step = 1; _m.timerA = 0.48f / _speedMult; }
    else if (_m.step == 1 && _m.timerA <= 0.0f) { _m.step = 2; _m.timerA = 0.68f / _speedMult; _m.timerB = 0.0f; addShake(2.0f); }
    else if (_m.step == 2) {
        _m.timerB += dt;
        if (running && _m.timerB > 0.085f) { resolveOutcome(false, "ROAAAR!"); return; }
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = 0.85f / _speedMult; }
    }
    if (_m.px >= 224.0f) { resolveOutcome(true, "SNEAKY!"); return; }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
}

void RedWareGame::renderMgBear(GfxCanvas& gfx) {
    drawNightForestBg(gfx, 0.0f, C_AMBER);
    gfx.fillRect(234, 58, 3, 35, C_GOLD);
    gfx.fillTriangle(237, 58, 256, 65, 237, 72, C_EMERALD);

    AnimId bAnim = (_m.step == 2) ? ANIM_ATTACK : (_m.step == 1 ? ANIM_SPECIAL : ANIM_IDLE);
    uint8_t bFr = GfxCanvas::animFrame(SPR_BEAR, bAnim, _mgTime * (_m.step == 2 ? 1.8f : 0.7f));
    gfx.fillEllipseShadow(152, 88, 26, 5);
    gfx.drawSpriteFeet(SPR_BEAR, bFr, 152, 88, 2, true, (_m.step == 2) ? TINT_CRIMSON : TINT_NONE);

    if (_m.step == 0) gfx.drawTextOutlined(168, 26 - ((int)(_mgTime * 14.0f) % 10), "ZZZ", C_CYAN, C_OUTLINE, 1);
    else if (_m.step == 1) gfx.drawTextOutlined(148, 16, "?!", C_GOLD, C_OUTLINE, 2);
    else gfx.drawTextOutlinedCentered(152, 14, "STOP!!", C_RED_BRIGHT, C_OUTLINE, 2);

    AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_btnDownVisual ? ANIM_RUN : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 9, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false);
}
