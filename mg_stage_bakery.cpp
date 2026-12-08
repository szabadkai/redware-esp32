#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//   PACK 11: SWEET BAKERY & PANTRY (IDs 92..103 -> 12 Microgames)
// =========================================================================

bool RedWareGame::initStageBakery() {
    switch (_curMg) {
        // ---- 92. MG_B_EGG_CRACK ----
        case MG_B_EGG_CRACK: {
            _cmdText       = "CRACK EGG!";
            _hintText      = "TAP AT BOWL CENTER";
            _mgDuration    = 3.9f / _speedMult;
            _m.step        = 0; // 0=swinging, 1=clean yolk, 2=shell splat
            // Start clearly away from center so player reads the swing
            _m.valueA      = randf(0.90f, 2.25f) * ((esp_random() & 1u) ? 1.0f : -1.0f);
            _m.valueB      = (2.55f + (_diffLevel - 1) * 0.42f) * (0.82f + 0.18f * _speedMult);
            _m.valueC      = 21.0f - (_diffLevel - 1) * 2.5f; // center hit tolerance px
            _m.ex[0]       = (float)CANVAS_CX + sinf(_m.valueA) * 74.0f;
            _m.ey[0]       = 28.0f;
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 93. MG_B_DOUGH_KNEAD ----
        case MG_B_DOUGH_KNEAD: {
            _cmdText       = "KNEAD DOUGH!";
            _hintText      = "MASH RAPIDLY!";
            _mgDuration    = 4.0f / (0.76f + 0.24f * _speedMult);
            _m.targetCount = 8 + (_diffLevel - 1) * 2; // 8, 10, 12 mashes
            _m.count       = 0;
            _m.valueA      = 0.0f; // smooth loaf rise 0..1
            _m.actionTimer = 0.0f; // squish timer
            return true;
        }

        // ---- 94. MG_B_BERRY_SORT ----
        case MG_B_BERRY_SORT: {
            _cmdText       = "PICK RIPE!";
            _hintText      = "TAP RED! SKIP PURPLE!";
            _m.targetCount = (_diffLevel == 1) ? 2 : 3; // ripe red berries to collect
            int rottenCnt  = (_diffLevel == 3) ? 3 : 2;
            int total      = _m.targetCount + rottenCnt; // 4, 5, or 6 (<= 8)
            _m.step        = total;
            _m.count       = 0;

            for (int i = 0; i < total; ++i) {
                _m.eType[i]  = (i < _m.targetCount) ? 1u : 0u; // 1=ripe red, 0=rotten purple
                _m.eAlive[i] = true;
            }
            // Fisher-Yates shuffle berry order
            for (int i = total - 1; i > 0; --i) {
                int j = (int)(esp_random() % (uint32_t)(i + 1));
                uint8_t tmp  = _m.eType[i];
                _m.eType[i]  = _m.eType[j];
                _m.eType[j]  = tmp;
            }

            float spd     = (72.0f + (_diffLevel - 1) * 14.0f) * (0.80f + 0.20f * _speedMult);
            float spacing = 56.0f;
            float catchX  = 124.0f;
            _m.valueA     = spd;
            _m.valueB     = 22.0f - (_diffLevel - 1) * 2.0f; // catch half-width (22, 20, 18 < spacing/2)
            _m.valueC     = 0.0f; // belt scroll anim
            for (int i = 0; i < total; ++i) {
                _m.ex[i] = 208.0f + (float)i * spacing;
                _m.ey[i] = 66.0f;
            }
            float lastDist = (_m.ex[total - 1] - catchX) + _m.valueB + 14.0f;
            _mgDuration    = lastDist / spd + 0.65f / _speedMult;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 95. MG_B_WHISK_CREAM ----
        case MG_B_WHISK_CREAM: {
            _cmdText       = "WHIP CREAM!";
            _hintText      = "MASH TO WHIP HIGH!";
            _mgDuration    = 4.1f / (0.76f + 0.24f * _speedMult);
            _m.valueA      = 0.08f; // froth 0..1
            _m.valueB      = 0.0f;  // whisk phase
            _m.valueC      = 3.0f;  // whisk spin speed
            _m.valueD      = 1.0f / (float)(8 + (_diffLevel - 1) * 2); // gain per tap
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 96. MG_B_PIE_CRIMP ----
        case MG_B_PIE_CRIMP: {
            _cmdText       = "CRIMP PIE!";
            _hintText      = "TAP ON 3 GOLD DOTS!";
            _mgDuration    = 4.6f / (0.82f + 0.18f * _speedMult);
            _m.targetCount = 3;
            _m.count       = 0;
            float baseAng  = randf(0.0f, 6.283185f);
            for (int i = 0; i < 3; ++i) {
                _m.ex[i]     = baseAng + (float)i * 2.094395f; // 120 deg apart
                _m.eAlive[i] = true; // uncrimped
            }
            _m.valueA      = baseAng - 1.05f; // start crimper 60 deg ahead of dot 0
            _m.valueB      = (2.15f + (_diffLevel - 1) * 0.34f) * (0.82f + 0.18f * _speedMult);
            _m.valueC      = 0.35f - (_diffLevel - 1) * 0.04f; // angular tolerance rad
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 97. MG_B_MILK_CATCH ----
        case MG_B_MILK_CATCH: {
            _cmdText       = "CATCH MILK!";
            _hintText      = "TAP IN CATCH RING!";
            float spdScale = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.6f / spdScale;
            _m.targetCount = 2;
            _m.count       = 0;
            _m.step        = 0; // 0=wobbling on shelf, 1=falling arc
            _m.timerA      = 0.34f / spdScale;
            _m.valueA      = 0.0f; // arc progress t (0..1.18)
            _m.valueB      = (0.84f + (_diffLevel - 1) * 0.08f) * spdScale; // arc speed
            _m.valueC      = 0.22f - (_diffLevel - 1) * 0.02f; // half window around t=0.96
            _m.ex[0]       = 96.0f;
            _m.ey[0]       = 24.0f;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 98. MG_B_OVEN_PULL ----
        case MG_B_OVEN_PULL: {
            _cmdText       = "BAKE PIE!";
            _hintText      = "TAP WHEN GOLDEN!";
            float spdScale = 0.86f + 0.14f * _speedMult;
            _mgDuration    = 4.5f / spdScale;
            _m.valueA      = 0.0f; // bake progress 0..1
            _m.valueB      = (0.37f + (_diffLevel - 1) * 0.06f) * spdScale;
            _m.valueC      = randf(0.54f, 0.64f); // golden start
            float gw       = 0.24f - (_diffLevel - 1) * 0.035f;
            _m.valueD      = _m.valueC + gw;      // golden end -> burnt!
            _m.flagA       = false;               // oven door opened
            return true;
        }

        // ---- 99. MG_B_HONEY_DRIP ----
        case MG_B_HONEY_DRIP: {
            _cmdText       = "DRIZZLE HONEY!";
            _hintText      = "HOLD -> STOP IN GOLD";
            float spdScale = 0.78f + 0.22f * _speedMult;
            _mgDuration    = 4.4f / spdScale;
            _m.valueA      = 0.0f; // honey fill 0..1.05
            _m.valueB      = randf(0.45f, 0.60f); // sweet min
            float hw       = 0.25f - (_diffLevel - 1) * 0.03f;
            _m.valueC      = _m.valueB + hw;      // sweet max
            _m.valueD      = (0.52f + (_diffLevel - 1) * 0.08f) * spdScale;
            _m.flagA       = false; // started drizzling
            _m.flagB       = false; // input start guard
            return true;
        }

        // ---- 100. MG_B_CHERRY_TOP ----
        case MG_B_CHERRY_TOP: {
            _cmdText       = "TOP SUNDAE!";
            _hintText      = "TAP TO DROP CHERRY!";
            _mgDuration    = 3.9f / _speedMult;
            _m.step        = 0; // 0=swinging, 1=falling, 2=missed
            _m.valueA      = randf(0.85f, 2.25f) * ((esp_random() & 1u) ? 1.0f : -1.0f);
            _m.valueB      = (2.40f + (_diffLevel - 1) * 0.42f) * (0.82f + 0.18f * _speedMult);
            _m.valueC      = 19.0f - (_diffLevel - 1) * 2.5f; // drop tolerance px
            _m.ex[0]       = (float)CANVAS_CX + sinf(_m.valueA) * 80.0f;
            _m.ey[0]       = 20.0f;
            _m.evy[0]      = 0.0f;
            return true;
        }

        // ---- 101. MG_B_FLOUR_SIFT ----
        case MG_B_FLOUR_SIFT: {
            _cmdText       = "SIFT FLOUR!";
            _hintText      = "TAP 3X AT CENTER!";
            _mgDuration    = 4.7f / (0.82f + 0.18f * _speedMult);
            _m.targetCount = 3;
            _m.count       = 0;
            _m.valueA      = (esp_random() & 1u) ? 0.06f : 0.94f; // cursor 0..1
            float spd      = (1.12f + (_diffLevel - 1) * 0.22f) * (0.82f + 0.18f * _speedMult);
            _m.valueB      = (_m.valueA < 0.5f) ? spd : -spd;
            float halfW    = 0.16f - (_diffLevel - 1) * 0.02f;
            _m.valueC      = 0.50f - halfW; // zone start
            _m.valueD      = 0.50f + halfW; // zone end
            _m.flagA       = false; // already scored this center pass
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 102. MG_B_BUTTER_SLIDE ----
        case MG_B_BUTTER_SLIDE: {
            _cmdText       = "BRAKE BUTTER!";
            _hintText      = "HOLD TO STOP IN GOLD!";
            float spdScale = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.2f / spdScale;
            _m.valueA      = 0.06f; // butter normalized pos 0..1 along toast
            _m.valueB      = (0.46f + (_diffLevel - 1) * 0.08f) * spdScale; // slide vel
            float halfZ    = 0.14f - (_diffLevel - 1) * 0.02f;
            _m.valueC      = 0.56f - halfZ; // gold zone start
            _m.valueD      = 0.56f + halfZ; // gold zone end
            _m.flagA       = false; // actively braking
            _m.flagB       = false; // input start guard
            return true;
        }

        // ---- 103. MG_B_MOUSE_CHEESE ----
        case MG_B_MOUSE_CHEESE: {
            _cmdText       = "TRAP MOUSE!";
            _hintText      = "TAP UNDER BOWL!";
            _mgDuration    = 4.1f / _speedMult;
            _m.step        = 0; // 0=running, 1=cheeky feint pause, 2=final dash
            _m.ex[0]       = 24.0f;
            _m.ey[0]       = 84.0f;
            _m.evx[0]      = (84.0f + (_diffLevel - 1) * 16.0f) * (0.82f + 0.18f * _speedMult);
            _m.valueA      = 152.0f; // bowl center X
            _m.valueB      = 24.0f - (_diffLevel - 1) * 2.0f; // trap half-width px
            _m.valueC      = (_diffLevel >= 2) ? randf(74.0f, 102.0f) : -10.0f; // feint X
            _m.timerA      = (_diffLevel >= 2) ? (randf(0.24f, 0.44f) / _speedMult) : 0.0f;
            _m.flagA       = false; // bowl dropped
            return true;
        }

        default: return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCH
// =========================================================================

void RedWareGame::updateStageBakery(float dt, const InputState& in) {
    switch (_curMg) {
        // ---- 92. MG_B_EGG_CRACK ----
        case MG_B_EGG_CRACK: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                float s   = sinf(_m.valueA);
                _m.ex[0]  = (float)CANVAS_CX + s * 74.0f;
                _m.ey[0]  = 24.0f + (1.0f - s * s) * 10.0f;

                if (in.justPressed && _mgTime > 0.16f) {
                    _m.actionTimer = 0.24f;
                    float dist = fabsf(_m.ex[0] - (float)CANVAS_CX);
                    if (dist <= _m.valueC) {
                        _m.step = 1;
                        addHitstop(0.06f);
                        addShake(2.8f);
                        spawnBurst((float)CANVAS_CX, 64.0f, 22, C_GOLD, C_WHITE, 35.0f, 120.0f, true, 2);
                        resolveOutcome(true, "SUNNY YOLK!");
                        return;
                    } else {
                        _m.step = 2;
                        addShake(4.8f);
                        spawnBurst(_m.ex[0], 84.0f, 22, C_GOLD, C_CREAM, 40.0f, 130.0f, true, 2);
                        resolveOutcome(false, "SHELL SPLAT!");
                        return;
                    }
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "NO OMELET!");
            break;
        }

        // ---- 93. MG_B_DOUGH_KNEAD ----
        case MG_B_DOUGH_KNEAD: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            float goal = (float)_m.count / (float)_m.targetCount;
            _m.valueA += (goal - _m.valueA) * clampf(14.0f * dt, 0.0f, 1.0f);

            if (in.justPressed && _mgTime > 0.08f) {
                _m.count++;
                _m.actionTimer = 0.14f;
                addShake(1.8f);
                spawnBurst((float)CANVAS_CX + randf(-18.0f, 18.0f), 68.0f, 7, C_WHITE, C_CREAM, 24.0f, 82.0f, false, 1);

                if (_m.count >= _m.targetCount) {
                    _m.valueA = 1.0f;
                    addHitstop(0.07f);
                    spawnBurst((float)CANVAS_CX, 58.0f, 28, C_GOLD, C_CREAM, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "FLUFFY LOAF!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "FLAT DOUGH!");
            break;
        }

        // ---- 94. MG_B_BERRY_SORT ----
        case MG_B_BERRY_SORT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            float move = _m.valueA * dt;
            _m.valueC += move;
            const float catchX = 124.0f;

            for (int i = 0; i < _m.step; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ex[i] -= move;
                if (_m.eType[i] == 1u && _m.ex[i] < catchX - _m.valueB - 10.0f) {
                    resolveOutcome(false, "MISSED RIPE!");
                    return;
                }
            }

            if (in.justPressed && _mgTime > 0.12f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.18f;
                int hitIdx = -1;
                float bestD = 999.0f;
                for (int i = 0; i < _m.step; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float d = fabsf(_m.ex[i] - catchX);
                    if (d <= _m.valueB && d < bestD) {
                        bestD  = d;
                        hitIdx = i;
                    }
                }

                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    if (_m.eType[hitIdx] == 1u) {
                        _m.count++;
                        addShake(2.4f);
                        spawnBurst(catchX, 68.0f, 16, C_RED_BRIGHT, C_GOLD, 32.0f, 105.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.06f);
                            resolveOutcome(true, "SWEET BERRIES!");
                            return;
                        }
                    } else {
                        addShake(4.8f);
                        spawnBurst(catchX, 68.0f, 22, C_VIOLET, C_GRASS, 35.0f, 120.0f, true, 2);
                        resolveOutcome(false, "ROTTEN YUCK!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.18f / _speedMult;
                    addShake(1.2f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "EMPTY BASKET!");
            break;
        }

        // ---- 95. MG_B_WHISK_CREAM ----
        case MG_B_WHISK_CREAM: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            _m.valueC += (2.5f - _m.valueC) * clampf(4.5f * dt, 0.0f, 1.0f);
            _m.valueB += _m.valueC * dt;
            _m.valueA  = clampf(_m.valueA - 0.028f * dt, 0.04f, 1.0f);

            if (in.justPressed && _mgTime > 0.08f) {
                _m.actionTimer = 0.14f;
                _m.valueA     += _m.valueD;
                _m.valueC      = 24.0f;
                addShake(1.8f);
                spawnBurst((float)CANVAS_CX + randf(-22.0f, 22.0f), 62.0f - _m.valueA * 18.0f,
                           6, C_WHITE, C_CREAM, 26.0f, 92.0f, true, 1);

                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.07f);
                    spawnBurst((float)CANVAS_CX, 44.0f, 28, C_WHITE, C_GOLD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "STIFF PEAKS!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO RUNNY!");
            break;
        }

        // ---- 96. MG_B_PIE_CRIMP ----
        case MG_B_PIE_CRIMP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueA += _m.valueB * dt;

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.18f;
                int hitIdx = -1;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float diff = fmodf(_m.valueA - _m.ex[i] + 9.424778f, 6.283185f) - 3.141593f;
                    if (fabsf(diff) <= _m.valueC) {
                        hitIdx = i;
                        break;
                    }
                }

                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.count++;
                    float px = (float)CANVAS_CX + cosf(_m.ex[hitIdx]) * 31.0f;
                    float py = 58.0f + sinf(_m.ex[hitIdx]) * 27.0f;
                    addShake(2.6f);
                    spawnBurst(px, py, 16, C_GOLD, C_CREAM, 30.0f, 105.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.06f);
                        resolveOutcome(true, "CRISPY CRUST!");
                        return;
                    }
                    addHitstop(0.03f);
                } else {
                    _m.cooldown = (0.26f + (_diffLevel - 1) * 0.03f) / _speedMult;
                    addShake(1.6f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "SOGGY RIM!");
            break;
        }

        // ---- 97. MG_B_MILK_CATCH ----
        case MG_B_MILK_CATCH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.valueA = 0.0f;
                    addShake(1.8f);
                }
            } else {
                _m.valueA += _m.valueB * dt;
                float t    = _m.valueA;
                _m.ex[0]   = 104.0f + t * 68.0f;
                _m.ey[0]   = 24.0f + 46.0f * t * t;

                bool inCatch = (t >= 0.96f - _m.valueC && t <= 0.96f + _m.valueC);

                if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                    _m.actionTimer = 0.20f;
                    if (inCatch) {
                        _m.count++;
                        addShake(2.8f);
                        spawnBurst(172.0f, 68.0f, 18, C_WHITE, C_SKY, 35.0f, 115.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.06f);
                            resolveOutcome(true, "FRESH MILK!");
                            return;
                        }
                        // Second bottle tips off the dairy shelf!
                        _m.step   = 0;
                        _m.timerA = 0.28f / _speedMult;
                        _m.valueA = 0.0f;
                        _m.ex[0]  = 96.0f;
                        _m.ey[0]  = 24.0f;
                        addHitstop(0.04f);
                        return;
                    } else {
                        _m.cooldown = 0.34f / _speedMult;
                        addShake(1.6f);
                    }
                }

                if (t > 1.19f || _m.ey[0] > 91.0f) {
                    spawnBurst(_m.ex[0], 90.0f, 24, C_WHITE, C_CYAN, 40.0f, 130.0f, true, 2);
                    resolveOutcome(false, "SPILLED MILK!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "NO MILK!");
            break;
        }

        // ---- 98. MG_B_OVEN_PULL ----
        case MG_B_OVEN_PULL: {
            _m.valueA += _m.valueB * dt;

            bool isGolden = (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD);
            if (isGolden && (esp_random() % 4) == 0) {
                spawnBurst(134.0f + randf(-22.0f, 22.0f), 50.0f, 1, C_GOLD, C_WHITE, 12.0f, 36.0f, false, 1);
            }

            if (in.justPressed && _mgTime > 0.20f) {
                _m.flagA = true;
                if (isGolden) {
                    addHitstop(0.07f);
                    addShake(2.8f);
                    spawnBurst((float)CANVAS_CX, 56.0f, 26, C_GOLD, C_EMERALD, 40.0f, 130.0f, true, 2);
                    resolveOutcome(true, "GOLDEN PIE!");
                } else if (_m.valueA < _m.valueC) {
                    spawnBurst((float)CANVAS_CX, 58.0f, 14, C_CREAM, C_WHITE, 25.0f, 80.0f, true, 1);
                    resolveOutcome(false, "STILL RAW!");
                } else {
                    spawnBurst((float)CANVAS_CX, 54.0f, 22, C_STONE_DK, C_ORANGE, 35.0f, 115.0f, false, 2);
                    resolveOutcome(false, "BURNT CRISP!");
                }
                return;
            }

            if (_m.valueA > _m.valueD + 0.04f) {
                _m.flagA = true;
                spawnBurst((float)CANVAS_CX, 48.0f, 28, C_STONE_DK, C_RED_BRIGHT, 40.0f, 135.0f, false, 2);
                resolveOutcome(false, "BURNT PIE!");
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "COLD OVEN!");
            break;
        }

        // ---- 99. MG_B_HONEY_DRIP ----
        case MG_B_HONEY_DRIP: {
            if (!in.down || _mgTime > 0.18f) _m.flagB = true;

            if (in.down && (_m.flagB || in.justPressed)) {
                _m.flagA   = true;
                _m.valueA += _m.valueD * dt;
                if ((esp_random() % 2) == 0) {
                    spawnBurst((float)CANVAS_CX + randf(-8.0f, 8.0f), 66.0f, 1, C_GOLD, C_AMBER, 10.0f, 34.0f, false, 1);
                }
                if (_m.valueA >= 1.02f) {
                    spawnBurst((float)CANVAS_CX, 74.0f, 26, C_GOLD, C_AMBER, 42.0f, 130.0f, true, 2);
                    resolveOutcome(false, "STICKY FLOOD!");
                    return;
                }
            } else if (_m.flagA && !in.down) {
                if (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC) {
                    addHitstop(0.06f);
                    spawnBurst((float)CANVAS_CX, 68.0f, 24, C_GOLD, C_EMERALD, 38.0f, 125.0f, true, 2);
                    resolveOutcome(true, "SWEET GOLD!");
                } else if (_m.valueA < _m.valueB) {
                    resolveOutcome(false, "TOO DRY!");
                } else {
                    resolveOutcome(false, "TOO STICKY!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "DRY WAFFLE!");
            break;
        }

        // ---- 100. MG_B_CHERRY_TOP ----
        case MG_B_CHERRY_TOP: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.ex[0]   = (float)CANVAS_CX + sinf(_m.valueA) * 80.0f;
                _m.ey[0]   = 20.0f;
                if (in.justPressed && _mgTime > 0.16f) {
                    _m.step   = 1;
                    _m.evy[0] = 30.0f;
                }
            } else if (_m.step == 1) {
                _m.evy[0] += 580.0f * dt;
                _m.ey[0]  += _m.evy[0] * dt;
                if (_m.ey[0] >= 48.0f) {
                    if (fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueC) {
                        _m.ey[0] = 48.0f;
                        addHitstop(0.07f);
                        addShake(2.6f);
                        spawnBurst(_m.ex[0], 48.0f, 24, C_PINK, C_GOLD, 38.0f, 125.0f, true, 2);
                        resolveOutcome(true, "CHERRY TOP!");
                        return;
                    } else {
                        _m.step = 2;
                        spawnBurst(_m.ex[0], 60.0f, 16, C_RED_BRIGHT, C_CREAM, 35.0f, 110.0f, true, 2);
                        resolveOutcome(false, "SLIPPED OFF!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "MELTED!!");
            break;
        }

        // ---- 101. MG_B_FLOUR_SIFT ----
        case MG_B_FLOUR_SIFT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueA += _m.valueB * dt;
            if (_m.valueA >= 1.0f) { _m.valueA = 1.0f; _m.valueB = -fabsf(_m.valueB); }
            if (_m.valueA <= 0.0f) { _m.valueA = 0.0f; _m.valueB =  fabsf(_m.valueB); }

            // Allow next score once cursor leaves the center band
            if (_m.valueA < _m.valueC - 0.05f || _m.valueA > _m.valueD + 0.05f) {
                _m.flagA = false;
            }

            bool inCenter = (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD);

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                if (inCenter && !_m.flagA) {
                    _m.flagA       = true;
                    _m.count++;
                    _m.actionTimer = 0.22f;
                    addShake(2.2f);
                    spawnBurst((float)CANVAS_CX, 54.0f, 16, C_WHITE, C_CREAM, 28.0f, 95.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.06f);
                        resolveOutcome(true, "SNOWY CAKE!");
                        return;
                    }
                    addHitstop(0.03f);
                } else {
                    _m.cooldown = 0.28f / _speedMult;
                    addShake(1.6f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "LUMPY CAKE!");
            break;
        }

        // ---- 102. MG_B_BUTTER_SLIDE ----
        case MG_B_BUTTER_SLIDE: {
            if (!in.down || _mgTime > 0.14f) _m.flagB = true;

            bool braking   = (in.down && (_m.flagB || in.justPressed));
            _m.flagA       = braking;
            float spdScale = 0.80f + 0.20f * _speedMult;

            if (braking) {
                float brake = (1.18f + (_diffLevel - 1) * 0.14f) * spdScale;
                _m.valueB  -= brake * dt;
                if (_m.valueB < 0.0f) _m.valueB = 0.0f;
            } else {
                _m.valueB += 0.24f * spdScale * dt;
            }

            _m.valueA += _m.valueB * dt;

            if (_m.valueB > 0.08f && (esp_random() % 3) == 0) {
                float bx = 34.0f + _m.valueA * 200.0f;
                float by = 34.0f + _m.valueA * 48.0f;
                spawnBurst(bx, by, 1, C_GOLD, C_CREAM, 10.0f, 32.0f, false, 1);
            }

            if (_m.valueB <= 0.001f && braking) {
                if (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD) {
                    addHitstop(0.06f);
                    float bx = 34.0f + _m.valueA * 200.0f;
                    float by = 34.0f + _m.valueA * 48.0f;
                    spawnBurst(bx, by, 24, C_GOLD, C_EMERALD, 38.0f, 125.0f, true, 2);
                    resolveOutcome(true, "MELTY GOLD!");
                    return;
                } else if (_m.valueA > _m.valueD) {
                    resolveOutcome(false, "OVERSHOT!!");
                    return;
                }
            }

            if (_m.valueA >= 0.96f) {
                spawnBurst(236.0f, 84.0f, 20, C_GOLD, C_AMBER, 35.0f, 115.0f, true, 2);
                resolveOutcome(false, "SLID OFF!!");
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "COLD TOAST!");
            break;
        }

        // ---- 103. MG_B_MOUSE_CHEESE ----
        case MG_B_MOUSE_CHEESE: {
            if (!_m.flagA) {
                if (_m.step == 0) {
                    _m.ex[0] += _m.evx[0] * dt;
                    if (_m.valueC > 0.0f && _m.ex[0] >= _m.valueC) {
                        _m.step = 1; // cheeky pause before dash!
                    }
                } else if (_m.step == 1) {
                    _m.timerA -= dt;
                    if (_m.timerA <= 0.0f) {
                        _m.step    = 2;
                        _m.evx[0] *= 1.10f;
                    }
                } else {
                    _m.ex[0] += _m.evx[0] * dt;
                }

                if (in.justPressed && _mgTime > 0.16f) {
                    _m.flagA = true;
                    addShake(3.6f);
                    if (fabsf(_m.ex[0] - _m.valueA) <= _m.valueB) {
                        addHitstop(0.07f);
                        spawnBurst(_m.valueA, 78.0f, 22, C_EMERALD, C_GOLD, 38.0f, 125.0f, true, 2);
                        resolveOutcome(true, "CAUGHT IT!");
                    } else {
                        spawnBurst(_m.valueA, 86.0f, 14, C_WHITE, C_STONE, 25.0f, 85.0f, true, 1);
                        resolveOutcome(false, (_m.ex[0] < _m.valueA) ? "TOO EARLY!" : "TOO LATE!");
                    }
                    return;
                }

                if (_m.ex[0] >= 212.0f) {
                    spawnBurst(222.0f, 82.0f, 18, C_GOLD, C_AMBER, 30.0f, 100.0f, true, 2);
                    resolveOutcome(false, "CHEESE GONE!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "SNEAKY ONE!");
            break;
        }

        default: break;
    }
}

// =========================================================================
//                             RENDER DISPATCH
// =========================================================================

void RedWareGame::renderStageBakery(GfxCanvas& gfx) {
    switch (_curMg) {
        // ---- 92. MG_B_EGG_CRACK ----
        case MG_B_EGG_CRACK: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Grandma left, Red right watching the mixing bowl!
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,     (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 36,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 232, 94, 2, true);

            // Ceramic striped mixing bowl at center (y=60..92)
            gfx.fillRoundedRect(102, 62, 64, 30, C_SKY);
            gfx.fillRect(102, 72, 64, 5, C_WHITE);
            gfx.fillRect(102, 80, 64, 3, C_GOLD);
            gfx.drawRect(102, 62, 64, 30, C_OUTLINE);
            // Bowl interior rim
            gfx.fillRoundedRect(98, 57, 72, 8, C_CREAM);
            gfx.drawRect(98, 57, 72, 8, C_OUTLINE);

            // Target crack zone highlight at bowl center
            bool aligned = (_m.step == 0 && fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueC);
            if (_m.step == 0) {
                int hw = (int)_m.valueC;
                gfx.fillRect(CANVAS_CX - hw, 58, hw * 2, 5, aligned ? C_EMERALD : C_GOLD);
                gfx.drawVLine(CANVAS_CX, 52, 12, C_WHITE);
                if (aligned) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 44, "CRACK!", C_EMERALD, C_OUTLINE, 1);
                }

                // Pendulum guide arm + swinging speckled egg
                int ex = (int)_m.ex[0], ey = (int)_m.ey[0];
                gfx.drawLine(CANVAS_CX, 0, ex, ey - 8, C_WOOD, 1);
                gfx.drawDottedLine(ex, ey + 10, ex, 58, aligned ? C_EMERALD : C_CREAM, 4);
                gfx.fillCircle(ex, ey + 1, 9, C_CREAM);
                gfx.fillCircle(ex, ey - 4, 7, C_CREAM);
                gfx.fillCircle(ex - 3, ey - 2, 2, C_WHITE);
                gfx.putPixel(ex + 3, ey + 2, C_AMBER);
                gfx.putPixel(ex - 2, ey + 4, C_AMBER);
                gfx.drawCircle(ex, ey, 9, C_WOOD_DARK);
            } else if (_m.step == 1) {
                // Clean cracked shells + glossy golden yolk dropping into bowl!
                gfx.fillCircle(CANVAS_CX - 14, 38, 8, C_CREAM);
                gfx.drawCircle(CANVAS_CX - 14, 38, 8, C_WOOD_DARK);
                gfx.fillCircle(CANVAS_CX + 14, 38, 8, C_CREAM);
                gfx.drawCircle(CANVAS_CX + 14, 38, 8, C_WOOD_DARK);
                gfx.fillCircle(CANVAS_CX, 55, 10, C_WHITE);
                gfx.fillCircle(CANVAS_CX, 55, 6, C_GOLD);
                gfx.fillCircle(CANVAS_CX - 2, 53, 2, C_WHITE);
            } else {
                // Messy yolk splat + shell shards where it missed!
                int sx = (int)_m.ex[0];
                gfx.fillRoundedRect(sx - 16, 82, 32, 9, C_WHITE);
                gfx.fillCircle(sx, 85, 6, C_GOLD);
                gfx.fillTriangle(sx - 10, 80, sx - 4, 74, sx, 82, C_CREAM);
                gfx.fillTriangle(sx + 4, 75, sx + 12, 81, sx + 6, 83, C_CREAM);
            }
            break;
        }

        // ---- 93. MG_B_DOUGH_KNEAD ----
        case MG_B_DOUGH_KNEAD: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red & Grandma cheering around the kneading board
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,     (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.2f);
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 36,  94, 2, false);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 234, 94, 2, true);

            // Flour-dusted wooden kneading board
            gfx.fillRoundedRect(64, 78, 140, 14, C_WOOD);
            gfx.drawRect(64, 78, 140, 14, C_WOOD_DARK);
            gfx.fillRoundedRect(76, 80, 116, 6, C_WHITE); // flour dust

            // Rising puffy dough mound -> fluffy scored golden loaf!
            float p     = clampf(_m.valueA, 0.0f, 1.0f);
            bool squish = (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING);
            int halfW   = 26 + (int)(p * 24.0f) + (squish ? 8 : 0);
            int loafH   = 18 + (int)(p * 26.0f) - (squish ? 6 : 0);
            int topY    = 82 - loafH;
            uint16_t doughCol = (p >= 0.85f) ? C_GOLD : ((p >= 0.45f) ? C_CREAM : rgb565BE(238, 224, 186));
            uint16_t rimCol   = (p >= 0.85f) ? C_AMBER : C_WOOD;

            gfx.fillRoundedRect(CANVAS_CX - halfW, topY, halfW * 2, loafH, doughCol);
            gfx.fillCircle(CANVAS_CX - halfW / 2, topY + loafH / 2, loafH / 2, doughCol);
            gfx.fillCircle(CANVAS_CX + halfW / 2, topY + loafH / 2, loafH / 2, doughCol);
            gfx.fillRect(CANVAS_CX - halfW + 6, topY + 3, halfW * 2 - 12, 4, C_WHITE); // glossy highlight
            gfx.drawRect(CANVAS_CX - halfW, topY, halfW * 2, loafH, rimCol);

            // Diagonal artisan loaf score marks once rising!
            if (p >= 0.55f) {
                for (int sx = -18; sx <= 18; sx += 18) {
                    gfx.drawLine(CANVAS_CX + sx - 5, topY + 5, CANVAS_CX + sx + 5, topY + 13, C_AMBER, 2);
                }
            }

            // Kneading oven-mitt hands pressing on tap!
            int handY = squish ? (topY - 2) : (topY - 14);
            if (handY < 14) handY = 14;
            gfx.fillRoundedRect(CANVAS_CX - 22, handY, 14, 11, C_CRIMSON);
            gfx.fillRoundedRect(CANVAS_CX + 8,  handY, 14, 11, C_CRIMSON);
            gfx.drawRect(CANVAS_CX - 22, handY, 14, 11, C_OUTLINE);
            gfx.drawRect(CANVAS_CX + 8,  handY, 14, 11, C_OUTLINE);

            // Progress meter top-center
            MgScenes::drawMeterBar(gfx, 78, 12, 112, 10, p, (p >= 0.85f) ? C_EMERALD : C_GOLD);
            break;
        }

        // ---- 94. MG_B_BERRY_SORT ----
        case MG_B_BERRY_SORT: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Conveyor belt structure (y=68..84)
            gfx.fillRoundedRect(12, 70, 244, 14, C_STONE_DK);
            gfx.drawRect(12, 70, 244, 14, C_OUTLINE);
            int slatOff = ((int)_m.valueC) % 16;
            for (int x = 18; x < 252; x += 16) {
                int sx = x - slatOff;
                if (sx >= 16 && sx <= 250) gfx.drawVLine(sx, 71, 12, C_STONE);
            }
            for (int rx = 24; rx <= 244; rx += 44) {
                gfx.fillCircle(rx, 77, 4, C_AMBER);
                gfx.drawCircle(rx, 77, 4, C_OUTLINE);
            }

            // Catch zone box centered at x=124
            const int catchX = 124;
            int hw = (int)_m.valueB;
            bool ripeInZone   = false;
            bool rottenInZone = false;
            for (int i = 0; i < _m.step; ++i) {
                if (!_m.eAlive[i]) continue;
                if (fabsf(_m.ex[i] - (float)catchX) <= _m.valueB) {
                    if (_m.eType[i] == 1u) ripeInZone = true;
                    else                   rottenInZone = true;
                }
            }
            uint16_t zoneCol = ripeInZone ? C_EMERALD : (rottenInZone ? C_VIOLET : C_GOLD);
            gfx.fillRectBlend50(catchX - hw, 48, hw * 2, 24, zoneCol);
            gfx.drawRect(catchX - hw, 48, hw * 2, 24, zoneCol);
            if (ripeInZone && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(catchX, 34, "TAP!", C_EMERALD, C_OUTLINE, 1);
            } else if (rottenInZone && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(catchX, 34, "SKIP!", C_VIOLET, C_OUTLINE, 1);
            }

            // Red's wicker basket catching underneath!
            int bOff = (_m.actionTimer > 0.0f) ? -4 : 0;
            gfx.fillRoundedRect(catchX - 18, 84 + bOff, 36, 16, C_AMBER);
            gfx.drawRect(catchX - 18, 84 + bOff, 36, 16, C_WOOD_DARK);
            for (int gx = catchX - 12; gx <= catchX + 12; gx += 6) {
                gfx.drawVLine(gx, 85 + bOff, 14, C_WOOD_DARK);
            }
            // Collected ripe berries peeking out of basket
            for (int c = 0; c < _m.count; ++c) {
                gfx.fillCircle(catchX - 8 + c * 8, 84 + bOff, 4, C_RED_BRIGHT);
                gfx.putPixel(catchX - 9 + c * 8, 83 + bOff, C_WHITE);
            }

            // Red standing left of basket
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 46, 94, 2, false);

            // Berries riding conveyor belt!
            for (int i = 0; i < _m.step; ++i) {
                if (!_m.eAlive[i]) continue;
                int bx = (int)_m.ex[i], by = (int)_m.ey[i];
                if (bx < -16 || bx > CANVAS_W + 16) continue;
                if (_m.eType[i] == 1u) {
                    // Lush bright ripe red strawberry!
                    gfx.fillCircle(bx, by - 4, 8, C_RED_BRIGHT);
                    gfx.fillTriangle(bx - 7, by - 2, bx + 7, by - 2, bx, by + 6, C_CRIMSON);
                    gfx.drawCircle(bx, by - 4, 8, C_OUTLINE);
                    gfx.fillCircle(bx - 3, by - 6, 2, C_WHITE); // glossy shine
                    gfx.fillTriangle(bx - 5, by - 12, bx + 5, by - 12, bx, by - 8, C_EMERALD); // leaf crown
                } else {
                    // Lumpy rotten purple berry with stink lines & X-eyes!
                    gfx.fillCircle(bx, by - 3, 8, rgb565BE(118, 36, 146));
                    gfx.fillCircle(bx - 4, by - 1, 5, C_VIOLET);
                    gfx.drawCircle(bx, by - 3, 8, C_OUTLINE);
                    gfx.putPixel(bx - 3, by - 4, C_GRASS_HI);
                    gfx.putPixel(bx + 2, by - 4, C_GRASS_HI);
                    gfx.drawHLine(bx - 3, by, 6, C_OUTLINE);
                    // Wavy green stink curl above
                    int sw = ((int)(_mgTime * 10.0f) & 1) ? 1 : -1;
                    gfx.drawLine(bx - 2, by - 13, bx + sw, by - 20, C_GRASS_HI, 1);
                    gfx.drawLine(bx + 3, by - 13, bx + 3 - sw, by - 19, C_GRASS_HI, 1);
                }
            }

            // Collected counter top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/%d", _m.count, _m.targetCount);
            gfx.drawTextOutlined(226, 6, buf, C_RED_BRIGHT, C_OUTLINE, 1);
            break;
        }

        // ---- 95. MG_B_WHISK_CREAM ----
        case MG_B_WHISK_CREAM: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red cheering left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 42, 94, 2, false);

            // Frothy whipped cream rising out of the copper bowl!
            float f    = clampf(_m.valueA, 0.0f, 1.0f);
            int peakY  = 66 - (int)(f * 36.0f);
            int spread = 24 + (int)(f * 14.0f);
            gfx.fillCircle(CANVAS_CX, peakY + 14, spread / 2 + 8, C_WHITE);
            gfx.fillCircle(CANVAS_CX - 14, peakY + 18, 12, C_CREAM);
            gfx.fillCircle(CANVAS_CX + 14, peakY + 18, 12, C_CREAM);
            // Frothy stiff peak tip!
            if (f > 0.25f) {
                int sway = (int)(sinf(_m.valueB) * 4.0f);
                gfx.fillTriangle(CANVAS_CX - 14, peakY + 12, CANVAS_CX + sway, peakY - 4, CANVAS_CX + 14, peakY + 12, C_WHITE);
                gfx.drawLine(CANVAS_CX - 8, peakY + 6, CANVAS_CX + sway, peakY - 4, C_CREAM, 1);
            }
            if (_outcome == Outcome::WON) {
                gfx.fillCircle(CANVAS_CX, peakY - 6, 5, C_RED_BRIGHT); // celebratory cherry!
                gfx.drawCircle(CANVAS_CX, peakY - 6, 5, C_OUTLINE);
            }

            // Wire balloon whisk whipping side-to-side!
            int wx = CANVAS_CX + (int)(sinf(_m.valueB) * 20.0f);
            int wy = peakY + 6;
            gfx.drawLine(wx, wy - 26, wx, wy + 8, C_WOOD, 4);
            gfx.drawLine(wx, wy - 26, wx, wy - 8, C_AMBER, 1);
            gfx.drawCircle(wx, wy + 8, 9, C_STONE);
            gfx.drawCircle(wx, wy + 8, 5, C_WHITE);

            // Hammered copper bowl front (x=92..176, y=62..94)
            gfx.fillRoundedRect(92, 62, 84, 32, C_ORANGE);
            gfx.fillRect(96, 65, 76, 6, C_GOLD);     // copper rim shine
            gfx.fillRect(102, 72, 10, 16, C_CREAM);  // vertical metallic gleam
            gfx.drawRect(92, 62, 84, 32, C_WOOD_DARK);
            gfx.fillRoundedRect(88, 59, 92, 6, C_AMBER);
            gfx.drawRect(88, 59, 92, 6, C_OUTLINE);

            // Vertical Whip-Peak Gauge on right (x=214..230, y=18..88)
            int gx = 214, gy = 18, gh = 70;
            gfx.fillRect(gx, gy, 16, gh, C_OUTLINE);
            int fh = (int)(f * (float)(gh - 4));
            if (fh > 0) gfx.fillRect(gx + 3, gy + gh - 2 - fh, 10, fh, (f >= 0.85f) ? C_EMERALD : C_WHITE);
            gfx.drawHLine(gx + 2, gy + 8, 12, C_GOLD); // target top line
            gfx.drawRect(gx, gy, 16, gh, C_WHITE);
            break;
        }

        // ---- 96. MG_B_PIE_CRIMP ----
        case MG_B_PIE_CRIMP: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Parchment baking sheet under pie
            gfx.fillRoundedRect(74, 18, 120, 80, C_CREAM);
            gfx.drawRect(74, 18, 120, 80, C_WOOD);

            // Big overhead golden berry pie at (134, 58)
            const int pcx = CANVAS_CX, pcy = 58;
            gfx.fillCircle(pcx, pcy, 36, C_AMBER);
            gfx.drawCircle(pcx, pcy, 36, C_WOOD_DARK);
            gfx.fillCircle(pcx, pcy, 27, C_CRIMSON);
            // Golden lattice pastry strips across berry filling!
            for (int off = -14; off <= 14; off += 14) {
                gfx.fillRect(pcx - 22, pcy + off - 2, 44, 4, C_GOLD);
                gfx.fillRect(pcx + off - 2, pcy - 22, 4, 44, C_GOLD);
            }
            gfx.drawCircle(pcx, pcy, 27, C_WOOD_DARK);

            // 3 pie rim crimp dots!
            bool anyAligned = false;
            for (int i = 0; i < 3; ++i) {
                int dx = pcx + (int)(cosf(_m.ex[i]) * 31.0f);
                int dy = pcy + (int)(sinf(_m.ex[i]) * 27.0f);
                if (_m.eAlive[i]) {
                    float diff = fmodf(_m.valueA - _m.ex[i] + 9.424778f, 6.283185f) - 3.141593f;
                    bool hot   = (fabsf(diff) <= _m.valueC);
                    if (hot) anyAligned = true;
                    gfx.fillCircle(dx, dy, hot ? 7 : 6, hot ? C_EMERALD : C_GOLD);
                    gfx.drawCircle(dx, dy, hot ? 7 : 6, C_WHITE);
                    gfx.fillCircle(dx, dy, 2, C_WHITE);
                } else {
                    // Decorative fluted crimp pinch!
                    gfx.fillCircle(dx, dy, 6, C_CREAM);
                    gfx.drawCircle(dx, dy, 6, C_WOOD_DARK);
                    gfx.drawLine(dx - 3, dy - 3, dx + 3, dy + 3, C_AMBER, 2);
                }
            }

            // Sweeping pastry crimper wheel along the rim!
            int cx = pcx + (int)(cosf(_m.valueA) * 31.0f);
            int cy = pcy + (int)(sinf(_m.valueA) * 27.0f);
            int hx = pcx + (int)(cosf(_m.valueA) * 48.0f);
            int hy = pcy + (int)(sinf(_m.valueA) * 42.0f);
            gfx.drawLine(cx, cy, hx, hy, C_WOOD_DARK, 4);
            gfx.drawLine(cx, cy, hx, hy, C_CRIMSON, 2);
            gfx.fillCircle(cx, cy, (_m.actionTimer > 0.0f) ? 6 : 4, anyAligned ? C_EMERALD : C_WHITE);
            gfx.drawCircle(cx, cy, 5, C_OUTLINE);

            // Progress top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/3", _m.count);
            gfx.drawTextOutlined(230, 6, buf, C_GOLD, C_OUTLINE, 1);
            break;
        }

        // ---- 97. MG_B_MILK_CATCH ----
        case MG_B_MILK_CATCH: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // High wooden dairy shelf upper-left!
            gfx.fillRect(16, 32, 92, 7, C_WOOD);
            gfx.drawRect(16, 32, 92, 7, C_WOOD_DARK);
            gfx.fillTriangle(24, 39, 36, 39, 24, 52, C_WOOD_DARK);
            gfx.fillTriangle(92, 39, 104, 39, 104, 52, C_WOOD_DARK);

            // Waiting 2nd milk bottle sitting on shelf if count==0
            if (_m.count == 0) {
                gfx.fillRoundedRect(46, 12, 12, 20, C_WHITE);
                gfx.fillRect(46, 19, 12, 5, C_SKY);
                gfx.fillRect(48, 8, 8, 4, C_CRIMSON);
                gfx.drawRect(46, 12, 12, 20, C_OUTLINE);
            }

            // Red waiting right with milk crate & catch ring!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL :
                                               (_m.actionTimer > 0.0f ? ANIM_ATTACK : ANIM_IDLE), _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 224, 94, 2, true);

            // Wooden milk crate at (172, 78)
            int crateY = 76 + ((_m.actionTimer > 0.0f) ? -4 : 0);
            gfx.fillRoundedRect(152, crateY, 40, 18, C_WOOD);
            gfx.drawRect(152, crateY, 40, 18, C_WOOD_DARK);
            gfx.drawHLine(154, crateY + 6, 36, C_AMBER);
            for (int c = 0; c < _m.count; ++c) {
                int mx = 162 + c * 16;
                gfx.fillRoundedRect(mx - 4, crateY - 8, 8, 12, C_WHITE);
                gfx.fillRect(mx - 3, crateY - 11, 6, 3, C_CRIMSON);
                gfx.drawRect(mx - 4, crateY - 8, 8, 12, C_OUTLINE);
            }

            // Catch ring zone at (172, 68)
            bool inCatch = (_m.step == 1 && _m.valueA >= 0.96f - _m.valueC && _m.valueA <= 0.96f + _m.valueC);
            if (_outcome == Outcome::PENDING) {
                gfx.drawRingThick(172, 68, 18, inCatch ? 3 : 1, inCatch ? C_EMERALD : C_GOLD);
                if (inCatch) gfx.drawTextOutlinedCentered(172, 40, "CATCH!", C_EMERALD, C_OUTLINE, 1);
            }

            // Active wobbling / tumbling glass milk bottle!
            if (_outcome != Outcome::WON) {
                int wob = (_m.step == 0) ? ((((int)(_mgTime * 28.0f)) & 1) ? 2 : -2) : 0;
                int bx  = (int)_m.ex[0] + wob;
                int by  = (int)_m.ey[0];
                gfx.fillRoundedRect(bx - 6, by - 10, 12, 20, C_WHITE);
                gfx.fillRect(bx - 6, by - 3, 12, 5, C_SKY);
                gfx.fillRect(bx - 4, by - 14, 8, 4, C_CRIMSON);
                gfx.drawRect(bx - 6, by - 10, 12, 20, C_OUTLINE);
                gfx.drawVLine(bx - 3, by - 8, 14, C_CREAM);
            }

            // Counter pips top-right
            for (int i = 0; i < 2; ++i) {
                gfx.fillCircle(224 + i * 16, 12, 5, (i < _m.count) ? C_CYAN : C_STONE_DK);
                gfx.drawCircle(224 + i * 16, 12, 5, C_WHITE);
            }
            break;
        }

        // ---- 98. MG_B_OVEN_PULL ----
        case MG_B_OVEN_PULL: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red wearing oven mitts on left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 36, 94, 2, false);

            // Brick & iron bakery oven body (x=72..196, y=14..94)
            gfx.fillRoundedRect(72, 14, 124, 80, C_BRICK);
            gfx.drawRect(72, 14, 124, 80, C_OUTLINE);
            // Iron door frame & handle
            gfx.fillRect(82, 22, 104, 62, C_STONE_DK);
            gfx.fillRect(98, 25, 72, 4, C_GOLD); // brass oven handle

            // Glowing oven window interior!
            bool isGolden = (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD);
            bool isBurnt  = (_m.valueA > _m.valueD);
            uint16_t glowCol = isBurnt ? rgb565BE(46, 20, 22) :
                               (isGolden ? rgb565BE(196, 114, 34) : rgb565BE(132, 62, 28));
            gfx.fillRect(88, 32, 92, 46, glowCol);
            gfx.drawRect(88, 32, 92, 46, C_STONE);

            // Heating elements glowing along oven floor
            for (int x = 94; x <= 174; x += 16) {
                gfx.fillRect(x, 73, 10, 3, isBurnt ? C_RED_BRIGHT : C_ORANGE);
            }

            // Pie baking inside (raw cream -> golden amber -> burnt charcoal!)
            uint16_t crustCol = isBurnt ? C_NIGHT : (isGolden ? C_GOLD : C_CREAM);
            uint16_t fillCol  = isBurnt ? C_STONE_DK : (isGolden ? C_CRIMSON : C_PINK);
            int pieY = (_outcome == Outcome::WON) ? 58 : 62;
            gfx.fillRoundedRect(108, pieY, 52, 11, C_STONE); // pie tin
            gfx.fillRoundedRect(104, pieY - 6, 60, 9, crustCol);
            gfx.fillRect(112, pieY - 7, 44, 4, fillCol);
            gfx.drawRect(104, pieY - 6, 60, 9, C_OUTLINE);

            // Status callout right above oven!
            if (_outcome == Outcome::PENDING) {
                if (isGolden) {
                    bool blink = (((int)(_mgTime * 18.0f)) & 1) == 0;
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "GOLDEN!!", blink ? C_GOLD : C_EMERALD, C_OUTLINE, 2);
                } else if (isBurnt) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "BURNT!!", C_RED_BRIGHT, C_OUTLINE, 2);
                } else {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "BAKING...", C_CREAM, C_OUTLINE, 1);
                }
            }

            // Side Bake Thermometer Gauge (x=212..228, y=18..88)
            int gx = 212, gy = 18, gh = 70;
            gfx.fillRect(gx, gy, 16, gh, C_OUTLINE);
            int gy1 = gy + gh - 2 - (int)(_m.valueD * (float)(gh - 4));
            int gy0 = gy + gh - 2 - (int)(_m.valueC * (float)(gh - 4));
            gfx.fillRect(gx + 2, gy1, 12, gy0 - gy1, C_GOLD);                       // GOLDEN band
            gfx.fillRect(gx + 2, gy + 2, 12, gy1 - gy - 2, rgb565BE(126, 22, 28));  // BURNT danger
            int curH = (int)(clampf(_m.valueA, 0.0f, 1.0f) * (float)(gh - 4));
            uint16_t barC = isBurnt ? C_RED_BRIGHT : (isGolden ? C_EMERALD : C_CREAM);
            if (curH > 0) gfx.fillRect(gx + 5, gy + gh - 2 - curH, 6, curH, barC);
            gfx.drawRect(gx, gy, 16, gh, C_WHITE);
            break;
        }

        // ---- 99. MG_B_HONEY_DRIP ----
        case MG_B_HONEY_DRIP: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red watching left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 40, 94, 2, false);

            // Breakfast plate & crispy golden waffle at center!
            gfx.fillRoundedRect(82, 80, 104, 11, C_WHITE);
            gfx.drawRect(82, 80, 104, 11, C_STONE);
            gfx.fillRoundedRect(96, 62, 76, 20, C_AMBER);
            gfx.drawRect(96, 62, 76, 20, C_WOOD_DARK);
            // Waffle grid pockets filling with shimmering honey!
            float fill01 = clampf(_m.valueA, 0.0f, 1.0f);
            for (int wx = 102; wx <= 162; wx += 12) {
                for (int wy = 66; wy <= 74; wy += 6) {
                    int dist = (wx > 132) ? (wx - 132) : (132 - wx);
                    bool honeyed = (fill01 > (float)dist / 65.0f * 0.7f + 0.08f);
                    gfx.fillRect(wx, wy, 8, 4, honeyed ? C_GOLD : C_WOOD);
                }
            }
            // Honey puddle growing on waffle (and overflowing if >=1!)
            int poolW = (int)(fill01 * 76.0f);
            if (poolW > 4) {
                gfx.fillRoundedRect(CANVAS_CX - poolW / 2, 60, poolW, 6, C_GOLD);
            }
            if (_m.valueA >= 1.0f) {
                gfx.fillRoundedRect(74, 86, 120, 7, C_GOLD);
            }

            // Wooden ribbed honey dipper hovering above!
            bool dripping = (_m.flagA && _btnDownVisual && _outcome == Outcome::PENDING);
            int dipY = dripping ? 30 : 22;
            gfx.drawLine(CANVAS_CX - 36, dipY - 12, CANVAS_CX - 6, dipY, C_WOOD, 4);
            gfx.fillRoundedRect(CANVAS_CX - 10, dipY - 6, 20, 14, C_GOLD);
            for (int ry = dipY - 4; ry <= dipY + 6; ry += 4) {
                gfx.drawHLine(CANVAS_CX - 10, ry, 20, C_WOOD_DARK);
            }
            gfx.drawRect(CANVAS_CX - 10, dipY - 6, 20, 14, C_WOOD_DARK);

            // Golden honey stream when holding!
            if (dripping) {
                int sway = (int)(sinf(_mgTime * 14.0f) * 3.0f);
                gfx.drawLine(CANVAS_CX, dipY + 8, CANVAS_CX + sway, 62, C_AMBER, 4);
                gfx.drawLine(CANVAS_CX, dipY + 8, CANVAS_CX + sway, 62, C_GOLD, 2);
                gfx.drawLine(CANVAS_CX - 1, dipY + 8, CANVAS_CX + sway - 1, 62, C_WHITE, 1);
            }

            // Sweet Gold Honey Gauge at right (x=202..220, y=18..88)
            int gx = 202, gy = 18, gh = 70;
            bool inGold = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
            gfx.fillRect(gx, gy, 18, gh, C_OUTLINE);
            int by1 = gy + gh - 2 - (int)(_m.valueC * (float)(gh - 4));
            int by0 = gy + gh - 2 - (int)(_m.valueB * (float)(gh - 4));
            gfx.fillRect(gx + 2, by1, 14, by0 - by1, C_GOLD);
            gfx.fillRect(gx + 2, gy + 2, 14, by1 - gy - 2, rgb565BE(126, 24, 32));
            int fh = (int)(fill01 * (float)(gh - 4));
            uint16_t fc = (_m.valueA > _m.valueC) ? C_RED_BRIGHT : (inGold ? C_EMERALD : C_AMBER);
            if (fh > 0) gfx.fillRect(gx + 5, gy + gh - 2 - fh, 8, fh, fc);
            gfx.drawRect(gx, gy, 18, gh, C_WHITE);
            if (inGold && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlined(190, 6, "STOP!", C_EMERALD, C_OUTLINE, 1);
            }
            break;
        }

        // ---- 100. MG_B_CHERRY_TOP ----
        case MG_B_CHERRY_TOP: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Pastel parlor bunting across top
            static const uint16_t PB[4] = { C_PINK, C_CYAN, C_GOLD, C_EMERALD };
            for (int x = 0; x < CANVAS_W; x += 22) {
                gfx.fillTriangle(x, 0, x + 11, 9, x + 22, 0, PB[(x / 22) & 3]);
            }

            // Red cheering left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 40, 94, 2, false);

            // Giant triple-scoop sundae in parlor glass centered at x=134!
            gfx.fillRoundedRect(114, 90, 40, 5, C_SKY); // glass foot
            gfx.fillRect(129, 80, 10, 11, C_SKY);       // stem
            gfx.fillTriangle(104, 66, 164, 66, 134, 86, C_SKY);
            gfx.drawLine(104, 66, 134, 86, C_WHITE, 1);
            gfx.drawLine(164, 66, 134, 86, C_WHITE, 1);
            // 3 ice cream scoops (pink, mint, vanilla)
            gfx.fillCircle(120, 62, 12, C_PINK);
            gfx.fillCircle(148, 62, 12, C_EMERALD);
            gfx.fillCircle(134, 56, 13, C_CREAM);
            // Whipped cream peak on top!
            gfx.fillCircle(134, 49, 9, C_WHITE);
            gfx.fillTriangle(126, 48, 134, 40, 142, 48, C_WHITE);
            // Rainbow sprinkles!
            gfx.fillRect(126, 56, 3, 2, C_CYAN);
            gfx.fillRect(138, 54, 3, 2, C_GOLD);
            gfx.fillRect(118, 60, 3, 2, C_WHITE);
            gfx.fillRect(148, 60, 3, 2, C_CRIMSON);

            // Target drop ring on whipped cream peak!
            bool aligned = (_m.step == 0 && fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueC);
            if (_outcome == Outcome::PENDING) {
                gfx.drawRingThick(CANVAS_CX, 46, (int)_m.valueC - 4, aligned ? 2 : 1, aligned ? C_EMERALD : C_GOLD);
            }

            // Swinging / falling bright red cherry!
            int cx = (int)_m.ex[0], cy = (int)_m.ey[0];
            if (_m.step == 0) {
                gfx.drawDottedLine(cx, cy + 7, cx, 48, aligned ? C_EMERALD : C_WHITE, 4);
            }
            // Curved green cherry stem
            gfx.drawLine(cx, cy - 5, cx + 4, cy - 12, C_EMERALD, 2);
            gfx.fillRect(cx + 4, cy - 13, 4, 2, C_GRASS_HI);
            // Glossy red cherry
            gfx.fillCircle(cx, cy, 6, C_RED_BRIGHT);
            gfx.drawCircle(cx, cy, 6, C_OUTLINE);
            gfx.fillCircle(cx - 2, cy - 2, 2, C_WHITE);
            break;
        }

        // ---- 101. MG_B_FLOUR_SIFT ----
        case MG_B_FLOUR_SIFT: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Rhythm Sweet Meter across top!
            MgScenes::drawSweetMeter(gfx, 46, 12, 176, 11, _m.valueA, _m.valueC, _m.valueD);

            // Rich chocolate layer cake on platter (y=66..94)
            gfx.fillRoundedRect(82, 88, 104, 6, C_WHITE);
            gfx.fillRoundedRect(90, 66, 88, 24, C_WOOD_DARK);
            gfx.drawRect(90, 66, 88, 24, C_OUTLINE);
            gfx.fillRect(92, 76, 84, 3, C_PINK); // berry jam center layer

            // Progressive snow-white powdered sugar dusting (1/3, 2/3, 3/3)!
            if (_m.count >= 1) {
                gfx.fillRoundedRect(90, 65, 88, 4 + _m.count * 2, C_WHITE);
                for (int dx = 96; dx <= 172; dx += 12) {
                    gfx.fillCircle(dx, 69 + _m.count * 2, 2 + _m.count / 2, C_CREAM);
                }
            }
            if (_m.count >= 3) {
                // Festive snow crown!
                gfx.fillCircle(CANVAS_CX, 63, 4, C_RED_BRIGHT);
                gfx.fillCircle(CANVAS_CX - 18, 64, 3, C_RED_BRIGHT);
                gfx.fillCircle(CANVAS_CX + 18, 64, 3, C_RED_BRIGHT);
            }

            // Metal flour sifter hovering above cake!
            int sx = CANVAS_CX + ((_m.actionTimer > 0.0f) ? ((((int)(_mgTime * 48.0f)) & 1) ? 5 : -5) : 0);
            int sy = 36;
            gfx.fillRoundedRect(sx - 18, sy, 36, 20, C_STONE);
            gfx.fillRect(sx - 14, sy + 2, 7, 16, C_WHITE); // shine
            gfx.drawRect(sx - 18, sy, 36, 20, C_OUTLINE);
            gfx.drawRingThick(sx + 22, sy + 10, 6, 2, C_STONE); // handle
            // Flour snow curtain on tap!
            if (_m.actionTimer > 0.0f) {
                for (int fx = sx - 14; fx <= sx + 14; fx += 5) {
                    gfx.drawDottedLine(fx, sy + 20, fx, 66, C_WHITE, 3);
                }
            }

            // 3 snow pips top-right (clear of 260,7)
            for (int i = 0; i < 3; ++i) {
                gfx.fillCircle(206 + i * 14, 6, 4, (i < _m.count) ? C_WHITE : C_STONE_DK);
                gfx.drawCircle(206 + i * 14, 6, 4, C_GOLD);
            }
            break;
        }

        // ---- 102. MG_B_BUTTER_SLIDE ----
        case MG_B_BUTTER_SLIDE: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Giant tilted warm toast slice descending left-to-right!
            // Top surface runs from (26, 36) to (242, 88)
            for (int k = 0; k < 14; ++k) {
                uint16_t tc = (k < 2 || k >= 12) ? C_WOOD_DARK : ((k < 4) ? C_AMBER : C_CREAM);
                gfx.drawLine(26, 36 + k, 242, 88 + k, tc, 2);
            }

            // Center Gold Target Zone painted along the toast!
            int z0x = 34 + (int)(_m.valueC * 200.0f);
            int z0y = 34 + (int)(_m.valueC * 48.0f);
            int z1x = 34 + (int)(_m.valueD * 200.0f);
            int z1y = 34 + (int)(_m.valueD * 48.0f);
            bool inGold = (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD);
            gfx.drawLine(z0x, z0y + 4, z1x, z1y + 4, inGold ? C_EMERALD : C_GOLD, 6);
            gfx.drawVLine(z0x, z0y - 8, 16, C_WHITE);
            gfx.drawVLine(z1x, z1y - 8, 16, C_WHITE);
            if (inGold && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered((z0x + z1x) / 2, z0y - 20, "STOP!", C_EMERALD, C_OUTLINE, 1);
            }

            // Glistening melted butter trail behind pat!
            int bx = 34 + (int)(_m.valueA * 200.0f);
            int by = 34 + (int)(_m.valueA * 48.0f);
            gfx.drawLine(40, 37, bx, by + 1, C_GOLD, 3);

            // Glossy square yellow butter pat!
            gfx.fillRoundedRect(bx - 9, by - 10, 18, 12, C_GOLD);
            gfx.fillRect(bx - 6, by - 8, 12, 4, C_CREAM);
            gfx.drawRect(bx - 9, by - 10, 18, 12, C_AMBER);

            // Butter knife pressing down to brake when holding!
            if (_m.flagA && _outcome == Outcome::PENDING) {
                gfx.drawLine(bx + 2, by - 10, bx + 26, by - 32, C_STONE, 4);
                gfx.drawLine(bx + 2, by - 11, bx + 26, by - 33, C_WHITE, 1);
                gfx.drawLine(bx + 22, by - 28, bx + 36, by - 42, C_CRIMSON, 5);
            }

            // Rising warm toast steam curls
            for (int i = 0; i < 3; ++i) {
                int sx = 74 + i * 54;
                int sy = 34 + i * 12 - (((int)(_mgTime * 18.0f) + i * 5) % 14);
                gfx.putPixel(sx, sy, C_WHITE);
            }
            break;
        }

        // ---- 103. MG_B_MOUSE_CHEESE ----
        case MG_B_MOUSE_CHEESE: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Wooden baseboard & dark mousehole on left!
            gfx.fillRect(0, 86, CANVAS_W, 18, C_WOOD);
            gfx.drawHLine(0, 86, CANVAS_W, C_AMBER);
            gfx.fillCircle(22, 82, 12, C_BLACK);
            gfx.fillRect(10, 82, 24, 6, C_BLACK);
            gfx.drawCircle(22, 82, 12, C_WOOD_DARK);

            // Delicious cheddar cheese wedge on right!
            gfx.fillTriangle(212, 86, 246, 68, 246, 86, C_GOLD);
            gfx.fillRect(212, 82, 34, 5, C_AMBER);
            gfx.drawLine(212, 86, 246, 68, C_WOOD_DARK, 1);
            gfx.fillCircle(232, 79, 2, C_ORANGE);
            gfx.fillCircle(240, 82, 2, C_ORANGE);

            // Bowl drop zone indicators on counter!
            int bowlX = (int)_m.valueA;
            int hw    = (int)_m.valueB;
            bool inZone = (fabsf(_m.ex[0] - _m.valueA) <= _m.valueB);
            if (!_m.flagA) {
                uint16_t zc = inZone ? C_EMERALD : C_GOLD;
                gfx.drawDottedLine(bowlX - hw, 42, bowlX - hw, 86, zc, 4);
                gfx.drawDottedLine(bowlX + hw, 42, bowlX + hw, 86, zc, 4);
                gfx.drawHLine(bowlX - hw, 86, hw * 2, zc);
                if (inZone && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(bowlX, 12, "DROP!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Tiny darting kitchen mouse!
            int mx = (int)_m.ex[0], my = 82;
            int scurry = (_m.step == 1) ? 0 : ((((int)(_mgTime * 24.0f)) & 1) ? -1 : 1);
            // Curling pink tail
            gfx.drawLine(mx - 8, my + 1, mx - 16, my - 3 + scurry, C_PINK, 1);
            // Plump gray mouse body
            gfx.fillRoundedRect(mx - 8, my - 5, 16, 9, C_STONE);
            gfx.fillCircle(mx + 6, my - 1, 4, C_STONE);
            gfx.drawRect(mx - 8, my - 5, 16, 9, C_OUTLINE);
            // Pink round ear + nose + tiny eye
            gfx.fillCircle(mx + 2, my - 7, 3, C_PINK);
            gfx.drawCircle(mx + 2, my - 7, 3, C_STONE_DK);
            gfx.putPixel(mx + 7, my - 2, C_BLACK);
            gfx.fillCircle(mx + 10, my, 1, C_PINK);

            // Upside-down glass/ceramic trapping bowl!
            int bowlTopY = _m.flagA ? 64 : 26;
            if (!_m.flagA) {
                gfx.drawVLine(bowlX, 0, bowlTopY, C_CREAM); // string
            }
            // Translucent dome so trapped mouse stays visible!
            gfx.fillRectBlend50(bowlX - hw, bowlTopY + 4, hw * 2, 20, C_CYAN);
            gfx.drawRect(bowlX - hw, bowlTopY + 4, hw * 2, 20, C_WHITE);
            gfx.fillRoundedRect(bowlX - hw + 4, bowlTopY, hw * 2 - 8, 6, C_SKY);
            gfx.drawRect(bowlX - hw + 4, bowlTopY, hw * 2 - 8, 6, C_WHITE);
            break;
        }

        default: break;
    }
}
