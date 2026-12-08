#include "game.h"
#include "game_colors.h"
#include <Arduino.h>
#include <math.h>

bool RedWareGame::initBosses() {
    switch (_curMg) {
        case MG_BOSS_WOLF: {
            _cmdText    = "BOSS: PARRY!";
            _hintText   = "TAP WHEN WOLF LUNGES";
            _mgDuration = 11.5f;
            _m.count    = 3;
            _m.px       = 42.0f;
            _m.ex[0]    = 206.0f;
            _m.step     = 0;
            _m.timerA   = 0.95f;
            _m.cooldown = 0.0f;
            return true;
        }
        case MG_BOSS_WIDOW: {
            _cmdText    = "BOSS: REFLECT!";
            _hintText   = "BAT ORBS BACK!";
            _mgDuration = 12.0f;
            _m.count    = 3;
            _m.px       = 42.0f;
            _m.ex[0]    = 208.0f;
            _m.step     = 0;
            _m.timerA   = 0.85f;
            _m.cooldown = 0.0f;
            return true;
        }
        case MG_BOSS_TOLLKEEPER: {
            _cmdText    = "BOSS: TOLLKEEPER!";
            _hintText   = "JUMP WAVES -> SMASH!";
            _mgDuration = 14.0f;
            _m.count    = 3; // 3 golden lantern seals
            _m.px       = 48.0f;
            _m.py       = 92.0f;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.ex[0]    = 206.0f; // Tollkeeper X
            _m.step     = 0;      // 0=slam telegraph, 1=waves rolling, 2=seal exposed!, 3=hit recoil
            _m.timerA   = 0.85f;
            _m.eAlive[1]= false;  // wave 1
            _m.eAlive[2]= false;  // wave 2
            return true;
        }
        case MG_BOSS_HART: {
            _cmdText    = "BOSS: BRIAR HART!";
            _hintText   = "JUMP -> MASH CLASH!";
            _mgDuration = 15.0f;
            _m.count    = 3; // 3 emerald antler gems
            _m.px       = 48.0f;
            _m.py       = 94.0f;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.ex[0]    = 194.0f; // 96x96 Briar Hart X
            _m.step     = 0;      // 0=telegraph, 1=briar waves, 2=antler clash MASH!, 3=recoil
            _m.timerA   = 0.85f;
            _m.targetCount = 0;   // mash progress during clash (need 5!)
            _m.eAlive[1]= false;
            return true;
        }
        default: return false;
    }
}

// =========================================================================
//               BOSS 1: BIG BAD WOLF BOSS (3-HIT PARRY!)
// =========================================================================

