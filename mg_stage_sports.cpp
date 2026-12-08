#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//   PACK 13: FAIRYTALE OLYMPICS (IDs 116..127 -> 12 Microgames)
// =========================================================================

namespace {
static constexpr float PI_F     = 3.14159265f;
static constexpr float TWO_PI_F = 6.28318530f;

static float wrapAngleRad(float a) {
    float r = fmodf(a + PI_F, TWO_PI_F);
    if (r < 0.0f) r += TWO_PI_F;
    return r - PI_F;
}

static void drawPumpkinBall(GfxCanvas& gfx, int cx, int cy, int r) {
    gfx.fillCircle(cx, cy, r, C_ORANGE);
    gfx.drawCircle(cx, cy, r, C_OUTLINE);
    gfx.drawVLine(cx, cy - r + 1, r * 2 - 2, C_AMBER);
    if (r >= 5) {
        gfx.drawVLine(cx - r / 2, cy - r + 2, r * 2 - 4, C_WOOD);
        gfx.drawVLine(cx + r / 2, cy - r + 2, r * 2 - 4, C_WOOD);
    }
    gfx.fillRect(cx - 1, cy - r - 3, 3, 3, C_GRASS_HI);
}

static void drawSoccerBall(GfxCanvas& gfx, int cx, int cy, int r) {
    gfx.fillCircle(cx, cy, r, C_WHITE);
    gfx.drawCircle(cx, cy, r, C_OUTLINE);
    gfx.fillCircle(cx, cy, (r > 4) ? 2 : 1, C_OUTLINE);
    gfx.putPixel(cx - r + 2, cy - 1, C_OUTLINE);
    gfx.putPixel(cx + r - 2, cy - 1, C_OUTLINE);
    gfx.putPixel(cx, cy + r - 2, C_OUTLINE);
}

static void drawBoxingGlove(GfxCanvas& gfx, int cx, int cy, int r, uint16_t col, bool facingLeft) {
    int dir = facingLeft ? -1 : 1;
    gfx.fillCircle(cx, cy, r, col);
    gfx.drawCircle(cx, cy, r, C_OUTLINE);
    // Thumb bulge
    gfx.fillCircle(cx + dir * (r / 2), cy - r + 2, r / 2, col);
    gfx.drawCircle(cx + dir * (r / 2), cy - r + 2, r / 2, C_OUTLINE);
    // Shiny highlight & wrist cuff
    gfx.fillCircle(cx - dir * 2, cy - 2, (r >= 8) ? 3 : 2, C_PINK);
    int cuffX = facingLeft ? (cx + r - 2) : (cx - r - 4);
    gfx.fillRect(cuffX, cy - r / 2, 6, r, C_WHITE);
    gfx.drawRect(cuffX, cy - r / 2, 6, r, C_OUTLINE);
}
} // namespace