void RedWareGame::updateMgBossWolf(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.evx[0] = -(225.0f + (3 - _m.count) * 32.0f) * (0.9f + 0.1f * _speedMult);
            addShake(2.2f);
        }
    } else if (_m.step == 1) {
        _m.ex[0] += _m.evx[0] * dt;
        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.22f;
            if (_m.ex[0] >= 52.0f && _m.ex[0] <= 126.0f) {
                _m.count--;
                addHitstop(0.09f);
                addFlash(C_WHITE, 0.08f);
                addShake(5.5f);
                spawnBurst(_m.ex[0] - 10.0f, 66.0f, 30, C_GOLD, C_RED_BRIGHT, 60.0f, 165.0f, true, 2);
                if (_m.count <= 0) { resolveOutcome(true, "WOLF KO!!"); return; }
                _m.step = 2; _m.timerA = 0.55f;
                return;
            } else {
                _m.cooldown = 0.24f;
            }
        }
        if (_m.ex[0] < 52.0f) { resolveOutcome(false, "MAULED!"); return; }
    } else if (_m.step == 2) {
        _m.ex[0] += (206.0f - _m.ex[0]) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.ex[0] = 206.0f; _m.step = 0; _m.timerA = randf(0.55f, 0.90f); }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossWolf(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 30, 4, 24, 58, 10, 26);
    gfx.fillCircleBlend50(CANVAS_CX, 44, 38, rgb565BE(130, 14, 30));
    gfx.fillCircle(CANVAS_CX, 44, 30, rgb565BE(152, 18, 34));
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(34, 18, 28));
    gfx.drawHLine(0, 94, CANVAS_W, C_CRIMSON);

    gfx.drawTextOutlined(168, 4, "WOLF", C_RED_BRIGHT, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_RED_BRIGHT : rgb565BE(46, 32, 48));
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    bool wolfInZone = (_m.step == 1 && _m.ex[0] >= 52.0f && _m.ex[0] <= 126.0f);
    uint16_t zCol = wolfInZone ? C_EMERALD : C_GOLD;
    gfx.fillRectBlend50(58, 89, 54, 6, zCol);
    gfx.drawRect(58, 89, 54, 6, wolfInZone ? C_WHITE : zCol);
    if (wolfInZone) gfx.drawTextOutlined(66, 22, "NOW!!", C_EMERALD, C_OUTLINE, 2);

    AnimId rAnim = (_m.actionTimer > 0.0f) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 10, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false, (_m.cooldown > 0.0f) ? TINT_SILHOUETTE : TINT_NONE);
    if (_m.actionTimer > 0.08f) gfx.drawRingThick((int)_m.px + 18, 76, 16, 2, C_GOLD);

    AnimId bAnim = ANIM_IDLE;
    if (_outcome == Outcome::WON) bAnim = ANIM_DEATH;
    else if (_m.step == 2)        bAnim = ANIM_HIT;
    else if (_m.step == 1)        bAnim = ANIM_ATTACK;
    else if (_m.timerA < 0.35f)   bAnim = ANIM_SPECIAL;
    uint8_t bFr = GfxCanvas::animFrame(SPR_WOLF_BOSS, bAnim, _mgTime * 1.6f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow((int)_m.ex[0], 96, 28, 6);
    gfx.drawSpriteFeet(SPR_WOLF_BOSS, bFr, (int)_m.ex[0], 96, 2, true,
                       (_m.step == 2 && _m.timerA > 0.42f) ? TINT_WHITE : TINT_NONE);
    if (_m.step == 0 && _m.timerA < 0.36f) gfx.drawTextOutlined((int)_m.ex[0] - 8, 16, "!", C_GOLD, C_OUTLINE, 2);
}

// =========================================================================
//               BOSS 2: BELL WIDOW (3-HIT ORB REFLECT!)
// =========================================================================

void RedWareGame::updateMgBossWidow(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.ex[1] = 176.0f; _m.ey[1] = 72.0f;
            _m.evx[1] = -(172.0f + (3 - _m.count) * 26.0f) * (0.9f + 0.1f * _speedMult);
            addShake(1.8f);
        }
    } else if (_m.step == 1) {
        _m.ex[1] += _m.evx[1] * dt;
        if (_m.count <= 2) _m.ey[1] = 72.0f + sinf(_mgTime * 9.0f) * 8.0f;
        if ((esp_random() % 2) == 0) spawnBurst(_m.ex[1], _m.ey[1], 1, C_VIOLET, C_GOLD, 8.0f, 26.0f, false, 1);

        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.22f;
            if (_m.ex[1] >= 44.0f && _m.ex[1] <= 108.0f) {
                _m.step = 2; _m.evx[1] = 350.0f;
                addHitstop(0.08f); addFlash(C_WHITE, 0.07f); addShake(4.0f);
                spawnBurst(_m.ex[1], _m.ey[1], 22, C_GOLD, C_CYAN, 50.0f, 145.0f, false, 2);
                return;
            } else {
                _m.cooldown = 0.24f;
            }
        }
        if (_m.ex[1] < 38.0f) { resolveOutcome(false, "CURSED!"); return; }
    } else if (_m.step == 2) {
        _m.ex[1] += _m.evx[1] * dt;
        _m.ey[1] += (64.0f - _m.ey[1]) * clampf(dt * 10.0f, 0.0f, 1.0f);
        if (_m.ex[1] >= 184.0f) {
            _m.count--;
            addHitstop(0.08f); addShake(5.5f);
            spawnBurst(198.0f, 64.0f, 32, C_GOLD, C_VIOLET, 60.0f, 165.0f, true, 2);
            if (_m.count <= 0) { resolveOutcome(true, "SHATTERED!"); return; }
            _m.step = 3; _m.timerA = 0.55f;
        }
    } else if (_m.step == 3) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = randf(0.50f, 0.80f); }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossWidow(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 18, 6, 36, 38, 12, 62);
    for (int x = 24; x < CANVAS_W; x += 64) {
        gfx.drawCircle(x, 42, 22, rgb565BE(60, 26, 86));
        gfx.drawVLine(x - 22, 42, 54, rgb565BE(60, 26, 86));
        gfx.drawVLine(x + 22, 42, 54, rgb565BE(60, 26, 86));
    }
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(26, 16, 40));
    gfx.drawHLine(0, 94, CANVAS_W, C_VIOLET);

    gfx.drawTextOutlined(162, 4, "WIDOW", C_VIOLET, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_VIOLET : rgb565BE(40, 30, 52));
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    bool orbInZone = (_m.step == 1 && _m.ex[1] >= 44.0f && _m.ex[1] <= 108.0f);
    gfx.drawRingThick(72, 74, 18, 2, orbInZone ? C_EMERALD : C_CYAN);
    if (orbInZone) gfx.drawTextOutlined(56, 22, "HIT!!", C_GOLD, C_OUTLINE, 2);

    AnimId rAnim = (_m.actionTimer > 0.0f) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 10, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false, (_m.cooldown > 0.0f) ? TINT_SILHOUETTE : TINT_NONE);

    AnimId bAnim = ANIM_IDLE;
    if (_outcome == Outcome::WON) bAnim = ANIM_DEATH;
    else if (_m.step == 3)        bAnim = ANIM_HIT;
    else if (_m.step == 0 && _m.timerA < 0.32f) bAnim = ANIM_ATTACK;
    uint8_t bFr = GfxCanvas::animFrame(SPR_BELL_WIDOW, bAnim, _mgTime * 1.5f, _outcome != Outcome::WON);
    int hoverY = 96 - (int)(sinf(_mgTime * 3.5f) * 4.0f);
    gfx.drawSpriteFeet(SPR_BELL_WIDOW, bFr, (int)_m.ex[0], hoverY, 2, true,
                       (_m.step == 3 && _m.timerA > 0.40f) ? TINT_WHITE : TINT_NONE);

    if (_m.step == 1 || _m.step == 2) {
        int ox = (int)_m.ex[1], oy = (int)_m.ey[1];
        gfx.fillCircleBlend50(ox, oy, 13, (_m.step == 2) ? C_GOLD : C_VIOLET);
        gfx.fillCircle(ox, oy, 8, (_m.step == 2) ? C_GOLD : C_VIOLET);
        gfx.fillCircle(ox, oy, 5, (_m.step == 2) ? C_RED_BRIGHT : C_PINK);
        gfx.fillCircle(ox, oy, 2, C_WHITE);
    }
}

// =========================================================================
//         BOSS 3: THE TOLLKEEPER (JUMP SHOCKWAVES -> SMASH SEAL!)
// =========================================================================