bool RedWareGame::initStageSports() {
    switch (_curMg) {
        // ---- 116. MG_O_HURDLE_DASH ----
        case MG_O_HURDLE_DASH: {
            _cmdText       = "HURDLE!";
            _hintText      = "TAP TO LEAP 2!";
            _mgDuration    = 3.9f / _speedMult;
            _m.targetCount = 2;
            _m.count       = 0;
            _m.px          = 54.0f;
            _m.py          = 92.0f; // Red feet Y
            _m.pvy         = 0.0f;
            _m.onGround    = true;
            _m.pvx         = (118.0f + (float)(_diffLevel - 1) * 14.0f) * _speedMult;
            float gap      = 138.0f - (float)(_diffLevel - 1) * 10.0f;
            _m.ex[0]       = 186.0f;
            _m.ex[1]       = 186.0f + gap;
            _m.eType[0]    = 0; // 0=upcoming, 1=cleared, 2=knocked
            _m.eType[1]    = 0;
            _m.valueA      = 0.0f; // track scroll
            _m.cooldown    = 0.0f; // jump buffer
            return true;
        }

        // ---- 117. MG_O_WEIGHT_LIFT ----
        case MG_O_WEIGHT_LIFT: {
            _cmdText       = "LIFT IT!";
            _hintText      = "MASH RAPIDLY!";
            _mgDuration    = 4.1f / (0.75f + 0.25f * _speedMult);
            _m.targetCount = (_diffLevel == 1) ? 8 : ((_diffLevel == 2) ? 10 : 12);
            _m.count       = 0;
            _m.valueA      = 0.0f; // smooth lift progress 0..1
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 118. MG_O_DART_BULL ----
        case MG_O_DART_BULL: {
            _cmdText       = "BULLSEYE!";
            _hintText      = "TAP ON CENTER!";
            float effSpd   = 0.78f + 0.22f * _speedMult;
            _mgDuration    = 4.3f / effSpd;
            _m.step        = 0; // 0=aiming, 1=dart flying, 2=stuck
            _m.valueA      = randf(0.65f, 1.85f); // Lissajous phase
            _m.valueB      = (1.85f + (float)(_diffLevel - 1) * 0.30f) * effSpd;
            _m.valueC      = 14.5f - (float)(_diffLevel - 1) * 1.5f; // bullseye tolerance px
            _m.ex[0]       = (float)CANVAS_CX;
            _m.ey[0]       = 56.0f;
            _m.px          = (float)CANVAS_CX;
            _m.py          = 86.0f;
            _m.timerA      = 0.0f;
            return true;
        }

        // ---- 119. MG_O_BASKET_DUNK ----
        case MG_O_BASKET_DUNK: {
            _cmdText       = "SLAM DUNK!";
            _hintText      = "HOLD -> RELEASE GOLD!";
            _mgDuration    = 4.5f / _speedMult;
            _m.step        = 0; // 0=charging, 1=soaring dunk, 2=done
            _m.px          = 48.0f;
            _m.py          = 92.0f;
            _m.valueA      = 0.06f; // charge 0.05..1.0
            _m.valueB      = 1.0f;  // direction
            _m.valueC      = randf(0.56f, 0.78f); // gold center
            _m.valueD      = 0.125f - (float)(_diffLevel - 1) * 0.018f; // sweet half-width
            _m.flagA       = false; // started charging -> will dunk
            _m.flagB       = false; // safe input gate
            _m.timerA      = 0.0f;  // flight 0..1
            _m.ex[0]       = 54.0f; // pumpkin X
            _m.ey[0]       = 68.0f; // pumpkin Y
            return true;
        }

        // ---- 120. MG_O_SOCCER_KICK ----
        case MG_O_SOCCER_KICK: {
            _cmdText       = "SCORE GOAL!";
            _hintText      = "TAP WHEN OPEN!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.1f / effSpd;
            _m.step        = 0; // 0=aiming, 1=kicked, 2=resolved
            _m.flagB       = ((esp_random() & 1) != 0); // true=top corner, false=bottom corner
            _m.valueA      = randf(0.0f, TWO_PI_F); // wolf dive phase
            _m.valueB      = (2.45f + (float)(_diffLevel - 1) * 0.45f) * effSpd;
            _m.valueC      = 21.0f + (float)(_diffLevel - 1) * 2.2f; // required open clearance px
            _m.ey[0]       = 63.0f + sinf(_m.valueA) * 26.0f; // wolf center Y
            _m.ey[1]       = _m.flagB ? 42.0f : 84.0f;        // target corner Y
            _m.px          = 72.0f; // ball X
            _m.py          = 84.0f; // ball Y
            _m.timerA      = 0.0f;
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 121. MG_O_BASEBALL_HIT ----
        case MG_O_BASEBALL_HIT: {
            _cmdText       = "HOME RUN!";
            _hintText      = "TAP IN STRIKE ZONE!";
            float effSpd   = 0.78f + 0.22f * _speedMult;
            _mgDuration    = 3.9f / effSpd;
            _m.step        = 0; // 0=windup, 1=pitched, 2=crushed, 3=missed
            _m.timerA      = randf(0.45f, 0.82f) / effSpd; // windup delay
            _m.ex[0]       = 208.0f; // ball X
            _m.ey[0]       = 66.0f;  // ball Y
            _m.pvx         = (152.0f + (float)(_diffLevel - 1) * 16.0f) * effSpd;
            _m.valueC      = 24.0f - (float)(_diffLevel - 1) * 2.5f; // strike zone half-width
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 122. MG_O_HIGH_JUMP ----
        case MG_O_HIGH_JUMP: {
            _cmdText       = "HIGH JUMP!";
            _hintText      = "TAP ON TAKEOFF!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.0f / effSpd;
            _m.step        = 0; // 0=sprinting, 1=leaping, 2=done
            _m.px          = 24.0f;
            _m.py          = 92.0f;
            _m.pvx         = (86.0f + (float)(_diffLevel - 1) * 14.0f) * effSpd;
            _m.valueA      = 144.0f; // takeoff board center X
            _m.valueB      = 23.0f - (float)(_diffLevel - 1) * 2.5f; // takeoff half-width
            _m.timerA      = 0.0f;   // leap progress 0..1
            _m.valueC      = 24.0f;  // leap start X
            _m.flagA       = false;  // cleared?
            _m.flagB       = false;  // bar knocked?
            return true;
        }

        // ---- 123. MG_O_BOXING_DODGE ----
        case MG_O_BOXING_DODGE: {
            _cmdText       = "DODGE & JAB!";
            _hintText      = "TAP ON [!]!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 3.8f / effSpd;
            _m.step        = 0; // 0=bobbing, 1=telegraph !, 2=counter KO, 3=hit
            _m.timerA      = randf(0.65f, 1.45f) / effSpd; // suspense wait
            _m.valueB      = (0.58f - (float)(_diffLevel - 1) * 0.08f) / effSpd; // reaction window
            _m.timerB      = 0.0f;
            _m.px          = 76.0f;
            _m.ex[0]       = 190.0f;
            return true;
        }

        // ---- 124. MG_O_CURLING_ICE ----
        case MG_O_CURLING_ICE: {
            _cmdText       = "CURL STONE!";
            _hintText      = "HOLD -> RELEASE GOLD!";
            _mgDuration    = 4.6f / _speedMult;
            _m.step        = 0; // 0=charging, 1=gliding
            _m.px          = 50.0f;
            _m.py          = 86.0f;
            _m.pvx         = 0.0f;
            _m.ex[0]       = randf(162.0f, 224.0f); // house center X
            _m.valueA      = 0.06f; // strength 0.05..1.0
            _m.valueB      = 1.0f;  // charge dir
            _m.valueC      = (_m.ex[0] - 50.0f) / 210.0f; // ideal strength
            _m.valueD      = 0.105f - (float)(_diffLevel - 1) * 0.015f; // sweet half-width
            _m.flagA       = false; // started charging -> will score
            _m.flagB       = false; // safe input gate
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 125. MG_O_HAMMER_SPIN ----
        case MG_O_HAMMER_SPIN: {
            _cmdText       = "THROW FAR!";
            _hintText      = "TAP IN GREEN ARC!";
            float effSpd   = 0.82f + 0.18f * _speedMult;
            _mgDuration    = 4.3f / effSpd;
            _m.step        = 0; // 0=spinning, 1=flying
            _m.valueA      = randf(1.8f, 4.4f); // start on left side
            _m.valueB      = (2.85f + (float)(_diffLevel - 1) * 0.42f) * effSpd;
            _m.valueC      = 0.54f - (float)(_diffLevel - 1) * 0.065f; // green sector half-angle rad
            _m.ex[0]       = 84.0f + cosf(_m.valueA) * 28.0f;
            _m.ey[0]       = 60.0f + sinf(_m.valueA) * 28.0f;
            _m.evx[0]      = 0.0f;
            _m.evy[0]      = 0.0f;
            _m.timerA      = 0.0f;
            _m.flagA       = false;
            return true;
        }

        // ---- 126. MG_O_ARCHERY_WIND ----
        case MG_O_ARCHERY_WIND: {
            _cmdText       = "BULLSEYE!";
            _hintText      = "AIM WIND SIGHT!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.3f / effSpd;
            _m.step        = 0; // 0=aiming, 1=arrow flying, 2=stuck
            _m.valueA      = randf(0.7f, 2.0f);
            _m.valueB      = (1.92f + (float)(_diffLevel - 1) * 0.32f) * effSpd;
            float wDir     = ((esp_random() & 1) != 0) ? 1.0f : -1.0f;
            _m.valueC      = wDir * (16.0f + (float)(_diffLevel - 1) * 6.0f); // wind shift px
            _m.valueD      = 14.5f - (float)(_diffLevel - 1) * 1.5f; // gold hit tolerance px
            _m.ex[0]       = (float)CANVAS_CX; // target sight X locked on shot
            _m.ey[0]       = 54.0f;
            _m.ex[1]       = (float)CANVAS_CX; // bow start X locked on shot
            _m.timerA      = 0.0f;
            return true;
        }

        // ---- 127. MG_O_PHOTO_FINISH ----
        case MG_O_PHOTO_FINISH: {
            _cmdText       = "LUNGE WIN!";
            _hintText      = "TAP AT FINISH TAPE!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.2f / effSpd;
            _m.step        = 0; // 0=sprinting, 1=won lunge, 2=early stumble, 3=wolf edged out
            _m.px          = 26.0f; // Red X
            _m.ex[0]       = 29.0f; // Wolf X (slightly ahead!)
            _m.pvx         = (82.0f + (float)(_diffLevel - 1) * 13.0f) * effSpd;
            _m.valueA      = 214.0f; // finish tape X
            _m.valueB      = 42.0f - (float)(_diffLevel - 1) * 5.0f; // final-yard lunge width
            return true;
        }

        default: return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCH
// =========================================================================

void RedWareGame::updateStageSports(float dt, const InputState& in) {
    switch (_curMg) {
        // ---- 116. MG_O_HURDLE_DASH ----
        case MG_O_HURDLE_DASH: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            if (in.justPressed)     _m.cooldown  = 0.12f;

            if (_m.onGround && _m.cooldown > 0.0f) {
                _m.onGround = false;
                _m.cooldown = 0.0f;
                _m.pvy      = -196.0f * _speedMult;
                spawnBurst(_m.px, 92.0f, 7, C_CREAM, C_GOLD, 20.0f, 65.0f, true, 1);
            }

            if (!_m.onGround) {
                float grav = 720.0f * _speedMult * _speedMult;
                _m.pvy += grav * dt;
                _m.py  += _m.pvy * dt;
                if (_m.py >= 92.0f) {
                    _m.py       = 92.0f;
                    _m.pvy      = 0.0f;
                    _m.onGround = true;
                }
            }

            _m.valueA += _m.pvx * dt;
            for (int i = 0; i < 2; ++i) {
                _m.ex[i] -= _m.pvx * dt;
                if (_m.eType[i] == 0) {
                    if (fabsf(_m.ex[i] - _m.px) < 7.0f && _m.py > 77.0f) {
                        _m.eType[i] = 2;
                        addShake(4.8f);
                        spawnBurst(_m.ex[i], 82.0f, 18, C_WHITE, C_RED_BRIGHT, 35.0f, 115.0f, true, 2);
                        resolveOutcome(false, "TRIPPED!!");
                        return;
                    }
                    if (_m.ex[i] < _m.px - 10.0f) {
                        _m.eType[i] = 1;
                        _m.count++;
                        addShake(2.0f);
                        spawnBurst(_m.px, _m.py - 8.0f, 12, C_GOLD, C_EMERALD, 30.0f, 95.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.07f);
                            resolveOutcome(true, "GOLD MEDAL!");
                            return;
                        }
                    }
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // ---- 117. MG_O_WEIGHT_LIFT ----
        case MG_O_WEIGHT_LIFT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            float target = clampf((float)_m.count / (float)_m.targetCount, 0.0f, 1.0f);
            _m.valueA += (target - _m.valueA) * clampf(18.0f * dt, 0.0f, 1.0f);

            if (in.justPressed && _mgTime > 0.06f) {
                _m.count++;
                _m.actionTimer = 0.14f;
                addShake(2.0f);
                float barY = 82.0f - ((float)_m.count / (float)_m.targetCount) * 50.0f;
                spawnBurst((float)CANVAS_CX - 36.0f, barY, 5, C_GOLD, C_WHITE, 25.0f, 80.0f, true, 1);
                spawnBurst((float)CANVAS_CX + 36.0f, barY, 5, C_GOLD, C_WHITE, 25.0f, 80.0f, true, 1);

                if (_m.count >= _m.targetCount) {
                    _m.valueA = 1.0f;
                    addHitstop(0.08f);
                    addShake(5.5f);
                    addFlash(C_GOLD, 0.08f);
                    spawnBurst((float)CANVAS_CX - 40.0f, 28.0f, 18, C_GOLD, C_CYAN, 45.0f, 150.0f, true, 2);
                    spawnBurst((float)CANVAS_CX + 40.0f, 28.0f, 18, C_GOLD, C_CRIMSON, 45.0f, 150.0f, true, 2);
                    resolveOutcome(true, "WORLD RECORD!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO HEAVY!");
            break;
        }

        // ---- 118. MG_O_DART_BULL ----
        case MG_O_DART_BULL: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.ex[0]   = (float)CANVAS_CX + sinf(_m.valueA) * 28.0f;
                _m.ey[0]   = 56.0f + sinf(_m.valueA * 2.0f) * 13.0f;

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                    _m.px     = (float)CANVAS_CX;
                    _m.py     = 86.0f;
                    addShake(1.8f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO THROW!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt / (0.14f / _speedMult);
                float u = clampf(_m.timerA, 0.0f, 1.0f);
                _m.px = (float)CANVAS_CX + (_m.ex[0] - (float)CANVAS_CX) * u;
                _m.py = 86.0f + (_m.ey[0] - 86.0f) * u;
                if (u >= 1.0f) {
                    _m.step = 2;
                    float dx = _m.ex[0] - (float)CANVAS_CX;
                    float dy = _m.ey[0] - 56.0f;
                    if (sqrtf(dx * dx + dy * dy) <= _m.valueC) {
                        addHitstop(0.07f);
                        addShake(4.5f);
                        addFlash(C_GOLD, 0.07f);
                        spawnBurst(_m.ex[0], _m.ey[0], 26, C_GOLD, C_EMERALD, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "BULLSEYE!!");
                    } else {
                        addShake(2.2f);
                        spawnBurst(_m.ex[0], _m.ey[0], 10, C_WOOD, C_CREAM, 25.0f, 80.0f, true, 1);
                        resolveOutcome(false, "OFF TARGET!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 119. MG_O_BASKET_DUNK ----
        case MG_O_BASKET_DUNK: {
            if (_m.step == 0) {
                if (!in.down || _mgTime > 0.18f) _m.flagB = true;

                if (in.down && (_m.flagB || in.justPressed)) {
                    _m.flagA = true;
                    float rate = (1.02f + (float)(_diffLevel - 1) * 0.15f) * _speedMult;
                    _m.valueA += _m.valueB * rate * dt;
                    if (_m.valueA >= 1.0f)  { _m.valueA = 1.0f;  _m.valueB = -1.0f; }
                    if (_m.valueA <= 0.05f) { _m.valueA = 0.05f; _m.valueB =  1.0f; }
                } else if (_m.flagA && !in.down) {
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                    _m.flagA  = (fabsf(_m.valueA - _m.valueC) <= _m.valueD);
                    addShake(2.0f);
                    spawnBurst(_m.px, 92.0f, 10, C_ORANGE, C_GOLD, 25.0f, 85.0f, true, 2);
                }

                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "SHOT CLOCK!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt / (0.46f / _speedMult);
                float u = clampf(_m.timerA, 0.0f, 1.0f);
                float destX = _m.flagA ? 196.0f : ((_m.valueA < _m.valueC) ? 164.0f : 210.0f);
                float peakH = _m.flagA ? 52.0f  : ((_m.valueA < _m.valueC) ? 26.0f  : 64.0f);
                _m.px    = 48.0f + (destX - 48.0f) * u;
                _m.py    = 92.0f - 4.0f * peakH * u * (1.0f - u) - (_m.flagA ? (20.0f * u) : 0.0f);
                _m.ex[0] = _m.px + 12.0f;
                _m.ey[0] = _m.py - 28.0f;
                if ((esp_random() % 2) == 0) {
                    spawnBurst(_m.px, _m.py - 12.0f, 1, C_GOLD, C_ORANGE, 12.0f, 40.0f, false, 1);
                }

                if (u >= 1.0f) {
                    _m.step = 2;
                    if (_m.flagA) {
                        _m.ex[0] = 206.0f;
                        _m.ey[0] = 56.0f;
                        addHitstop(0.08f);
                        addShake(5.5f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst(206.0f, 48.0f, 30, C_ORANGE, C_GOLD, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "SLAM DUNK!!");
                    } else {
                        addShake(3.2f);
                        spawnBurst(_m.ex[0], _m.ey[0], 14, C_WOOD, C_ORANGE, 30.0f, 100.0f, true, 2);
                        resolveOutcome(false, (_m.valueA < _m.valueC) ? "AIR BALL!" : "BRICKED IT!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 120. MG_O_SOCCER_KICK ----
        case MG_O_SOCCER_KICK: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.ey[0]   = 63.0f + sinf(_m.valueA) * 26.0f;

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step        = 1;
                    _m.timerA      = 0.0f;
                    _m.actionTimer = 0.24f;
                    _m.flagA       = (fabsf(_m.ey[0] - _m.ey[1]) >= _m.valueC);
                    addShake(2.2f);
                    spawnBurst(72.0f, 84.0f, 10, C_GRASS_HI, C_WHITE, 25.0f, 85.0f, true, 1);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO KICK!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt / (0.20f / _speedMult);
                float u = clampf(_m.timerA, 0.0f, 1.0f);
                float endX = _m.flagA ? 228.0f : 202.0f;
                float endY = _m.flagA ? _m.ey[1] : _m.ey[0];
                _m.px = 72.0f + (endX - 72.0f) * u;
                _m.py = 84.0f + (endY - 84.0f) * u - sinf(u * PI_F) * 10.0f;

                if (u >= 1.0f) {
                    _m.step = 2;
                    if (_m.flagA) {
                        addHitstop(0.07f);
                        addShake(4.8f);
                        addFlash(C_GOLD, 0.07f);
                        spawnBurst(228.0f, _m.ey[1], 28, C_GOLD, C_EMERALD, 45.0f, 150.0f, true, 2);
                        resolveOutcome(true, "GOOOAL!!");
                    } else {
                        addShake(3.8f);
                        spawnBurst(202.0f, _m.ey[0], 16, C_WHITE, C_CRIMSON, 35.0f, 110.0f, true, 2);
                        resolveOutcome(false, "SAVED!!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 121. MG_O_BASEBALL_HIT ----
        case MG_O_BASEBALL_HIT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if (in.justPressed && _mgTime > 0.16f) {
                    _m.actionTimer = 0.25f;
                    _m.step        = 3;
                    addShake(2.2f);
                    resolveOutcome(false, "SWUNG EARLY!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step  = 1;
                    _m.ex[0] = 208.0f;
                    _m.ey[0] = 66.0f;
                    spawnBurst(208.0f, 66.0f, 6, C_WHITE, C_GOLD, 20.0f, 65.0f, false, 1);
                }
            } else if (_m.step == 1) {
                _m.ex[0] -= _m.pvx * dt;
                if (_diffLevel >= 3) {
                    float prog = clampf((208.0f - _m.ex[0]) / 130.0f, 0.0f, 1.0f);
                    _m.ey[0] = 66.0f - sinf(prog * PI_F) * 10.0f;
                }

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.actionTimer = 0.26f;
                    if (fabsf(_m.ex[0] - 78.0f) <= _m.valueC) {
                        _m.step = 2;
                        addHitstop(0.08f);
                        addShake(5.5f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst(78.0f, 66.0f, 30, C_GOLD, C_WHITE, 55.0f, 165.0f, true, 2);
                        resolveOutcome(true, "HOME RUN!!");
                    } else {
                        _m.step = 3;
                        addShake(2.5f);
                        resolveOutcome(false, (_m.ex[0] > 78.0f) ? "TOO EARLY!" : "TOO LATE!");
                    }
                    return;
                }

                if (_m.ex[0] < 46.0f) {
                    _m.step = 3;
                    addShake(3.0f);
                    resolveOutcome(false, "STRIKE OUT!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "STRIKE OUT!");
            break;
        }

        // ---- 122. MG_O_HIGH_JUMP ----
        case MG_O_HIGH_JUMP: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                    _m.valueC = _m.px;
                    _m.flagA  = (fabsf(_m.px - _m.valueA) <= _m.valueB);
                    addShake(2.0f);
                    spawnBurst(_m.px, 92.0f, 10, C_GOLD, C_CREAM, 25.0f, 80.0f, true, 1);
                } else if (_m.px >= 174.0f) {
                    _m.flagB = true;
                    addShake(4.5f);
                    spawnBurst(180.0f, 54.0f, 16, C_GOLD, C_WOOD, 35.0f, 110.0f, true, 2);
                    resolveOutcome(false, "KNOCKED BAR!");
                    return;
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO JUMP!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt / (0.48f / _speedMult);
                float u = clampf(_m.timerA, 0.0f, 1.0f);
                float endX = _m.flagA ? 216.0f : (_m.valueC + 58.0f);
                if (!_m.flagA && endX > 184.0f) endX = 184.0f;
                float peakH = _m.flagA ? 54.0f : 32.0f;
                _m.px = _m.valueC + (endX - _m.valueC) * u;
                _m.py = 92.0f - 4.0f * peakH * u * (1.0f - u) - (_m.flagA ? (12.0f * u) : 0.0f);

                if (!_m.flagA && _m.px >= 174.0f) {
                    _m.flagB = true;
                }

                if (u >= 1.0f) {
                    _m.step = 2;
                    if (_m.flagA) {
                        addHitstop(0.07f);
                        addShake(3.5f);
                        spawnBurst(216.0f, 80.0f, 26, C_GOLD, C_CYAN, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "CLEARED IT!!");
                    } else {
                        _m.flagB = true;
                        addShake(4.2f);
                        spawnBurst(180.0f, 58.0f, 16, C_AMBER, C_CRIMSON, 35.0f, 105.0f, true, 2);
                        resolveOutcome(false, (_m.valueC < _m.valueA) ? "TOO EARLY!" : "KNOCKED BAR!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 123. MG_O_BOXING_DODGE ----
        case MG_O_BOXING_DODGE: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                if (in.justPressed && _mgTime > 0.16f) {
                    _m.step = 3;
                    addShake(4.8f);
                    resolveOutcome(false, "TOO EARLY!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.timerB = 0.0f;
                    addShake(2.2f);
                    spawnBurst(186.0f, 44.0f, 12, C_GOLD, C_RED_BRIGHT, 30.0f, 95.0f, false, 2);
                }
            } else if (_m.step == 1) {
                _m.timerB += dt;
                if (in.justPressed) {
                    _m.step  = 2;
                    _m.px    = 128.0f;
                    _m.ex[0] = 206.0f;
                    addHitstop(0.08f);
                    addShake(6.0f);
                    addFlash(C_GOLD, 0.09f);
                    spawnBurst(164.0f, 52.0f, 32, C_GOLD, C_WHITE, 55.0f, 165.0f, true, 2);
                    resolveOutcome(true, "COUNTER KO!!");
                    return;
                }
                if (_m.timerB >= _m.valueB) {
                    _m.step  = 3;
                    _m.px    = 46.0f;
                    _m.ex[0] = 166.0f;
                    addShake(6.0f);
                    spawnBurst(76.0f, 58.0f, 22, C_CRIMSON, C_GOLD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(false, "KNOCKED OUT!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "KNOCKED OUT!");
            break;
        }

        // ---- 124. MG_O_CURLING_ICE ----
        case MG_O_CURLING_ICE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (_m.step == 0) {
                if (!in.down || _mgTime > 0.18f) _m.flagB = true;

                if (in.down && (_m.flagB || in.justPressed)) {
                    _m.flagA = true;
                    float rate = (0.94f + (float)(_diffLevel - 1) * 0.14f) * _speedMult;
                    _m.valueA += _m.valueB * rate * dt;
                    if (_m.valueA >= 1.0f)  { _m.valueA = 1.0f;  _m.valueB = -1.0f; }
                    if (_m.valueA <= 0.05f) { _m.valueA = 0.05f; _m.valueB =  1.0f; }
                } else if (_m.flagA && !in.down) {
                    _m.step        = 1;
                    _m.actionTimer = 0.22f;
                    float glideDist = _m.valueA * 210.0f;
                    float decel     = 290.0f * _speedMult * _speedMult;
                    _m.pvx          = sqrtf(2.0f * decel * glideDist);
                    _m.flagA        = (fabsf(_m.valueA - _m.valueC) <= _m.valueD);
                    addShake(1.6f);
                    spawnBurst(_m.px, _m.py, 8, C_CYAN, C_WHITE, 20.0f, 65.0f, true, 1);
                }

                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "FROZEN!!");
                    return;
                }
            } else if (_m.step == 1) {
                float decel = 290.0f * _speedMult * _speedMult;
                _m.px  += _m.pvx * dt;
                _m.pvx -= decel * dt;
                if ((esp_random() % 2) == 0 && _m.pvx > 25.0f) {
                    spawnBurst(_m.px - 6.0f, _m.py + 2.0f, 1, C_WHITE, C_CYAN, 10.0f, 38.0f, false, 1);
                }

                if (_m.px > 260.0f) {
                    resolveOutcome(false, "SLID PAST!");
                    return;
                }
                if (_m.pvx <= 0.0f) {
                    _m.pvx = 0.0f;
                    if (_m.flagA || fabsf(_m.px - _m.ex[0]) <= 18.0f) {
                        addHitstop(0.07f);
                        addShake(3.2f);
                        spawnBurst(_m.px, _m.py - 4.0f, 26, C_GOLD, C_CYAN, 40.0f, 135.0f, true, 2);
                        resolveOutcome(true, "IN THE HOUSE!");
                    } else {
                        resolveOutcome(false, (_m.px < _m.ex[0]) ? "TOO SHORT!" : "SLID PAST!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 125. MG_O_HAMMER_SPIN ----
        case MG_O_HAMMER_SPIN: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.ex[0]   = 84.0f + cosf(_m.valueA) * 28.0f;
                _m.ey[0]   = 60.0f + sinf(_m.valueA) * 28.0f;

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step    = 1;
                    _m.timerA  = 0.0f;
                    float ang  = wrapAngleRad(_m.valueA);
                    _m.flagA   = (fabsf(ang) <= _m.valueC);
                    float spd  = 340.0f * _speedMult;
                    _m.evx[0]  = cosf(ang) * spd;
                    _m.evy[0]  = sinf(ang) * spd;
                    addShake(3.0f);
                    spawnBurst(_m.ex[0], _m.ey[0], 10, C_GOLD, C_WHITE, 25.0f, 85.0f, false, 1);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "DIZZY!!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt;
                _m.ex[0]  += _m.evx[0] * dt;
                _m.ey[0]  += _m.evy[0] * dt;
                if ((esp_random() % 2) == 0) {
                    spawnBurst(_m.ex[0], _m.ey[0], 1, C_WHITE, C_GOLD, 12.0f, 40.0f, false, 1);
                }

                bool reached = (_m.ex[0] >= 246.0f || _m.ex[0] <= 10.0f ||
                                _m.ey[0] <= 12.0f  || _m.ey[0] >= 98.0f ||
                                _m.timerA >= (0.42f / _speedMult));
                if (reached) {
                    if (_m.flagA) {
                        addHitstop(0.08f);
                        addShake(5.2f);
                        addFlash(C_GOLD, 0.07f);
                        spawnBurst(clampf(_m.ex[0], 20.0f, 252.0f), clampf(_m.ey[0], 18.0f, 92.0f),
                                   28, C_GOLD, C_EMERALD, 45.0f, 150.0f, true, 2);
                        resolveOutcome(true, "88M RECORD!");
                    } else {
                        addShake(3.8f);
                        spawnBurst(clampf(_m.ex[0], 16.0f, 252.0f), clampf(_m.ey[0], 16.0f, 94.0f),
                                   16, C_CRIMSON, C_STONE, 30.0f, 100.0f, true, 2);
                        resolveOutcome(false, "FOUL THROW!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 126. MG_O_ARCHERY_WIND ----
        case MG_O_ARCHERY_WIND: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                float sightX = (float)CANVAS_CX + sinf(_m.valueA) * 44.0f;
                float sightY = 54.0f + sinf(_m.valueA * 0.5f) * 5.0f;
                _m.ex[0] = sightX;
                _m.ey[0] = sightY;
                _m.ex[1] = sightX - _m.valueC; // bow aim pin

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                    addShake(1.6f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO SHOT!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt / (0.20f / _speedMult);
                if (_m.timerA >= 1.0f) {
                    _m.timerA = 1.0f;
                    _m.step   = 2;
                    float dx  = _m.ex[0] - (float)CANVAS_CX;
                    float dy  = _m.ey[0] - 54.0f;
                    if (sqrtf(dx * dx + dy * dy) <= _m.valueD) {
                        addHitstop(0.08f);
                        addShake(4.2f);
                        addFlash(C_GOLD, 0.07f);
                        spawnBurst(_m.ex[0], _m.ey[0], 28, C_GOLD, C_WHITE, 45.0f, 150.0f, true, 2);
                        resolveOutcome(true, "GOLD ARROW!");
                    } else {
                        addShake(2.2f);
                        spawnBurst(_m.ex[0], _m.ey[0], 12, C_AMBER, C_WOOD, 25.0f, 80.0f, true, 1);
                        resolveOutcome(false, "WIND BLEW IT!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 127. MG_O_PHOTO_FINISH ----
        case MG_O_PHOTO_FINISH: {
            if (_m.step == 0) {
                _m.px    += _m.pvx * dt;
                _m.ex[0]  = _m.px + 3.5f + sinf(_mgTime * 11.0f) * 1.8f;

                if (in.justPressed && _mgTime > 0.14f) {
                    if (_m.px >= (_m.valueA - _m.valueB) && _m.px <= (_m.valueA + 4.0f)) {
                        _m.step = 1;
                        _m.px   = _m.valueA + 14.0f;
                        addHitstop(0.08f);
                        addShake(5.0f);
                        addFlash(C_WHITE, 0.12f);
                        spawnBurst(_m.valueA, 78.0f, 30, C_GOLD, C_WHITE, 50.0f, 160.0f, true, 2);
                        resolveOutcome(true, "PHOTO WIN!!");
                    } else {
                        _m.step  = 2;
                        _m.ex[0] = _m.valueA + 10.0f;
                        addShake(3.8f);
                        spawnBurst(_m.px, 90.0f, 14, C_AMBER, C_CRIMSON, 30.0f, 95.0f, true, 2);
                        resolveOutcome(false, "LUNGED EARLY!");
                    }
                    return;
                }

                if (_m.px > _m.valueA + 4.0f) {
                    _m.step  = 3;
                    _m.ex[0] = _m.valueA + 14.0f;
                    addFlash(C_WHITE, 0.08f);
                    addShake(3.5f);
                    resolveOutcome(false, "BY A NOSE!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        default: break;
    }
}

// =========================================================================
//                             RENDER DISPATCH
// =========================================================================

void RedWareGame::renderStageSports(GfxCanvas& gfx) {
    switch (_curMg) {
        // ---- 116. MG_O_HURDLE_DASH ----
        case MG_O_HURDLE_DASH: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Olympic bunting pennants across sunny sky
            static const uint16_t PEN[4] = { C_CRIMSON, C_GOLD, C_SKY, C_EMERALD };
            for (int x = 0; x < CANVAS_W; x += 22) {
                gfx.fillTriangle(x, 0, x + 11, 9, x + 22, 0, PEN[(x / 22) & 3]);
            }

            // Terracotta Olympic running track (y=78..102)
            gfx.fillRect(0, 78, CANVAS_W, 24, C_BRICK);
            gfx.drawHLine(0, 78, CANVAS_W, C_WHITE);
            gfx.drawHLine(0, 88, CANVAS_W, C_CREAM);
            gfx.drawHLine(0, 99, CANVAS_W, C_WHITE);
            int dashOff = ((int)_m.valueA) % 28;
            for (int x = -dashOff; x < CANVAS_W; x += 28) {
                gfx.fillRect(x, 93, 12, 2, C_CREAM);
            }

            // 2 White-and-Red Track Hurdles!
            for (int i = 0; i < 2; ++i) {
                int hx = (int)_m.ex[i];
                if (hx < -18 || hx > CANVAS_W + 18) continue;
                if (_m.eType[i] == 2) {
                    // Knocked flat!
                    gfx.fillRect(hx - 4, 88, 18, 5, C_WHITE);
                    gfx.fillRect(hx, 88, 5, 5, C_CRIMSON);
                    gfx.fillRect(hx + 8, 88, 5, 5, C_CRIMSON);
                } else {
                    // Jump cue chevron on track ahead of upcoming hurdle
                    if (_m.eType[i] == 0 && hx > 52 && hx < 120) {
                        gfx.fillRectBlend50(hx - 24, 89, 18, 7, C_GOLD);
                    }
                    // L-shaped steel base + vertical post
                    gfx.fillRect(hx - 3, 91, 14, 3, C_STONE);
                    gfx.fillRect(hx - 2, 74, 4, 19, C_WHITE);
                    gfx.drawRect(hx - 2, 74, 4, 19, C_OUTLINE);
                    // Crisp white-and-red striped hurdle crossbar!
                    gfx.fillRect(hx - 6, 73, 12, 6, C_WHITE);
                    gfx.fillRect(hx - 6, 73, 4, 6, C_CRIMSON);
                    gfx.fillRect(hx + 2, 73, 4, 6, C_CRIMSON);
                    gfx.drawRect(hx - 6, 73, 12, 6, C_OUTLINE);
                }
            }

            // Red sprinting & leaping!
            gfx.fillEllipseShadow((int)_m.px, 94, _m.onGround ? 14 : 9, 3);
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((!_m.onGround || _outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_RUN);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // Hurdle clear pips top-right
            for (int i = 0; i < 2; ++i) {
                int cx = 222 + i * 16;
                gfx.fillCircle(cx, 12, 5, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(cx, 12, 5, C_WHITE);
            }
            break;
        }

        // ---- 117. MG_O_WEIGHT_LIFT ----
        case MG_O_WEIGHT_LIFT: {
            MgScenes::drawBg(gfx, BG_DAWN_CANYON, _mgTime);

            // Olympic rings banner behind lifting stage!
            gfx.fillRect(68, 22, 132, 24, rgb565BE(26, 18, 42));
            gfx.drawRect(68, 22, 132, 24, C_GOLD);
            gfx.drawCircle(106, 32, 6, C_SKY);
            gfx.drawCircle(120, 32, 6, C_WHITE);
            gfx.drawCircle(134, 32, 6, C_CRIMSON);
            gfx.drawCircle(113, 38, 6, C_GOLD);
            gfx.drawCircle(127, 38, 6, C_EMERALD);

            // Heavy hardwood Olympic lifting platform (y=86..102)
            gfx.fillRoundedRect(46, 86, 176, 16, C_WOOD);
            gfx.drawRect(46, 86, 176, 16, C_GOLD);
            gfx.fillRect(54, 88, 160, 4, C_AMBER);

            // Cheering spectators on sides
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _globalTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 26, 94, 2, false);

            // Woodcutter straining to hoist the colossal barbell!
            int shakeX = (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING) ? ((((int)(_globalTime * 45.0f)) & 1) ? 2 : -2) : 0;
            AnimId wAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL :
                           ((_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, wAnim, _globalTime * 2.2f);
            gfx.fillEllipseShadow(CANVAS_CX, 92, 20, 4);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, CANVAS_CX + shakeX, 92, 2, false);

            // Colossal Iron Barbell rising from y=82 -> y=30!
            int barY = 82 - (int)(_m.valueA * 52.0f);
            int sag  = (_outcome == Outcome::WON) ? 0 : (int)((1.0f - _m.valueA * 0.5f) * 4.0f);
            // Steel shaft bending slightly under colossal weight
            gfx.drawLine(CANVAS_CX - 54, barY + sag, CANVAS_CX, barY, C_WHITE, 3);
            gfx.drawLine(CANVAS_CX, barY, CANVAS_CX + 54, barY + sag, C_WHITE, 3);
            gfx.drawLine(CANVAS_CX - 54, barY + sag + 1, CANVAS_CX + 54, barY + sag + 1, C_STONE, 1);

            // Giant iron weight plates on both ends!
            for (int side = -1; side <= 1; side += 2) {
                int px = CANVAS_CX + side * 48;
                int py = barY + sag;
                gfx.fillCircle(px, py, 14, C_STONE_DK);
                gfx.drawCircle(px, py, 14, C_OUTLINE);
                gfx.drawRingThick(px, py, 11, 2, C_CRIMSON);
                gfx.fillCircle(px, py, 6, C_STONE);
                gfx.fillCircle(px, py, 3, C_GOLD);
            }

            // Victory star fireworks overhead!
            if (_outcome == Outcome::WON) {
                for (int i = 0; i < 6; ++i) {
                    float a = (float)i * 1.047f + _globalTime * 4.0f;
                    int sx = CANVAS_CX + (int)(cosf(a) * 56.0f);
                    int sy = 30 + (int)(sinf(a) * 14.0f);
                    gfx.fillCircle(sx, sy, 3, (i & 1) ? C_GOLD : C_CYAN);
                }
            }

            MgScenes::drawMeterBar(gfx, 74, 11, 120, 9, _m.valueA, (_m.valueA > 0.7f) ? C_EMERALD : C_GOLD);
            break;
        }

        // ---- 118. MG_O_DART_BULL ----
        case MG_O_DART_BULL: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Pub chalkboard scoreboard on left
            gfx.fillRect(14, 24, 52, 46, rgb565BE(20, 38, 28));
            gfx.drawRect(14, 24, 52, 46, C_WOOD);
            gfx.drawTextCentered(40, 30, "DARTS", C_GOLD, 1, false);
            gfx.drawHLine(18, 40, 44, C_WHITE);
            gfx.drawTextCentered(40, 46, "501", C_CREAM, 1, false);
            gfx.drawTextCentered(40, 58, "BULL!", C_EMERALD, 1, false);

            // Outer black dartboard surround + brass wire spokes
            gfx.fillCircle(CANVAS_CX, 56, 39, C_OUTLINE);
            gfx.drawCircle(CANVAS_CX, 56, 39, C_GOLD);
            gfx.drawCircle(CANVAS_CX, 56, 34, C_STONE);
            // Crisp bullseye via MgScenes::drawTargetBullseye!
            MgScenes::drawTargetBullseye(gfx, CANVAS_CX, 56, 30);
            for (int i = 0; i < 8; ++i) {
                float a = (float)i * (PI_F * 0.25f);
                gfx.drawLine(CANVAS_CX + (int)(cosf(a) * 8.0f), 56 + (int)(sinf(a) * 8.0f),
                             CANVAS_CX + (int)(cosf(a) * 32.0f), 56 + (int)(sinf(a) * 32.0f), C_OUTLINE, 1);
            }
            gfx.fillCircle(CANVAS_CX, 56, 4, C_GOLD);

            // Sweeping crosshair reticle!
            int tx = (int)_m.ex[0], ty = (int)_m.ey[0];
            float dx = _m.ex[0] - (float)CANVAS_CX;
            float dy = _m.ey[0] - 56.0f;
            bool onBull = (sqrtf(dx * dx + dy * dy) <= _m.valueC);
            if (_m.step == 0) {
                uint16_t retCol = onBull ? C_EMERALD : C_CYAN;
                gfx.drawRingThick(tx, ty, 9, 2, retCol);
                gfx.drawHLine(tx - 13, ty, 7, retCol);
                gfx.drawHLine(tx + 7, ty, 7, retCol);
                gfx.drawVLine(tx, ty - 13, 7, retCol);
                gfx.drawVLine(tx, ty + 7, 7, retCol);
                if (onBull) {
                    gfx.drawTextOutlinedCentered(222, 46, "NOW!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Pub dart (ready at bottom, flying, or stuck in board!)
            int dtx = (_m.step == 0) ? (CANVAS_CX + (tx - CANVAS_CX) / 3) : (int)_m.px;
            int dty = (_m.step == 0) ? 84 : (int)_m.py;
            gfx.drawLine(dtx, dty, dtx + 12, dty + 10, C_GOLD, 2);
            gfx.fillCircle(dtx, dty, 2, C_WHITE);
            gfx.fillTriangle(dtx + 10, dty + 8, dtx + 20, dty + 6, dtx + 16, dty + 16, C_CRIMSON);
            gfx.fillTriangle(dtx + 8, dty + 10, dtx + 14, dty + 18, dtx + 20, dty + 12, C_GOLD);
            break;
        }

        // ---- 119. MG_O_BASKET_DUNK ----
        case MG_O_BASKET_DUNK: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            // Woodland timber basketball court floor (y=88..102)
            gfx.fillRect(0, 88, CANVAS_W, 14, C_AMBER);
            gfx.drawHLine(0, 88, CANVAS_W, C_GOLD);
            gfx.drawHLine(0, 95, CANVAS_W, C_WOOD);
            gfx.drawVLine(152, 88, 14, C_WHITE); // key line

            // Woodland Hoop mounted on sturdy oak tree post (right)
            gfx.fillRect(224, 24, 12, 74, C_WOOD_DARK);
            gfx.drawVLine(227, 24, 74, C_WOOD);
            // Wooden backboard with painted crimson shooter square
            gfx.fillRect(216, 20, 10, 34, C_CREAM);
            gfx.drawRect(216, 20, 10, 34, C_WOOD_DARK);
            gfx.drawRect(217, 32, 6, 12, C_CRIMSON);
            // Rim & woven white net (swishes on dunk!)
            int netWob = (_outcome == Outcome::WON) ? (int)(sinf(_globalTime * 35.0f) * 3.0f) : 0;
            gfx.fillRect(194, 46, 24, 3, C_RED_BRIGHT);
            gfx.drawLine(196, 49, 200 + netWob, 64, C_WHITE, 1);
            gfx.drawLine(216, 49, 212 + netWob, 64, C_WHITE, 1);
            gfx.drawLine(202, 49, 206 + netWob, 64, C_WHITE, 1);
            gfx.drawLine(210, 49, 204 + netWob, 64, C_WHITE, 1);
            gfx.drawHLine(198 + netWob / 2, 56, 16, C_WHITE);
            gfx.drawHLine(200 + netWob, 63, 12, C_WHITE);

            // Red crouching to charge or soaring through the air!
            gfx.fillEllipseShadow((int)_m.px, 94, (_m.step == 0) ? 14 : 9, 3);
            AnimId rAnim = (_m.step == 0) ? ANIM_IDLE :
                           ((_outcome == Outcome::LOST) ? ANIM_HIT : ANIM_SPECIAL);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _globalTime * 2.0f);
            int crouch = (_m.step == 0 && _m.flagA) ? 4 : 0;
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py + crouch, 2, false);

            // Orange Pumpkin Basketball!
            drawPumpkinBall(gfx, (int)_m.ex[0], (int)_m.ey[0] + crouch, 7);

            // Power Sweet Meter across top!
            float z0 = clampf(_m.valueC - _m.valueD, 0.0f, 1.0f);
            float z1 = clampf(_m.valueC + _m.valueD, 0.0f, 1.0f);
            MgScenes::drawSweetMeter(gfx, 54, 12, 160, 10, _m.valueA, z0, z1);
            break;
        }

        // ---- 120. MG_O_SOCCER_KICK ----
        case MG_O_SOCCER_KICK: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Striped emerald soccer pitch (y=80..102)
            gfx.fillRect(0, 80, CANVAS_W, 22, C_GRASS);
            for (int x = 0; x < CANVAS_W; x += 28) {
                gfx.fillRect(x, 80, 14, 22, rgb565BE(56, 174, 78));
            }
            gfx.drawHLine(0, 80, CANVAS_W, C_WHITE);

            // Goal frame & white mesh net on right (x=206..256, y=26..94)
            gfx.fillRectBlend50(208, 28, 46, 66, C_BLACK);
            for (int x = 214; x < 254; x += 8) gfx.drawVLine(x, 28, 66, C_STONE);
            for (int y = 34; y < 94; y += 8)  gfx.drawHLine(208, y, 46, C_STONE);
            gfx.fillRect(204, 24, 52, 4, C_WHITE);
            gfx.fillRect(204, 24, 4, 72, C_WHITE);
            gfx.fillRect(252, 24, 4, 72, C_WHITE);

            // Glowing aimed target corner & shot line!
            int targetY = (int)_m.ey[1];
            bool isOpen = (fabsf(_m.ey[0] - _m.ey[1]) >= _m.valueC);
            if (_m.step == 0) {
                uint16_t cueCol = isOpen ? C_EMERALD : C_RED_BRIGHT;
                gfx.drawDottedLine(76, 84, 226, targetY, cueCol, 6);
                gfx.drawRingThick(228, targetY, 10, 2, cueCol);
                if (isOpen) {
                    gfx.drawTextOutlinedCentered(142, 20, "OPEN!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Diving Wolf Goalkeeper patrolling goal mouth!
            int wy = (int)_m.ey[0];
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, (_outcome == Outcome::LOST) ? ANIM_ATTACK : ANIM_SPECIAL, _globalTime * 2.2f);
            gfx.drawSprite(SPR_WOLF, wFr, 200, wy, 2, true);
            // Goalkeeper lime gloves
            gfx.fillCircle(186, wy - 6, 4, C_EMERALD);
            gfx.fillCircle(186, wy + 6, 4, C_EMERALD);

            // Red kicker on left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _globalTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 44, 92, 2, false);

            // Soccer Ball!
            gfx.fillEllipseShadow((int)_m.px, 92, 6, 2);
            drawSoccerBall(gfx, (int)_m.px, (int)_m.py, 6);
            break;
        }

        // ---- 121. MG_O_BASEBALL_HIT ----
        case MG_O_BASEBALL_HIT: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Stadium outfield wall with bright gold Home-Run rail!
            gfx.fillRect(0, 56, CANVAS_W, 28, C_PINE);
            gfx.fillRect(0, 55, CANVAS_W, 3, C_GOLD);
            gfx.drawText(118, 62, "350 FT", C_CREAM, 1, false);

            // Infield dirt strip & crisp white Home Plate
            gfx.fillRect(0, 84, CANVAS_W, 18, C_AMBER);
            gfx.drawHLine(0, 84, CANVAS_W, C_GRASS_HI);
            gfx.fillRect(70, 90, 16, 5, C_WHITE);
            gfx.drawRect(70, 90, 16, 5, C_OUTLINE);

            // Glowing Strike Zone box right over Home Plate (x=58..98, y=52..78)
            bool inZone = (_m.step == 1 && fabsf(_m.ex[0] - 78.0f) <= _m.valueC);
            uint16_t szCol = inZone ? C_EMERALD : C_CREAM;
            if (inZone) gfx.fillRectBlend50(62, 54, 32, 24, C_EMERALD);
            gfx.drawRect(62, 54, 32, 24, szCol);
            if (inZone && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(78, 42, "SWING!", C_GOLD, C_OUTLINE, 1);
            }

            // Wolf pitcher on right mound!
            gfx.fillRoundedRect(204, 84, 40, 8, C_WOOD);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, (_m.step >= 1) ? ANIM_ATTACK : ANIM_IDLE, _globalTime * 2.0f);
            gfx.drawSpriteFeet(SPR_WOLF, wFr, 224, 88, 2, true);

            // Red batter on left + wooden baseball bat!
            bool swung = (_m.actionTimer > 0.0f || _m.step >= 2);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, swung ? ANIM_ATTACK : ANIM_IDLE, _globalTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 42, 92, 2, false);
            if (swung) {
                gfx.drawLine(50, 68, 86, 60, C_AMBER, 4);
                gfx.drawLine(50, 67, 86, 59, C_GOLD, 1);
            } else {
                gfx.drawLine(46, 66, 30, 44, C_AMBER, 4);
                gfx.drawLine(46, 65, 30, 43, C_GOLD, 1);
            }

            // Pitched Fastball or Home Run Comet!
            if (_m.step == 1) {
                int bx = (int)_m.ex[0], by = (int)_m.ey[0];
                gfx.drawLine(bx + 6, by, bx + 22, by, C_WHITE, 2);
                gfx.fillCircle(bx, by, 5, C_WHITE);
                gfx.drawCircle(bx, by, 5, C_OUTLINE);
                gfx.putPixel(bx - 1, by - 2, C_CRIMSON);
                gfx.putPixel(bx + 1, by + 1, C_CRIMSON);
            } else if (_m.step == 2) {
                // Blazing Home Run star shooting into upper-right sky!
                int hx = 82 + (int)(_outcomeTime * 320.0f);
                int hy = 62 - (int)(_outcomeTime * 150.0f);
                if (hx < CANVAS_W + 10 && hy > -10) {
                    gfx.drawLine(78, 64, hx, hy, C_GOLD, 2);
                    gfx.fillCircle(hx, hy, 5, C_WHITE);
                }
            }
            break;
        }

        // ---- 122. MG_O_HIGH_JUMP ----
        case MG_O_HIGH_JUMP: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Runway track (y=86..102)
            gfx.fillRect(0, 86, CANVAS_W, 16, C_BRICK);
            gfx.drawHLine(0, 86, CANVAS_W, C_WHITE);

            // Glowing Takeoff Board!
            int b0 = (int)(_m.valueA - _m.valueB);
            int bw = (int)(_m.valueB * 2.0f);
            bool onBoard = (_m.step == 0 && fabsf(_m.px - _m.valueA) <= _m.valueB);
            gfx.fillRect(b0, 86, bw, 8, onBoard ? C_EMERALD : C_GOLD);
            gfx.drawRect(b0, 86, bw, 8, C_WHITE);
            if (onBoard && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered((int)_m.valueA, 22, "JUMP!", C_EMERALD, C_OUTLINE, 1);
            }

            // Plush royal-blue foam landing mat on right!
            gfx.fillRoundedRect(192, 74, 58, 22, C_SKY);
            gfx.fillRect(196, 76, 50, 5, C_CYAN);
            gfx.drawRect(192, 74, 58, 22, C_OUTLINE);

            // High-jump standards & Bamboo Crossbar (x=180, y=52)!
            gfx.fillRect(178, 34, 4, 58, C_STONE);
            gfx.fillRect(174, 88, 12, 4, C_STONE_DK);
            if (_m.flagB) {
                // Knocked bamboo bar tumbling down!
                gfx.drawLine(172, 68, 198, 86, C_GOLD, 3);
                gfx.drawLine(172, 67, 198, 85, C_GRASS_HI, 1);
            } else {
                gfx.fillRect(171, 50, 18, 4, C_GOLD);
                gfx.drawHLine(171, 51, 18, C_GRASS_HI);
                gfx.drawRect(171, 50, 18, 4, C_OUTLINE);
            }

            // Red sprinting & clearing the bar!
            gfx.fillEllipseShadow((int)_m.px, 94, (_m.step == 0) ? 14 : 9, 3);
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((_m.step >= 1) ? ANIM_SPECIAL : ANIM_RUN);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _globalTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 2, false);
            break;
        }

        // ---- 123. MG_O_BOXING_DODGE ----
        case MG_O_BOXING_DODGE: {
            // Dramatic boxing arena backdrop + overhead spotlight!
            gfx.fillGradientV(0, 82, 16, 12, 34, 38, 18, 52);
            gfx.fillTriangle(CANVAS_CX, 0, 56, 86, 212, 86, C_GOLD, true);

            // Boxing ring ropes & corner posts!
            gfx.fillRect(8, 26, 8, 68, C_CRIMSON);
            gfx.fillRect(252, 26, 8, 68, C_SKY);
            gfx.drawHLine(14, 38, 240, C_CRIMSON);
            gfx.drawHLine(14, 54, 240, C_WHITE);
            gfx.drawHLine(14, 70, 240, C_SKY);
            // Ring mat canvas (y=80..102)
            gfx.fillRect(0, 80, CANVAS_W, 22, rgb565BE(46, 84, 152));
            gfx.drawHLine(0, 80, CANVAS_W, C_WHITE);

            // Giant Bear boxer on right (scale 3!)
            int bob = (int)(sinf(_globalTime * 8.0f) * 2.0f);
            int bx  = (int)_m.ex[0] + ((_m.step == 1) ? 8 : 0);
            AnimId bAnim = (_m.step == 2) ? ANIM_HIT :
                           ((_m.step == 1 || _m.step == 3) ? ANIM_ATTACK : ANIM_IDLE);
            SpriteTint bTint = (_m.step == 1) ? TINT_GOLD :
                               ((_m.step == 2) ? TINT_CRIMSON : TINT_NONE);
            uint8_t bFr = GfxCanvas::animFrame(SPR_BEAR, bAnim, _globalTime * 2.0f);
            gfx.fillEllipseShadow(bx, 96, 30, 5);
            gfx.drawSpriteFeet(SPR_BEAR, bFr, bx, 96 + bob, 3, true, bTint);

            // Bear's giant boxing glove!
            if (_m.step == 0) {
                drawBoxingGlove(gfx, bx - 30, 62 + bob, 9, C_CRIMSON, true);
            } else if (_m.step == 1) {
                // Glowing windup fist + HUGE [!] cue!
                gfx.fillCircleBlend50(bx + 20, 52, 18, C_GOLD);
                drawBoxingGlove(gfx, bx + 20, 52, 11, C_GOLD, true);
                gfx.fillCircleBlend50(134, 34, 18, C_RED_BRIGHT);
                gfx.drawTextOutlinedCentered(134, 24, "!", C_GOLD, C_CRIMSON, 3);
            } else if (_m.step == 3) {
                // Smashed Red!
                drawBoxingGlove(gfx, 96, 58, 12, C_RED_BRIGHT, true);
            }

            // Red boxer weaving & landing counter-jab!
            int rx = (int)_m.px;
            AnimId rAnim = (_m.step == 2) ? ANIM_ATTACK :
                           ((_m.step == 3) ? ANIM_HIT : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _globalTime * 2.2f);
            gfx.fillEllipseShadow(rx, 94, 14, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, rx, 94 - bob, 2, false,
                               (_m.step == 3) ? TINT_CRIMSON : TINT_NONE);
            if (_m.step == 2) {
                // Glowing counter-jab punch hitting Bear!
                gfx.drawLine(rx + 12, 62, 158, 52, C_GOLD, 4);
                drawBoxingGlove(gfx, 160, 52, 9, C_GOLD, false);
            } else {
                drawBoxingGlove(gfx, rx + 18, 66 - bob, 6, C_RED_BRIGHT, false);
            }
            break;
        }

        // ---- 124. MG_O_CURLING_ICE ----
        case MG_O_CURLING_ICE: {
            MgScenes::drawBg(gfx, BG_SNOWY_PEAK, _mgTime);

            // Glossy frozen pond curling lane (y=72..102)
            gfx.fillRect(0, 72, CANVAS_W, 30, rgb565BE(172, 224, 250));
            gfx.drawHLine(0, 72, CANVAS_W, C_WHITE);
            gfx.drawHLine(0, 76, CANVAS_W, C_CYAN);
            gfx.drawHLine(0, 96, CANVAS_W, C_SKY);
            // Ice sheen diagonals
            for (int x = 12; x < CANVAS_W; x += 44) {
                gfx.drawLine(x, 76, x + 14, 94, C_WHITE, 1);
            }

            // Perspective Red-White-Blue Curling House bullseye painted on the ice!
            int hx = (int)_m.ex[0];
            gfx.fillRoundedRect(hx - 24, 79, 48, 16, C_SKY);
            gfx.fillRoundedRect(hx - 17, 81, 34, 12, C_WHITE);
            gfx.fillRoundedRect(hx - 10, 83, 20, 8,  C_RED_BRIGHT);
            gfx.fillRoundedRect(hx - 4,  85, 8,  4,  C_GOLD);
            gfx.drawVLine(hx, 74, 24, C_WHITE);

            // Red curler on left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _globalTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 26, 88, 2, false);

            // Woodcutter sweeping vigorously ahead of gliding stone!
            if (_m.step == 1 && _m.px < 236.0f) {
                int sw = ((int)(_globalTime * 22.0f) & 1) ? 4 : -4;
                int sx = (int)_m.px + 22;
                gfx.drawLine(sx + 8, 62, sx + sw, 86, C_WOOD, 2);
                gfx.fillRect(sx + sw - 5, 84, 10, 4, C_GOLD);
            }

            // Aim preview marker while charging!
            if (_m.step == 0 && _m.flagA) {
                int predX = 50 + (int)(_m.valueA * 210.0f);
                bool inHouse = (fabsf(_m.valueA - _m.valueC) <= _m.valueD);
                gfx.drawDottedLine(56, 86, predX, 86, inHouse ? C_EMERALD : C_WHITE, 6);
                gfx.fillTriangle(predX, 81, predX - 4, 74, predX + 4, 74, inHouse ? C_EMERALD : C_GOLD);
            }

            // Polished granite curling stone with crimson handle!
            int stx = (int)_m.px, sty = (int)_m.py;
            gfx.fillEllipseShadow(stx, sty + 4, 10, 3);
            gfx.fillRoundedRect(stx - 9, sty - 4, 18, 8, C_STONE);
            gfx.fillRect(stx - 8, sty - 2, 16, 3, C_GOLD);
            gfx.drawRect(stx - 9, sty - 4, 18, 8, C_OUTLINE);
            gfx.fillRect(stx - 4, sty - 8, 9, 4, C_CRIMSON);
            gfx.drawRect(stx - 4, sty - 8, 9, 4, C_OUTLINE);

            // Strength Sweet Meter across top!
            float z0 = clampf(_m.valueC - _m.valueD, 0.0f, 1.0f);
            float z1 = clampf(_m.valueC + _m.valueD, 0.0f, 1.0f);
            MgScenes::drawSweetMeter(gfx, 54, 12, 160, 10, _m.valueA, z0, z1);
            break;
        }

        // ---- 125. MG_O_HAMMER_SPIN ----
        case MG_O_HAMMER_SPIN: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Olympic green throwing sector fanning rightwards from (84, 60)!
            int cx = 84, cy = 60;
            float ang = wrapAngleRad(_m.valueA);
            bool inArc = (fabsf(ang) <= _m.valueC);
            int topY = cy - (int)(tanf(_m.valueC) * 184.0f);
            int botY = cy + (int)(tanf(_m.valueC) * 184.0f);
            if (topY < 8)   topY = 8;
            if (botY > 102) botY = 102;
            gfx.fillTriangle(cx, cy, CANVAS_W, topY, CANVAS_W, botY,
                             inArc ? C_EMERALD : C_GRASS, true);
            gfx.drawLine(cx, cy, CANVAS_W, topY, C_WHITE, 2);
            gfx.drawLine(cx, cy, CANVAS_W, botY, C_WHITE, 2);
            // Distance arc markers
            gfx.drawVLine(162, 42, 36, C_CREAM);
            gfx.drawVLine(216, 30, 60, C_CREAM);
            gfx.drawText(220, 56, "80M", C_GOLD, 1, true);

            // Concrete throwing circle + left safety cage arc!
            gfx.fillCircle(cx, cy, 24, C_STONE);
            gfx.drawRingThick(cx, cy, 24, 2, C_WHITE);
            gfx.drawLine(cx - 26, cy - 22, cx - 26, cy + 22, C_STONE_DK, 3);

            // Woodcutter spinning in center!
            bool flipW = (cosf(_m.valueA) < 0.0f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.step >= 1) ? ANIM_ATTACK : ANIM_RUN, _globalTime * 2.8f);
            gfx.drawSprite(SPR_WOODCUTTER, wFr, cx, cy, 2, flipW);

            // Steel hammer wire & glowing aim ray!
            int hx = (int)_m.ex[0], hy = (int)_m.ey[0];
            if (_m.step == 0) {
                gfx.drawLine(cx, cy, hx, hy, C_WHITE, 2);
                int rayX = cx + (int)(cosf(_m.valueA) * 58.0f);
                int rayY = cy + (int)(sinf(_m.valueA) * 58.0f);
                gfx.drawDottedLine(hx, hy, rayX, rayY, inArc ? C_GOLD : C_RED_BRIGHT, 5);
                if (inArc && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(176, 16, "RELEASE!", C_GOLD, C_OUTLINE, 1);
                }
            }
            // Iron Olympic hammer ball!
            gfx.fillCircle(hx, hy, 6, C_STONE_DK);
            gfx.drawCircle(hx, hy, 6, C_WHITE);
            gfx.fillCircle(hx - 2, hy - 2, 2, C_GOLD);
            break;
        }

        // ---- 126. MG_O_ARCHERY_WIND ----
        case MG_O_ARCHERY_WIND: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Animated wind streaks across the range!
            bool windRight = (_m.valueC > 0.0f);
            for (int i = 0; i < 6; ++i) {
                float rawX = fmodf(i * 47.0f + (windRight ? 1.0f : -1.0f) * _globalTime * 95.0f + 536.0f, 268.0f);
                int wy = 20 + i * 12;
                gfx.drawHLine((int)rawX, wy, 14, C_WHITE);
            }

            // Fluttering crimson wind flag on left!
            gfx.drawVLine(36, 22, 70, C_WOOD_DARK);
            int fd = windRight ? 1 : -1;
            int fl = ((int)(_globalTime * 16.0f) & 1) ? 2 : -2;
            gfx.fillTriangle(36, 24, 36 + fd * 24, 28 + fl, 36, 36, C_CRIMSON);
            gfx.drawTextOutlined(14, 12, windRight ? "WIND >>" : "<< WIND", C_CYAN, C_OUTLINE, 1);

            // Wooden archery tripod easel + straw bale + Bullseye Target!
            gfx.drawLine(118, 70, 108, 94, C_WOOD_DARK, 3);
            gfx.drawLine(150, 70, 160, 94, C_WOOD_DARK, 3);
            gfx.fillRoundedRect(CANVAS_CX - 28, 28, 56, 52, C_AMBER);
            gfx.drawRect(CANVAS_CX - 28, 28, 56, 52, C_WOOD_DARK);
            MgScenes::drawTargetBullseye(gfx, CANVAS_CX, 54, 23);

            // Bow pin & Wind-adjusted glowing sight!
            int sx = (int)_m.ex[0], sy = (int)_m.ey[0];
            int bx = (int)_m.ex[1];
            float dx = _m.ex[0] - (float)CANVAS_CX;
            float dy = _m.ey[0] - 54.0f;
            bool onGold = (sqrtf(dx * dx + dy * dy) <= _m.valueD);

            if (_m.step == 0) {
                // Dashed cyan wind-shift vector from bow pin to adjusted impact sight!
                gfx.drawDottedLine(bx, sy, sx, sy, C_CYAN, 4);
                gfx.drawCircle(bx, sy, 4, C_CREAM);
                // Wind-adjusted target sight reticle!
                uint16_t sCol = onGold ? C_EMERALD : C_GOLD;
                gfx.drawRingThick(sx, sy, 8, 2, sCol);
                gfx.drawHLine(sx - 11, sy, 6, sCol);
                gfx.drawHLine(sx + 6, sy, 6, sCol);
                gfx.drawVLine(sx, sy - 11, 6, sCol);
                gfx.drawVLine(sx, sy + 6, 6, sCol);
                if (onGold) {
                    gfx.drawTextOutlinedCentered(218, 48, "FIRE!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Wooden recurve bow silhouette at bottom
            int bowDrawX = (int)clampf((float)bx, 34.0f, 234.0f);
            gfx.drawLine(bowDrawX - 18, 98, bowDrawX, 86, C_WOOD, 3);
            gfx.drawLine(bowDrawX, 86, bowDrawX + 18, 98, C_WOOD, 3);

            // Flying or stuck arrow!
            if (_m.step >= 1) {
                float u  = clampf(_m.timerA, 0.0f, 1.0f);
                int ax = (int)(_m.ex[1] + (_m.ex[0] - _m.ex[1]) * (u * u));
                int ay = (int)(86.0f + (_m.ey[0] - 86.0f) * u);
                gfx.drawLine(ax, ay, ax - fd * 5, ay + 10, C_WOOD, 2);
                gfx.fillCircle(ax, ay, 2, C_WHITE);
                gfx.fillTriangle(ax - fd * 5, ay + 10, ax - fd * 8, ay + 14, ax - fd * 2, ay + 14, C_CRIMSON);
            }
            break;
        }

        // ---- 127. MG_O_PHOTO_FINISH ----
        case MG_O_PHOTO_FINISH: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Stadium grandstands & cheering crowd dots!
            gfx.fillRect(0, 38, CANVAS_W, 24, C_STONE_DK);
            gfx.drawHLine(0, 38, CANVAS_W, C_GOLD);
            for (int x = 6; x < CANVAS_W; x += 12) {
                uint16_t cc = ((x / 12) % 3 == 0) ? C_CRIMSON : (((x / 12) & 1) ? C_GOLD : C_CYAN);
                gfx.fillCircle(x, 48 + ((x * 3) & 3), 2, cc);
            }

            // Dual Olympic sprint lanes (y=62..102)
            gfx.fillRect(0, 62, CANVAS_W, 40, C_BRICK);
            gfx.drawHLine(0, 62, CANVAS_W, C_WHITE);
            gfx.drawHLine(0, 82, CANVAS_W, C_WHITE);
            gfx.drawHLine(0, 101, CANVAS_W, C_WHITE);

            // Glowing Final-Yard Lunge Zone right before finish tape!
            int finX = (int)_m.valueA;
            int z0   = (int)(_m.valueA - _m.valueB);
            bool inZone = (_m.step == 0 && _m.px >= (float)z0 && _m.px <= _m.valueA + 4.0f);
            gfx.fillRectBlend50(z0, 83, finX - z0, 18, inZone ? C_EMERALD : C_GOLD);
            if (inZone && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered((z0 + finX) / 2, 22, "LUNGE!", C_EMERALD, C_OUTLINE, 1);
            }

            // Checkered finish line + Finish Tape posts!
            for (int y = 62; y < 101; y += 6) {
                gfx.fillRect(finX - 2, y, 4, 3, C_WHITE);
                gfx.fillRect(finX - 2, y + 3, 4, 3, C_OUTLINE);
            }
            gfx.fillRect(finX - 2, 46, 4, 18, C_WHITE);
            if (_m.step == 0) {
                // Taut crimson ribbon!
                gfx.drawVLine(finX, 60, 40, C_RED_BRIGHT);
                gfx.drawVLine(finX + 1, 60, 40, C_GOLD);
            } else {
                // Snapped fluttering ribbons!
                gfx.drawLine(finX, 62, finX + 18, 56, C_RED_BRIGHT, 2);
                gfx.drawLine(finX, 96, finX + 18, 100, C_RED_BRIGHT, 2);
            }

            // Wolf sprinting in upper lane!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_RUN, _globalTime * 2.8f);
            gfx.fillEllipseShadow((int)_m.ex[0], 80, 14, 3);
            gfx.drawSpriteFeet(SPR_WOLF, wFr, (int)_m.ex[0], 80, 2, false);

            // Red sprinting & lunging in lower lane!
            AnimId rAnim = (_m.step == 1) ? ANIM_SPECIAL :
                           ((_m.step == 2) ? ANIM_HIT : ANIM_RUN);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _globalTime * 2.8f);
            gfx.fillEllipseShadow((int)_m.px, 98, 14, 3);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 98, 2, false);

            // Stadium photo-finish stopwatch top-right!
            char tBuf[12];
            snprintf(tBuf, sizeof(tBuf), "%.2fS", 8.40f + _mgTime);
            gfx.drawTextOutlined(214, 6, tBuf, C_GOLD, C_OUTLINE, 1);

            // Camera viewfinder corners on Photo Finish win!
            if (_m.step == 1) {
                gfx.drawRect(finX - 26, 52, 52, 48, C_WHITE);
                gfx.drawTextOutlined(finX - 22, 44, "PHOTO!", C_GOLD, C_OUTLINE, 1);
            }
            break;
        }

        default: break;
    }
}