void RedWareGame::updateMgBossTollkeeper(float dt, const InputState& in) {
    const float groundY = 92.0f;
    // Jump physics (active in wave-dodge phases!)
    if ((_m.step == 0 || _m.step == 1) && in.justPressed && _m.onGround) {
        _m.pvy = -220.0f;
        _m.onGround = false;
        spawnBurst(_m.px, groundY, 6, C_GOLD, C_CREAM, 18.0f, 55.0f, true, 1);
    }
    if (!_m.onGround) {
        _m.pvy += 640.0f * dt;
        _m.py  += _m.pvy * dt;
        if (_m.py >= groundY) { _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true; }
    }

    if (_m.step == 0) {
        // Staff slam telegraph
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            float spd = (148.0f + (3 - _m.count) * 20.0f) * (0.92f + 0.08f * _speedMult);
            _m.ex[1] = 176.0f; _m.evx[1] = -spd; _m.eAlive[1] = true;
            _m.ex[2] = 274.0f; _m.evx[2] = -spd; _m.eAlive[2] = (_m.count <= 2); // 1 wave round 1, 2 waves rounds 2-3!
            addShake(3.8f);
            addFlash(C_GOLD, 0.05f);
        }
    } else if (_m.step == 1) {
        // Dodge incoming ground shockwaves!
        bool anyWave = false;
        for (int i = 1; i <= 2; ++i) {
            if (!_m.eAlive[i]) continue;
            _m.ex[i] += _m.evx[i] * dt;
            if (_m.ex[i] > -12.0f) anyWave = true;
            else _m.eAlive[i] = false;

            if (fabsf(_m.ex[i] - _m.px) < 10.0f && _m.py > groundY - 13.0f) {
                resolveOutcome(false, "SHOCKED!");
                return;
            }
        }
        if (!anyWave) {
            // Tollkeeper lowers glowing Golden Soul Seal — SMASH IT!!
            _m.step   = 2;
            _m.timerA = 1.55f;
        }
    } else if (_m.step == 2) {
        // Soul Seal vulnerable — TAP TO DASH-SMASH!!
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.count--;
            _m.px = 148.0f;
            addHitstop(0.09f);
            addFlash(C_WHITE, 0.08f);
            addShake(5.5f);
            spawnBurst(182.0f, 68.0f, 34, C_GOLD, C_CYAN, 55.0f, 165.0f, true, 2);
            if (_m.count <= 0) { resolveOutcome(true, "TOLL PAID!!"); return; }
            _m.step   = 3;
            _m.timerA = 0.62f;
            return;
        }
        if (_m.timerA <= 0.0f) {
            // Missed window, go back to next slam
            _m.step = 0; _m.timerA = 0.65f;
        }
    } else if (_m.step == 3) {
        _m.px += (48.0f - _m.px) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.px = 48.0f; _m.step = 0; _m.timerA = 0.68f; }
    }

    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossTollkeeper(GfxCanvas& gfx) {
    // Stormy lightning-lit medieval stone toll bridge!
    bool bolt = (((int)(_mgTime * 3.0f)) % 7) == 0 && (fmodf(_mgTime * 3.0f, 1.0f) < 0.14f);
    gfx.fillGradientV(0, 92, bolt ? 46 : 12, bolt ? 52 : 16, bolt ? 82 : 34, 24, 28, 48);
    if (bolt) gfx.drawLine(98, 0, 114, 48, C_CYAN, 2);

    // Arched stone bridge floor
    gfx.fillRect(0, 92, CANVAS_W, 16, C_STONE_DK);
    gfx.drawHLine(0, 92, CANVAS_W, C_STONE);
    for (int x = 10; x < CANVAS_W; x += 26) gfx.drawVLine(x, 92, 16, C_NIGHT);

    // Boss HP Seals top-right
    gfx.drawTextOutlined(146, 4, "KEEPER", C_GOLD, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_GOLD : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    // Rolling golden ground shockwaves!
    for (int i = 1; i <= 2; ++i) {
        if (!_m.eAlive[i]) continue;
        int wx = (int)_m.ex[i];
        gfx.fillCircleBlend50(wx, 86, 12, C_GOLD);
        gfx.fillTriangle(wx - 8, 92, wx, 74, wx + 8, 92, C_GOLD);
        gfx.fillTriangle(wx - 4, 92, wx, 78, wx + 4, 92, C_WHITE);
    }

    // Exposed Golden Soul Seal in step 2!
    if (_m.step == 2 && _outcome == Outcome::PENDING) {
        int pulse = ((int)(_mgTime * 14.0f) & 1) ? 14 : 11;
        gfx.fillCircleBlend50(146, 74, pulse + 5, C_GOLD);
        gfx.fillCircle(146, 74, pulse, C_GOLD);
        gfx.drawRingThick(146, 74, pulse + 2, 2, C_WHITE);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "SMASH!! TAP!", C_EMERALD, C_OUTLINE, 2);
    }

    // Red Riding Hood!
    AnimId rAnim = (_m.step == 3) ? ANIM_ATTACK : (_m.onGround ? ANIM_IDLE : ANIM_SPECIAL);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 94, _m.onGround ? 10 : 6, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false);

    // GIANT 48x48 TOLLKEEPER AT 2x SCALE!
    AnimId bAnim = ANIM_IDLE;
    if (_outcome == Outcome::WON) bAnim = ANIM_DEATH;
    else if (_m.step == 3)        bAnim = ANIM_HIT;
    else if (_m.step == 2)        bAnim = ANIM_SPECIAL;
    else if (_m.step == 0 && _m.timerA < 0.35f) bAnim = ANIM_ATTACK;
    uint8_t bFr = GfxCanvas::animFrame(SPR_TOLLKEEPER, bAnim, _mgTime * 1.5f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow((int)_m.ex[0], 94, 24, 5);
    gfx.drawSpriteFeet(SPR_TOLLKEEPER, bFr, (int)_m.ex[0], 94, 2, true,
                       (_m.step == 3 && _m.timerA > 0.45f) ? TINT_WHITE : TINT_NONE);
}

// =========================================================================
//         BOSS 4: 96x96 BRIAR HART (JUMP WAVE -> MASH ANTLER CLASH!)
// =========================================================================

void RedWareGame::updateMgBossHart(float dt, const InputState& in) {
    const float groundY = 94.0f;

    if ((_m.step == 0 || _m.step == 1) && in.justPressed && _m.onGround) {
        _m.pvy = -222.0f;
        _m.onGround = false;
        spawnBurst(_m.px, groundY, 6, C_EMERALD, C_GOLD, 18.0f, 55.0f, true, 1);
    }
    if (!_m.onGround) {
        _m.pvy += 640.0f * dt;
        _m.py  += _m.pvy * dt;
        if (_m.py >= groundY) { _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true; }
    }

    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.ex[1] = 166.0f;
            _m.evx[1] = -(152.0f + (3 - _m.count) * 22.0f);
            _m.eAlive[1] = true;
            addShake(3.2f);
        }
    } else if (_m.step == 1) {
        if (_m.eAlive[1]) {
            _m.ex[1] += _m.evx[1] * dt;
            if (fabsf(_m.ex[1] - _m.px) < 11.0f && _m.py > groundY - 14.0f) {
                resolveOutcome(false, "THORNED!");
                return;
            }
            if (_m.ex[1] < -14.0f) _m.eAlive[1] = false;
        }
        if (!_m.eAlive[1]) {
            // ANTLER CLASH MASH DUEL!!
            _m.step = 2;
            _m.py   = groundY; _m.pvy = 0.0f; _m.onGround = true;
            _m.targetCount = 0; // need 5 rapid mashes!
            _m.timerA = 1.65f;
            _m.ex[0]  = 140.0f; // Hart lunges right into clash!
            addShake(4.2f);
            addFlash(C_EMERALD, 0.07f);
        }
    } else if (_m.step == 2) {
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.targetCount++;
            addShake(3.0f);
            spawnBurst(96.0f, 68.0f, 10, C_GOLD, C_EMERALD, 40.0f, 120.0f, false, 2);
            if (_m.targetCount >= 5) {
                _m.count--;
                addHitstop(0.10f);
                addFlash(C_WHITE, 0.10f);
                addShake(6.5f);
                spawnBurst(154.0f, 56.0f, 42, C_EMERALD, C_GOLD, 65.0f, 175.0f, true, 2);
                if (_m.count <= 0) { resolveOutcome(true, "HART FREED!!"); return; }
                _m.step = 3; _m.timerA = 0.65f;
                return;
            }
        }
        if (_m.timerA <= 0.0f) {
            resolveOutcome(false, "OVERPOWERED!");
            return;
        }
    } else if (_m.step == 3) {
        _m.ex[0] += (194.0f - _m.ex[0]) * clampf(dt * 7.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.ex[0] = 194.0f; _m.step = 0; _m.timerA = 0.72f; }
    }

    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossHart(GfxCanvas& gfx) {
    // Sacred Blood-and-Emerald Briar Sanctuary under an eclipsed moon!
    gfx.fillGradientV(0, 96, 10, 22, 18, 28, 12, 34);
    // Eclipsed moon halo
    gfx.fillCircleBlend50(118, 36, 32, C_EMERALD);
    gfx.fillCircle(118, 36, 22, C_EMERALD);
    gfx.fillCircle(118, 36, 18, C_NIGHT);
    // Sanctuary mossy stone floor
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(22, 36, 26));
    gfx.drawHLine(0, 94, CANVAS_W, C_EMERALD);

    // Boss HP Antler Gems top-right
    gfx.drawTextOutlined(162, 4, "HART", C_EMERALD, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_EMERALD : rgb565BE(26, 42, 34));
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    // Sweeping Emerald Bramble Wave in step 1!
    if (_m.step == 1 && _m.eAlive[1]) {
        int bx = (int)_m.ex[1];
        gfx.fillCircleBlend50(bx, 86, 12, C_EMERALD);
        uint8_t brFr = GfxCanvas::animFrame(SPR_BRAMBLE, ANIM_ATTACK, _mgTime * 2.2f);
        gfx.drawSpriteFeet(SPR_BRAMBLE, brFr, bx, 94, 1, true, TINT_GREEN);
    }

    // COLOSSAL 96x96 NATIVE BRIAR HART BOSS!! (192x192 physical pixels!)
    AnimId hAnim = ANIM_IDLE;
    if (_outcome == Outcome::WON) hAnim = ANIM_DEATH;
    else if (_m.step == 3)        hAnim = ANIM_HIT;
    else if (_m.step == 2)        hAnim = ANIM_SPECIAL;
    else if (_m.step == 0 && _m.timerA < 0.35f) hAnim = ANIM_ATTACK;

    int clashJit = (_m.step == 2) ? (((int)(_mgTime * 48.0f) & 1) ? 2 : -2) : 0;
    uint8_t hFr = GfxCanvas::animFrame(SPR_BRIAR_HART, hAnim, _mgTime * 1.4f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow((int)_m.ex[0], 96, 36, 6);
    gfx.drawSpriteFeet(SPR_BRIAR_HART, hFr, (int)_m.ex[0] + clashJit, 98, 1, true,
                       (_m.step == 3 && _m.timerA > 0.48f) ? TINT_WHITE : TINT_NONE);

    // Red Riding Hood!
    AnimId rAnim = (_m.step == 2) ? ANIM_ATTACK : (_m.onGround ? ANIM_IDLE : ANIM_SPECIAL);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
    int rx = (_m.step == 2) ? (76 - clashJit) : (int)_m.px;
    gfx.fillEllipseShadow(rx, 96, _m.onGround ? 10 : 6, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, rx, (int)_m.py, 1, false);

    // CLASH MASH METER & SPARKS in step 2!
    if (_m.step == 2 && _outcome == Outcome::PENDING) {
        gfx.fillCircleBlend50(96, 72, 16, C_GOLD);
        gfx.fillCircle(96, 72, 6, C_WHITE);
        gfx.fillRect(42, 18, 108, 12, C_OUTLINE);
        gfx.drawRect(42, 18, 108, 12, C_WHITE);
        gfx.fillRect(44, 20, (104 * _m.targetCount) / 5, 8, C_EMERALD);
        bool blink = (((int)(_mgTime * 14.0f)) & 1) == 0;
        gfx.drawTextOutlined(48, 34, "CLASH! MASH!!", blink ? C_GOLD : C_WHITE, C_OUTLINE, 2);
    }
}
