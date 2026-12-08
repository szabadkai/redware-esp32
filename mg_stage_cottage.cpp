#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//   PACK 4: GRANDMA'S COTTAGE & KITCHEN (IDs 24..33 -> 10 Microgames)
// =========================================================================

bool RedWareGame::initStageCottage() {
    switch (_curMg) {
        case MG_C_PANCAKE_FLIP: {
            _cmdText       = (_diffLevel == 1) ? "FLIP IT!" : "FLIP 2X!";
            _hintText      = "TAP IN CATCH RING";
            _mgDuration    = ((_diffLevel == 1) ? 3.8f : 4.9f) / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 1 : 2;
            _m.count       = 0;
            _m.step        = 0; // 0=sizzle before toss, 1=airborne
            _m.py          = 72.0f;
            _m.pvy         = 0.0f;
            _m.timerA      = 0.30f / _speedMult;
            _m.valueA      = 0.0f; // gravity
            _m.valueB      = 0.0f; // flip spin phase
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_C_TOAST_CATCH: {
            _cmdText       = "CATCH TOAST!";
            _hintText      = "TAP ON PLATE!";
            _mgDuration    = 4.0f / _speedMult;
            _m.step        = 0; // 0=heating in toaster, 1=airborne, 2=caught
            _m.timerA      = randf(0.55f, 1.20f) / _speedMult;
            _m.valueA      = 0.0f; // flight t (0=toaster, 1=plate)
            _m.valueB      = (0.76f + (_diffLevel - 1) * 0.09f) * _speedMult; // arc speed
            _m.valueC      = 0.25f - (_diffLevel - 1) * 0.03f; // catch window half-ish span
            _m.ex[0]       = 88.0f;
            _m.ey[0]       = 62.0f;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_C_TEA_POUR: {
            _cmdText       = "POUR TEA!";
            _hintText      = "HOLD -> STOP IN GOLD";
            _mgDuration    = 4.2f / _speedMult;
            _m.valueA      = 0.0f; // fill 0..1.05
            _m.valueB      = randf(0.44f, 0.60f); // sweet band min z0
            float bw       = 0.24f - (_diffLevel - 1) * 0.035f;
            _m.valueC      = _m.valueB + bw;      // sweet band max z1
            _m.valueD      = (0.56f + (_diffLevel - 1) * 0.09f) * _speedMult; // pour rate
            _m.flagA       = false; // started pouring
            _m.flagB       = false; // saw clean release or post-grace
            return true;
        }
        case MG_C_CANDLE_BLOW: {
            _cmdText       = "BLOW OUT!";
            _hintText      = "MASH TO PUFF!";
            _mgDuration    = 4.1f / (0.75f + 0.25f * _speedMult);
            _m.count       = 2 + _diffLevel; // 3, 4, or 5 candles
            if (_m.count > 5) _m.count = 5;
            _m.targetCount = _m.count;       // remaining lit candles
            for (int i = 0; i < _m.count; ++i) {
                _m.eAlive[i] = true;
                _m.ey[i]     = 2.0f; // 2 puffs per candle (6/8/10 mashes total)
            }
            _m.actionTimer = 0.0f;
            return true;
        }
        case MG_C_PLATE_SPIN: {
            _cmdText       = "SPIN PLATE!";
            _hintText      = "FEATHER HOLD IN GREEN";
            _mgDuration    = 3.9f / _speedMult;
            _m.valueA      = 0.48f; // spin energy 0..1 (fail <=0 or >=1)
            _m.valueB      = 0.0f;  // visual spin angle
            _m.valueC      = 0.0f;  // wobble tilt
            return true;
        }
        case MG_C_FLY_SWAT: {
            _cmdText       = "SWAT FLY!";
            _hintText      = "TAP IN GOLD RING!";
            _mgDuration    = 4.0f / _speedMult;
            _m.valueA      = randf(0.75f, 1.85f); // figure-8 phase
            _m.valueB      = (1.92f + (_diffLevel - 1) * 0.28f) * _speedMult;
            _m.valueC      = 22.0f - (_diffLevel - 1) * 2.0f; // ring radius
            _m.ex[0]       = (float)CANVAS_CX + sinf(_m.valueA) * 84.0f;
            _m.ey[0]       = 50.0f + sinf(_m.valueA * 2.0f) * 20.0f;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_C_BREAD_SLICE: {
            _cmdText       = "SLICE BREAD!";
            _hintText      = "TAP ON GOLD LINES";
            _mgDuration    = ((_diffLevel == 1) ? 4.0f : 4.7f) / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0; // sliced so far
            _m.valueA      = (56.0f + (_diffLevel - 1) * 9.0f) * _speedMult; // loaf speed px/s
            _m.valueB      = 13.5f - (_diffLevel - 1) * 1.5f; // slice tolerance px
            _m.px          = 166.0f; // loaf left edge X
            float spacing  = (_diffLevel == 1) ? 54.0f : 46.0f;
            for (int i = 0; i < _m.targetCount; ++i) {
                _m.ex[i]     = 196.0f + (float)i * spacing;
                _m.eAlive[i] = true; // uncut
            }
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_C_KETTLE_STOP: {
            _cmdText       = "WAIT... STOP!";
            _hintText      = "TAP ON WHISTLE!";
            _mgDuration    = 4.0f / _speedMult;
            _m.step        = 0; // 0=heating up, 1=WHISTLING!
            _m.timerA      = randf(0.80f, 1.85f) / _speedMult;
            _m.valueB      = _m.timerA; // initial wait for heat ramp
            _m.timerB      = 0.0f;      // elapsed since whistle
            _m.valueA      = (0.78f - (_diffLevel - 1) * 0.11f) / (0.75f + 0.25f * _speedMult); // reaction window
            return true;
        }
        case MG_C_COOKIE_DUNK: {
            _cmdText       = "DUNK COOKIE!";
            _hintText      = "HOLD -> STOP IN GREEN";
            _mgDuration    = 4.2f / _speedMult;
            _m.py          = 28.0f; // cookie Y above milk mug
            _m.valueA      = 0.0f;  // sogginess 0..1
            _m.valueB      = 0.54f; // green min
            _m.valueC      = 0.84f - (_diffLevel - 1) * 0.045f; // green max
            _m.valueD      = (0.60f + (_diffLevel - 1) * 0.09f) * _speedMult;
            _m.flagA       = false; // dunked
            _m.flagB       = false; // safe input gate
            return true;
        }
        case MG_C_CHIMNEY_PUFF: {
            _cmdText       = "PUFF SOOT!";
            _hintText      = "TAP IN GUST ZONE";
            _mgDuration    = ((_diffLevel == 1) ? 4.0f : 4.8f) / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0;
            _m.valueA      = (44.0f + (_diffLevel - 1) * 8.0f) * _speedMult; // rise speed
            for (int i = 0; i < _m.targetCount; ++i) {
                _m.ex[i]     = 146.0f;
                _m.ey[i]     = 72.0f + (float)i * 42.0f;
                _m.evx[i]    = 0.0f;
                _m.evy[i]    = 0.0f;
                _m.eAlive[i] = true;
                _m.eType[i]  = 0; // 0=rising, 1=blown away
            }
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        default: return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCH
// =========================================================================

void RedWareGame::updateStageCottage(float dt, const InputState& in) {
    switch (_curMg) {
        // ---- 24. MG_C_PANCAKE_FLIP ----
        case MG_C_PANCAKE_FLIP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if ((esp_random() % 5) == 0) {
                    spawnBurst(126.0f, 70.0f, 1, C_CREAM, C_GOLD, 10.0f, 28.0f, false, 1);
                }
                if (_m.timerA <= 0.0f) {
                    _m.step = 1;
                    float H = 52.0f;
                    float T = (1.46f - 0.08f * (float)(_diffLevel - 1)) / _speedMult;
                    _m.valueA      = 8.0f * H / (T * T);
                    _m.pvy         = -4.0f * H / T;
                    _m.py          = 72.0f;
                    _m.actionTimer = 0.22f;
                    addShake(2.2f);
                    spawnBurst(126.0f, 72.0f, 10, C_GOLD, C_CREAM, 22.0f, 70.0f, true, 1);
                }
            } else {
                _m.pvy    += _m.valueA * dt;
                _m.py     += _m.pvy * dt;
                _m.valueB += 11.5f * _speedMult * dt;

                float topWin = (_diffLevel == 3) ? 50.0f : 46.0f;
                float botWin = (_diffLevel == 3) ? 82.0f : 85.0f;
                bool inCatch = (_m.pvy > 0.0f && _m.py >= topWin && _m.py <= botWin);

                if (in.justPressed && _mgTime > 0.16f && _m.cooldown <= 0.0f) {
                    _m.actionTimer = 0.20f;
                    if (inCatch) {
                        _m.count++;
                        addShake(3.2f);
                        spawnBurst(126.0f, _m.py, 18, C_GOLD, C_CREAM, 35.0f, 115.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            _m.py = 72.0f;
                            addHitstop(0.06f);
                            resolveOutcome(true, (_m.targetCount > 1) ? "FLIP MASTER!" : "FLUFFY!!");
                            return;
                        }
                        // Second crisp flip!
                        float H2 = 50.0f;
                        float T2 = (1.28f - 0.06f * (float)(_diffLevel - 1)) / _speedMult;
                        _m.valueA = 8.0f * H2 / (T2 * T2);
                        _m.pvy    = -4.0f * H2 / T2;
                        _m.py     = 72.0f;
                        addHitstop(0.04f);
                        return;
                    } else {
                        _m.cooldown = 0.34f / _speedMult;
                        addShake(1.4f);
                    }
                }

                if (_m.py > 91.0f) {
                    spawnBurst(126.0f, 90.0f, 18, C_AMBER, C_CREAM, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "FLOOR CAKE!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "BURNT PAN!");
            break;
        }

        // ---- 25. MG_C_TOAST_CATCH ----
        case MG_C_TOAST_CATCH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if ((esp_random() % 7) == 0) {
                    spawnBurst(88.0f, 62.0f, 1, C_ORANGE, C_GOLD, 8.0f, 24.0f, false, 1);
                }
                if (in.justPressed && _mgTime > 0.18f && _m.cooldown <= 0.0f) {
                    _m.actionTimer = 0.18f;
                    _m.cooldown    = 0.26f / _speedMult;
                    addShake(1.2f);
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.valueA = 0.0f;
                    addShake(3.2f);
                    spawnBurst(88.0f, 58.0f, 14, C_GOLD, C_CREAM, 35.0f, 105.0f, true, 2);
                }
            } else if (_m.step == 1) {
                _m.valueA += _m.valueB * dt;
                float t = _m.valueA;
                _m.ex[0] = 88.0f + t * 88.0f;
                _m.ey[0] = 62.0f - 184.0f * t * (1.0f - t);

                float halfWin = _m.valueC * 0.56f;
                bool inPlate  = (t >= 1.0f - halfWin && t <= 1.0f + halfWin * 0.85f);

                if (in.justPressed && _m.cooldown <= 0.0f) {
                    _m.actionTimer = 0.22f;
                    if (inPlate) {
                        _m.step  = 2;
                        _m.ex[0] = 176.0f;
                        _m.ey[0] = 60.0f;
                        addHitstop(0.06f);
                        addShake(2.8f);
                        spawnBurst(176.0f, 60.0f, 22, C_GOLD, C_EMERALD, 40.0f, 125.0f, true, 2);
                        resolveOutcome(true, "CRISPY!!");
                        return;
                    } else {
                        spawnBurst(_m.ex[0], _m.ey[0], 12, C_AMBER, C_CREAM, 25.0f, 80.0f, true, 1);
                        resolveOutcome(false, (t < 1.0f) ? "TOO EARLY!" : "TOO LATE!");
                        return;
                    }
                }

                if (t > 1.18f || _m.ey[0] > 94.0f) {
                    spawnBurst(_m.ex[0], 90.0f, 14, C_AMBER, C_WOOD, 25.0f, 80.0f, true, 2);
                    resolveOutcome(false, "FLOOR TOAST!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "COLD TOAST!");
            break;
        }

        // ---- 26. MG_C_TEA_POUR ----
        case MG_C_TEA_POUR: {
            if (!in.down || _mgTime > 0.18f) _m.flagB = true;

            if (in.down && (_m.flagB || in.justPressed)) {
                _m.flagA   = true;
                _m.valueA += _m.valueD * dt;
                if ((esp_random() % 2) == 0) {
                    spawnBurst(134.0f, 70.0f, 1, C_AMBER, C_CREAM, 12.0f, 38.0f, false, 1);
                }
                if (_m.valueA >= 1.02f) {
                    spawnBurst(134.0f, 66.0f, 24, C_AMBER, C_WOOD, 40.0f, 125.0f, true, 2);
                    resolveOutcome(false, "OVERFLOW!!");
                    return;
                }
            } else if (_m.flagA && !in.down) {
                if (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC) {
                    addHitstop(0.06f);
                    spawnBurst(134.0f, 68.0f, 24, C_GOLD, C_EMERALD, 35.0f, 120.0f, true, 2);
                    resolveOutcome(true, "LOVELY TEA!");
                } else if (_m.valueA < _m.valueB) {
                    resolveOutcome(false, "TOO LITTLE!");
                } else {
                    resolveOutcome(false, "TOO FULL!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "THIRSTY!");
            break;
        }

        // ---- 27. MG_C_CANDLE_BLOW ----
        case MG_C_CANDLE_BLOW: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed && _mgTime > 0.08f) {
                _m.actionTimer = 0.18f;
                addShake(1.6f);
                spawnBurst(76.0f, 44.0f, 5, C_WHITE, C_CYAN, 45.0f, 115.0f, false, 1);

                // Extinguish leftmost lit candle first!
                for (int i = 0; i < _m.count; ++i) {
                    if (!_m.eAlive[i]) continue;
                    _m.ey[i] -= 1.0f;
                    int spacing = 18;
                    int cx = 148 - ((_m.count - 1) * spacing) / 2 + i * spacing;
                    if (_m.ey[i] <= 0.0f) {
                        _m.eAlive[i] = false;
                        _m.targetCount--;
                        addShake(2.6f);
                        spawnBurst((float)cx, 38.0f, 14, C_WHITE, C_GOLD, 28.0f, 95.0f, false, 2);
                    } else {
                        spawnBurst((float)cx, 38.0f, 6, C_ORANGE, C_GOLD, 22.0f, 65.0f, false, 1);
                    }
                    break;
                }

                if (_m.targetCount <= 0) {
                    addHitstop(0.07f);
                    spawnBurst(148.0f, 44.0f, 30, C_PINK, C_GOLD, 50.0f, 145.0f, true, 2);
                    resolveOutcome(true, "HAPPY BDAY!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "MELTED WAX!");
            break;
        }

        // ---- 28. MG_C_PLATE_SPIN ----
        case MG_C_PLATE_SPIN: {
            float upRate   = (0.64f + 0.07f * (float)(_diffLevel - 1)) * _speedMult;
            float downRate = (0.43f + 0.07f * (float)(_diffLevel - 1)) * _speedMult;
            float gust     = sinf(_mgTime * 5.2f) * (0.09f + 0.03f * (float)(_diffLevel - 1));

            if (in.down) {
                _m.valueA += (upRate + gust) * dt;
                if ((esp_random() % 4) == 0) {
                    spawnBurst((float)CANVAS_CX, 34.0f, 1, C_CYAN, C_WHITE, 14.0f, 42.0f, false, 1);
                }
            } else {
                _m.valueA -= (downRate - gust) * dt;
            }

            _m.valueB += (4.0f + clampf(_m.valueA, 0.0f, 1.0f) * 24.0f) * dt;
            float lowWob = (_m.valueA < 0.30f) ? (0.30f - _m.valueA) * 3.4f : 0.0f;
            float hiWob  = (_m.valueA > 0.78f) ? (_m.valueA - 0.78f) * 2.8f : 0.0f;
            _m.valueC    = sinf(_mgTime * 18.0f) * (lowWob + hiWob);

            if (_m.valueA <= 0.0f) {
                spawnBurst((float)CANVAS_CX, 84.0f, 26, C_WHITE, C_SKY, 45.0f, 145.0f, true, 2);
                resolveOutcome(false, "SHATTERED!!");
                return;
            }
            if (_m.valueA >= 1.0f) {
                spawnBurst((float)CANVAS_CX, 22.0f, 24, C_WHITE, C_GOLD, 50.0f, 150.0f, true, 2);
                resolveOutcome(false, "FLEW OFF!!");
                return;
            }
            if (_mgTime >= _mgDuration) {
                addHitstop(0.06f);
                spawnBurst((float)CANVAS_CX, 34.0f, 24, C_GOLD, C_EMERALD, 35.0f, 115.0f, false, 2);
                resolveOutcome(true, "BALANCED!!");
                return;
            }
            break;
        }

        // ---- 29. MG_C_FLY_SWAT ----
        case MG_C_FLY_SWAT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueA += _m.valueB * dt;
            _m.ex[0] = (float)CANVAS_CX + sinf(_m.valueA) * 84.0f;
            _m.ey[0] = 50.0f + sinf(_m.valueA * 2.0f) * 20.0f;

            if (in.justPressed && _mgTime > 0.16f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.22f;
                addShake(3.0f);
                float dx = _m.ex[0] - (float)CANVAS_CX;
                float dy = _m.ey[0] - 50.0f;
                float hitR = _m.valueC + 6.0f;
                if (dx * dx + dy * dy <= hitR * hitR) {
                    addHitstop(0.07f);
                    spawnBurst(_m.ex[0], _m.ey[0], 24, C_EMERALD, C_GOLD, 45.0f, 135.0f, true, 2);
                    resolveOutcome(true, "SWATTED!!");
                    return;
                } else {
                    _m.cooldown = 0.34f / _speedMult;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "PIE RUINED!");
            break;
        }

        // ---- 30. MG_C_BREAD_SLICE ----
        case MG_C_BREAD_SLICE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            float move = _m.valueA * dt;
            _m.px -= move;
            for (int i = 0; i < _m.targetCount; ++i) {
                _m.ex[i] -= move;
            }

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.16f;
                int hitIdx = -1;
                for (int i = 0; i < _m.targetCount; ++i) {
                    if (!_m.eAlive[i]) continue;
                    if (fabsf(_m.ex[i] - (float)CANVAS_CX) <= _m.valueB) {
                        hitIdx = i;
                        break;
                    }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.count++;
                    addShake(3.0f);
                    spawnBurst((float)CANVAS_CX, 66.0f, 16, C_GOLD, C_CREAM, 30.0f, 100.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.06f);
                        resolveOutcome(true, "FRESH CUT!");
                        return;
                    }
                    addHitstop(0.03f);
                } else if (_m.px <= (float)CANVAS_CX + 6.0f) {
                    addShake(3.5f);
                    spawnBurst((float)CANVAS_CX, 68.0f, 16, C_AMBER, C_WOOD, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "CROOKED!");
                    return;
                } else {
                    _m.cooldown = 0.22f / _speedMult;
                }
            }

            // Check if any uncut line scrolled past the knife!
            for (int i = 0; i < _m.targetCount; ++i) {
                if (_m.eAlive[i] && _m.ex[i] < (float)CANVAS_CX - _m.valueB - 6.0f) {
                    resolveOutcome(false, "MISSED LINE!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "STALE LOAF!");
            break;
        }

        // ---- 31. MG_C_KETTLE_STOP ----
        case MG_C_KETTLE_STOP: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                float heat01 = 1.0f - clampf(_m.timerA / (_m.valueB > 0.01f ? _m.valueB : 1.0f), 0.0f, 1.0f);
                if (heat01 > 0.45f && (esp_random() % 6) == 0) {
                    spawnBurst(154.0f, 52.0f, 1, C_WHITE, C_CREAM, 12.0f, 34.0f, false, 1);
                }
                if (in.justPressed && _mgTime > 0.18f) {
                    resolveOutcome(false, "TOO EARLY!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.timerB = 0.0f;
                    addShake(3.8f);
                    addFlash(C_WHITE, 0.05f);
                    spawnBurst(158.0f, 46.0f, 18, C_WHITE, C_CYAN, 40.0f, 130.0f, false, 2);
                }
            } else {
                _m.timerB += dt;
                if ((esp_random() % 2) == 0) {
                    spawnBurst(160.0f, 44.0f, 2, C_WHITE, C_CYAN, 35.0f, 110.0f, false, 2);
                }
                if (in.justPressed) {
                    addHitstop(0.07f);
                    addShake(3.0f);
                    spawnBurst((float)CANVAS_CX, 56.0f, 24, C_GOLD, C_EMERALD, 45.0f, 130.0f, true, 2);
                    resolveOutcome(true, "JUST IN TIME!");
                    return;
                }
                if (_m.timerB >= _m.valueA) {
                    spawnBurst((float)CANVAS_CX, 52.0f, 32, C_WHITE, C_RED_BRIGHT, 55.0f, 165.0f, true, 2);
                    resolveOutcome(false, "BOILED OVER!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "BOILED DRY!");
            break;
        }

        // ---- 32. MG_C_COOKIE_DUNK ----
        case MG_C_COOKIE_DUNK: {
            if (!in.down || _mgTime > 0.18f) _m.flagB = true;

            if (in.down && (_m.flagB || in.justPressed)) {
                _m.flagA = true;
                _m.py += (70.0f - _m.py) * clampf(14.0f * dt, 0.0f, 1.0f);
                if (_m.py > 56.0f) {
                    _m.valueA += _m.valueD * dt;
                    if ((esp_random() % 3) == 0) {
                        spawnBurst((float)CANVAS_CX + randf(-10.0f, 10.0f), 60.0f, 1, C_WHITE, C_CREAM, 10.0f, 32.0f, false, 1);
                    }
                }
                if (_m.valueA >= 1.0f) {
                    spawnBurst((float)CANVAS_CX, 72.0f, 26, C_WOOD, C_WHITE, 40.0f, 125.0f, true, 2);
                    resolveOutcome(false, "DISSOLVED!!");
                    return;
                }
            } else if (_m.flagA && !in.down) {
                _m.py = 30.0f;
                if (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC) {
                    addHitstop(0.06f);
                    spawnBurst((float)CANVAS_CX, 34.0f, 24, C_EMERALD, C_GOLD, 40.0f, 130.0f, true, 2);
                    resolveOutcome(true, "MMM! GOOEY!");
                } else if (_m.valueA < _m.valueB) {
                    resolveOutcome(false, "TOO DRY!");
                } else {
                    resolveOutcome(false, "TOO SOGGY!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "NO SNACK!");
            break;
        }

        // ---- 33. MG_C_CHIMNEY_PUFF ----
        case MG_C_CHIMNEY_PUFF: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            for (int i = 0; i < _m.targetCount; ++i) {
                if (!_m.eAlive[i]) continue;
                if (_m.eType[i] == 0) {
                    _m.ey[i] -= _m.valueA * dt;
                    _m.ex[i]  = 146.0f + sinf(_mgTime * 5.0f + (float)i * 2.1f) * 8.0f;
                    if (_m.ey[i] < 12.0f) {
                        resolveOutcome(false, "SOOTY MESS!");
                        return;
                    }
                } else {
                    _m.ex[i] += _m.evx[i] * dt;
                    _m.ey[i] += _m.evy[i] * dt;
                    if (_m.ex[i] > 286.0f) _m.eAlive[i] = false;
                }
            }

            if (in.justPressed && _mgTime > 0.12f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.22f;
                bool blewAny = false;
                for (int i = 0; i < _m.targetCount; ++i) {
                    if (!_m.eAlive[i] || _m.eType[i] != 0) continue;
                    if (_m.ey[i] >= 18.0f && _m.ey[i] <= 60.0f) {
                        _m.eType[i] = 1;
                        _m.evx[i]   = 285.0f;
                        _m.evy[i]   = -36.0f;
                        _m.count++;
                        blewAny = true;
                        addShake(2.8f);
                        spawnBurst(_m.ex[i], _m.ey[i], 14, C_WHITE, C_STONE, 40.0f, 120.0f, false, 2);
                    }
                }
                if (blewAny) {
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.06f);
                        resolveOutcome(true, "SPARKLING!!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.24f / _speedMult;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "CHIMNEY CLOG!");
            break;
        }

        default: break;
    }
}

// =========================================================================
//                             RENDER DISPATCH
// =========================================================================

void RedWareGame::renderStageCottage(GfxCanvas& gfx) {
    switch (_curMg) {
        // ---- 24. MG_C_PANCAKE_FLIP ----
        case MG_C_PANCAKE_FLIP: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Cozy cast-iron stove burner beneath frying pan
            gfx.fillRoundedRect(96, 84, 62, 10, C_STONE_DK);
            gfx.drawRect(96, 84, 62, 10, C_OUTLINE);
            int flameF = ((int)(_mgTime * 16.0f) & 1);
            for (int x = 104; x <= 148; x += 11) {
                gfx.fillTriangle(x - 3, 84, x, 77 - flameF * 2, x + 3, 84, C_CYAN);
                gfx.putPixel(x, 81, C_WHITE);
            }

            // Grandma cheering left & Red flipping right!
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 40,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 214, 94, 2, true);

            // Catch ring zone!
            float topWin = (_diffLevel == 3) ? 50.0f : 46.0f;
            float botWin = (_diffLevel == 3) ? 82.0f : 85.0f;
            bool inCatch = (_m.step == 1 && _m.pvy > 0.0f && _m.py >= topWin && _m.py <= botWin);
            if (_m.step == 1 && _outcome == Outcome::PENDING) {
                uint16_t ringCol = inCatch ? C_EMERALD : C_GOLD;
                gfx.drawRingThick(126, 68, 22, inCatch ? 3 : 1, ringCol);
                if (inCatch) {
                    gfx.drawTextOutlinedCentered(126, 40, "TAP!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Frying pan & spinning pancake!
            int tilt = (_m.actionTimer > 0.0f) ? -7 : ((_m.cooldown > 0.0f) ? 5 : 0);
            MgScenes::drawFryingPan(gfx, 126, 78, tilt);
            bool edge = (_m.step == 1 && _outcome == Outcome::PENDING) && (fmodf(_m.valueB, 1.0f) < 0.36f);
            MgScenes::drawPancake(gfx, 126, (int)_m.py, edge);

            // Flip counter pips top-right
            for (int i = 0; i < _m.targetCount; ++i) {
                int px = 228 + i * 16;
                gfx.fillCircle(px, 12, 5, (i < _m.count) ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(px, 12, 5, C_WHITE);
            }
            break;
        }

        // ---- 25. MG_C_TOAST_CATCH ----
        case MG_C_TOAST_CATCH: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Chrome toaster on counter (jiggles right before pop!)
            int jiggle = (_m.step == 0 && _m.timerA < 0.35f) ? (((int)(_mgTime * 36.0f) & 1) ? 1 : -1) : 0;
            int popY   = (_m.step == 0) ? 0 : -4; // hidden inside toaster once airborne
            MgScenes::drawToaster(gfx, 88 + jiggle, 76, popY);
            if (_m.step == 0) {
                // Warm orange heating glow in slots
                gfx.fillRect(72 + jiggle, 64, 32, 3, (_m.timerA < 0.30f) ? C_RED_BRIGHT : C_ORANGE);
            } else if (_m.step == 1 && _m.valueA < 0.25f) {
                gfx.drawTextOutlinedCentered(88, 36, "POP!", C_GOLD, C_OUTLINE, 2);
            }

            // Red waiting with outstretched white plate!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL :
                                               (_m.actionTimer > 0.0f ? ANIM_ATTACK : ANIM_IDLE), _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 214, 96, 2, true);

            int plateY = 66 + ((_m.actionTimer > 0.0f) ? -4 : 0);
            gfx.fillRoundedRect(154, plateY, 44, 6, C_WHITE);
            gfx.drawRect(154, plateY, 44, 6, C_STONE);
            gfx.drawHLine(160, plateY + 2, 32, C_SKY);

            // Pulsing target ring over plate
            float halfWin = _m.valueC * 0.56f;
            bool inPlate  = (_m.step == 1 && _m.valueA >= 1.0f - halfWin && _m.valueA <= 1.0f + halfWin * 0.85f);
            if (_outcome == Outcome::PENDING) {
                gfx.drawRingThick(176, 60, 18, inPlate ? 3 : 1, inPlate ? C_EMERALD : C_GOLD);
                if (inPlate) {
                    gfx.drawTextOutlinedCentered(176, 32, "CATCH!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Airborne or caught golden toast slice!
            if (_m.step >= 1) {
                int tx = (int)_m.ex[0], ty = (int)_m.ey[0];
                gfx.fillRoundedRect(tx - 13, ty - 10, 26, 20, C_AMBER);
                gfx.fillRect(tx - 10, ty - 7, 20, 14, C_CREAM);
                gfx.fillRect(tx - 4, ty - 3, 8, 6, C_GOLD); // melting butter pat!
                gfx.drawRect(tx - 13, ty - 10, 26, 20, C_WOOD_DARK);
            }
            break;
        }

        // ---- 26. MG_C_TEA_POUR ----
        case MG_C_TEA_POUR: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Grandma & Red watching!
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,     (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 42,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 224, 94, 2, true);

            // Saucer & Teacup!
            gfx.fillRoundedRect(114, 86, 40, 5, C_WHITE);
            gfx.drawRect(114, 86, 40, 5, C_STONE);
            MgScenes::drawTeacup(gfx, CANVAS_CX, 74, clampf(_m.valueA, 0.0f, 1.0f));

            // Overflow puddle if lost!
            if (_m.valueA >= 1.0f) {
                gfx.fillRoundedRect(102, 89, 64, 6, rgb565BE(152, 82, 32));
            }

            // Gold target fill marks on the teacup rim!
            int cupBot = 84;
            int zy1 = cupBot - (int)(_m.valueC * 20.0f);
            int zy0 = cupBot - (int)(_m.valueB * 20.0f);
            bool inGold = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
            gfx.fillRect(116, zy1, 4, zy0 - zy1, inGold ? C_EMERALD : C_GOLD);

            // Ornate Crimson Teapot hovering above-left!
            bool pouring = (_m.flagA && _btnDownVisual && _outcome == Outcome::PENDING);
            int potX = 104, potY = pouring ? 34 : 26;
            gfx.fillCircle(potX, potY, 13, C_CRIMSON);
            gfx.drawCircle(potX, potY, 13, C_OUTLINE);
            gfx.fillCircle(potX - 4, potY - 4, 4, C_RED_BRIGHT);
            gfx.fillRect(potX - 5, potY - 15, 10, 4, C_GOLD); // lid knob
            gfx.drawRingThick(potX - 14, potY, 6, 2, C_GOLD);  // handle
            // Spout extending toward cup
            gfx.drawLine(potX + 10, potY + 2, potX + 24, pouring ? potY + 6 : potY - 4, C_CRIMSON, 4);
            gfx.drawLine(potX + 10, potY + 1, potX + 24, pouring ? potY + 5 : potY - 5, C_GOLD, 1);

            // Pouring golden-amber tea stream!
            if (pouring) {
                int surfY = cupBot - (int)(clampf(_m.valueA, 0.0f, 1.0f) * 20.0f);
                gfx.drawLine(potX + 25, potY + 7, CANVAS_CX, surfY, rgb565BE(182, 102, 34), 3);
                gfx.drawLine(potX + 25, potY + 7, CANVAS_CX, surfY, C_GOLD, 1);
            }

            // Rising steam curls from cup!
            if (_m.valueA > 0.12f) {
                for (int i = 0; i < 3; ++i) {
                    int sy = 60 - (((int)(_mgTime * 22.0f) + i * 7) % 16);
                    int sx = 126 + i * 8 + (int)(sinf(_mgTime * 6.0f + (float)i) * 2.0f);
                    gfx.putPixel(sx, sy, C_WHITE);
                    gfx.putPixel(sx + 1, sy - 1, C_CREAM);
                }
            }

            // Tall readable vertical Tea Fill Gauge at right (x=174..190, y=24..88)
            int gx = 174, gy = 24, gh = 64;
            gfx.fillRect(gx, gy, 16, gh, C_OUTLINE);
            int by1 = gy + gh - (int)(_m.valueC * (float)(gh - 4)) - 2;
            int by0 = gy + gh - (int)(_m.valueB * (float)(gh - 4)) - 2;
            gfx.fillRect(gx + 2, by1, 12, by0 - by1, C_GOLD);
            gfx.fillRect(gx + 2, gy + 2, 12, by1 - gy - 2, rgb565BE(110, 22, 30));
            int curH = (int)(clampf(_m.valueA, 0.0f, 1.0f) * (float)(gh - 4));
            uint16_t fillC = (_m.valueA > _m.valueC) ? C_RED_BRIGHT : (inGold ? C_EMERALD : C_AMBER);
            if (curH > 0) gfx.fillRect(gx + 5, gy + gh - 2 - curH, 6, curH, fillC);
            gfx.drawRect(gx, gy, 16, gh, C_WHITE);
            break;
        }

        // ---- 27. MG_C_CANDLE_BLOW ----
        case MG_C_CANDLE_BLOW: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Festive birthday bunting flags across top!
            static const uint16_t BF[4] = { C_PINK, C_GOLD, C_CYAN, C_EMERALD };
            for (int x = 0; x < CANVAS_W; x += 22) {
                gfx.fillTriangle(x, 0, x + 11, 11, x + 22, 0, BF[(x / 22) & 3]);
            }

            // Red puffing on left & Grandma cheering on right!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,     (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.0f);
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 46,  94, 2, false);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 232, 94, 2, true);

            // Big frosted birthday cake centered at x=148!
            gfx.fillRoundedRect(96, 66, 104, 26, C_CREAM);
            gfx.fillRect(96, 66, 104, 8, C_PINK); // strawberry frosting top
            for (int x = 102; x < 194; x += 14) {
                gfx.fillCircle(x, 74, 4, C_PINK); // frosting drips!
                gfx.fillCircle(x + 7, 82, 2, C_CRIMSON); // berry dots
            }
            gfx.drawRect(96, 66, 104, 26, C_WOOD_DARK);
            gfx.fillRect(90, 90, 116, 4, C_WHITE); // cake platter

            // 3-5 Birthday Candles via MgScenes::drawCandle!
            int spacing = 18;
            for (int i = 0; i < _m.count; ++i) {
                int cx = 148 - ((_m.count - 1) * spacing) / 2 + i * spacing;
                MgScenes::drawCandle(gfx, cx, 44, _m.eAlive[i], _mgTime + (float)i * 0.37f);
                if (!_m.eAlive[i]) {
                    // Rising peaceful white smoke curl!
                    int sy = 38 - (((int)(_mgTime * 20.0f) + i * 5) % 14);
                    gfx.fillCircle(cx + (((sy >> 2) & 1) ? 1 : -1), sy, 2, C_WHITE);
                } else if (_m.ey[i] < 1.5f) {
                    // Bent/flickering flame clue after 1st puff!
                    gfx.drawLine(cx + 2, 36, cx + 8, 34, C_GOLD, 1);
                }
            }

            // Visible puff gust streaks when Red blows!
            if (_m.actionTimer > 0.0f) {
                int gx = 68 + (int)((0.18f - _m.actionTimer) * 260.0f);
                gfx.drawLine(gx, 38, gx + 28, 36, C_WHITE, 2);
                gfx.drawLine(gx - 6, 44, gx + 24, 44, C_CYAN, 2);
                gfx.drawLine(gx + 2, 50, gx + 22, 52, C_WHITE, 1);
            }
            break;
        }

        // ---- 28. MG_C_PLATE_SPIN ----
        case MG_C_PLATE_SPIN: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red balancing the stick!
            AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL :
                           ((_outcome == Outcome::LOST) ? ANIM_HIT : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, 96, 2, false);

            // Vertical wooden balance stick
            int stickTopX = CANVAS_CX + (int)(_m.valueC * 4.0f);
            int stickTopY = 36;
            gfx.drawLine(CANVAS_CX + 4, 68, stickTopX, stickTopY, C_WOOD, 3);
            gfx.drawLine(CANVAS_CX + 4, 68, stickTopX, stickTopY, C_AMBER, 1);

            // Spinning porcelain plate on tip of stick!
            if (_outcome != Outcome::LOST) {
                int lift = (_m.valueA > 0.78f) ? (int)((_m.valueA - 0.78f) * 32.0f) : 0;
                int py   = stickTopY - 3 - lift;
                int tiltY = (int)(_m.valueC * 9.0f);
                gfx.drawLine(stickTopX - 24, py - tiltY, stickTopX + 24, py + tiltY, C_WHITE, 5);
                gfx.drawLine(stickTopX - 22, py - tiltY - 1, stickTopX + 22, py + tiltY - 1, C_SKY, 1);
                // Animated spin shine sliding across plate rim
                int shineX = stickTopX + (int)(sinf(_m.valueB) * 18.0f);
                gfx.fillRect(shineX - 3, py - 2, 6, 3, C_GOLD);

                // Danger cues!
                if (_m.valueA < 0.24f) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 12, "SPIN UP!", C_RED_BRIGHT, C_OUTLINE, 1);
                } else if (_m.valueA > 0.80f) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 12, "TOO FAST!", C_ORANGE, C_OUTLINE, 1);
                }
            } else {
                // Broken ceramic shards on floor!
                gfx.fillTriangle(116, 90, 128, 84, 132, 92, C_WHITE);
                gfx.fillTriangle(136, 92, 146, 86, 152, 93, C_CREAM);
            }

            // Spin Meter on right (x=222..240, y=18..90)
            int mx = 222, my = 18, mh = 72;
            gfx.fillRect(mx, my, 18, mh, C_OUTLINE);
            gfx.fillRect(mx + 2, my + 2, 14, 12, rgb565BE(130, 24, 34));     // top over-spin danger
            gfx.fillRect(mx + 2, my + 14, 14, 44, rgb565BE(32, 124, 58));    // safe green zone
            gfx.fillRect(mx + 2, my + 58, 14, 12, rgb565BE(130, 24, 34));    // bottom drop danger
            int ny = my + mh - 3 - (int)(clampf(_m.valueA, 0.0f, 1.0f) * (float)(mh - 6));
            gfx.fillRect(mx - 2, ny - 2, 22, 5, C_GOLD);
            gfx.drawHLine(mx - 2, ny, 22, C_WHITE);
            gfx.drawRect(mx, my, 18, mh, C_WHITE);
            break;
        }

        // ---- 29. MG_C_FLY_SWAT ----
        case MG_C_FLY_SWAT: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Grandma & Red flanking the pie!
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_HIT, _mgTime * 1.4f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 38,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 230, 94, 2, true);

            // Grandma's steaming berry pie!
            MgScenes::drawPie(gfx, CANVAS_CX, 84);
            for (int i = 0; i < 3; ++i) {
                int sy = 74 - (((int)(_mgTime * 20.0f) + i * 6) % 14);
                gfx.putPixel(126 + i * 8, sy, C_WHITE);
            }

            // Gold Swatter Target Ring!
            float dx = _m.ex[0] - (float)CANVAS_CX;
            float dy = _m.ey[0] - 50.0f;
            float hitR = _m.valueC + 6.0f;
            bool inRing = (dx * dx + dy * dy <= hitR * hitR);
            int r = (int)_m.valueC;
            gfx.drawRingThick(CANVAS_CX, 50, r, inRing ? 3 : 2, inRing ? C_EMERALD : C_GOLD);
            gfx.drawHLine(CANVAS_CX - 6, 50, 12, inRing ? C_WHITE : C_GOLD);
            gfx.drawVLine(CANVAS_CX, 44, 12, inRing ? C_WHITE : C_GOLD);

            // Buzzing fly via MgScenes::drawMosquito!
            if (_outcome != Outcome::WON) {
                MgScenes::drawMosquito(gfx, (int)_m.ex[0], (int)_m.ey[0], _mgTime);
            } else {
                // Green comic splat star!
                gfx.fillCircle(CANVAS_CX, 50, 8, C_EMERALD);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 46, "X", C_OUTLINE, C_WHITE, 1);
            }

            // Crisp Flyswatter Mesh slamming on tap!
            if (_m.actionTimer > 0.0f || _outcome == Outcome::WON) {
                gfx.drawLine(CANVAS_CX, 64, CANVAS_CX + 32, 94, C_CRIMSON, 3);
                gfx.fillRectBlend50(CANVAS_CX - 14, 38, 28, 24, C_CRIMSON);
                gfx.drawRect(CANVAS_CX - 14, 38, 28, 24, C_WHITE);
                for (int gx = -10; gx <= 10; gx += 5) gfx.drawVLine(CANVAS_CX + gx, 38, 24, C_CREAM);
                for (int gy = 42; gy <= 58; gy += 4)  gfx.drawHLine(CANVAS_CX - 14, gy, 28, C_CREAM);
            }
            break;
        }

        // ---- 30. MG_C_BREAD_SLICE ----
        case MG_C_BREAD_SLICE: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Large wooden cutting board!
            gfx.fillRoundedRect(20, 74, 228, 15, C_WOOD);
            gfx.drawRect(20, 74, 228, 15, C_WOOD_DARK);
            gfx.drawHLine(24, 77, 220, C_AMBER);

            // Sliding fresh-baked bread loaf!
            int loafX = (int)_m.px;
            int loafW = (_m.targetCount == 2) ? 132 : 172;
            gfx.fillRoundedRect(loafX, 54, loafW, 24, C_AMBER);
            gfx.fillRect(loafX + 4, 56, loafW - 8, 6, C_GOLD); // crispy golden crust highlight
            gfx.fillRect(loafX + 3, 66, loafW - 6, 10, C_WOOD); // baked bottom shade
            gfx.drawRect(loafX, 54, loafW, 24, C_WOOD_DARK);

            // Slice lines along the loaf!
            bool anyAligned = false;
            for (int i = 0; i < _m.targetCount; ++i) {
                int sx = (int)_m.ex[i];
                if (_m.eAlive[i]) {
                    bool aligned = (fabsf(_m.ex[i] - (float)CANVAS_CX) <= _m.valueB);
                    if (aligned) anyAligned = true;
                    uint16_t lineCol = aligned ? C_EMERALD : C_GOLD;
                    gfx.drawDottedLine(sx, 50, sx, 80, lineCol, 3);
                    gfx.fillTriangle(sx, 48, sx - 4, 42, sx + 4, 42, lineCol);
                } else {
                    // Clean cut gap showing soft cream bread interior!
                    gfx.fillRect(sx - 2, 54, 4, 24, C_CREAM);
                    gfx.drawVLine(sx, 54, 24, C_OUTLINE);
                }
            }

            // Fixed knife alignment guide & shiny chef's knife at center (x=134)!
            gfx.drawDottedLine(CANVAS_CX, 24, CANVAS_CX, 86, anyAligned ? C_EMERALD : C_WHITE, 4);
            int knifeY = (_m.actionTimer > 0.0f) ? 62 : 28;
            // Steel blade
            gfx.fillRect(CANVAS_CX - 3, knifeY, 6, 22, C_STONE);
            gfx.drawVLine(CANVAS_CX - 2, knifeY, 22, C_WHITE);
            gfx.fillTriangle(CANVAS_CX - 3, knifeY + 22, CANVAS_CX + 3, knifeY + 22, CANVAS_CX, knifeY + 29, C_WHITE);
            // Wooden knife handle
            gfx.fillRoundedRect(CANVAS_CX - 5, knifeY - 14, 10, 14, C_WOOD_DARK);
            gfx.fillCircle(CANVAS_CX, knifeY - 9, 1, C_GOLD);
            gfx.fillCircle(CANVAS_CX, knifeY - 4, 1, C_GOLD);

            // Slice progress counter top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/%d", _m.count, _m.targetCount);
            gfx.drawTextOutlined(232, 6, buf, C_GOLD, C_OUTLINE, 1);
            break;
        }

        // ---- 31. MG_C_KETTLE_STOP ----
        case MG_C_KETTLE_STOP: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red poised left, Grandma right!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_m.step == 1) ? ANIM_HIT : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED,     rFr, 46,  94, 2, false);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 222, 94, 2, true);

            // Stove burner under kettle
            gfx.fillRoundedRect(104, 82, 60, 10, C_STONE_DK);
            gfx.drawRect(104, 82, 60, 10, C_OUTLINE);
            int fl = ((int)(_mgTime * 18.0f) & 1);
            for (int x = 112; x <= 156; x += 11) {
                gfx.fillTriangle(x - 3, 82, x, 75 - fl * 2, x + 3, 82, (_m.step == 1) ? C_ORANGE : C_CYAN);
            }

            // Shaking crimson copper tea kettle!
            float heat01 = (_m.step == 1) ? 1.0f : (1.0f - clampf(_m.timerA / (_m.valueB > 0.01f ? _m.valueB : 1.0f), 0.0f, 1.0f));
            int shake = (_outcome == Outcome::WON) ? 0 :
                        ((_m.step == 1) ? ((((int)(_mgTime * 50.0f)) & 1) ? 3 : -3) :
                        ((heat01 > 0.55f) ? ((((int)(_mgTime * 28.0f)) & 1) ? 1 : -1) : 0));
            int kx = CANVAS_CX + shake;
            int ky = (_outcome == Outcome::WON) ? 46 : 66; // lifted off stove on win!

            uint16_t bodyCol = (_m.step == 1) ? C_RED_BRIGHT : (heat01 > 0.65f ? C_ORANGE : C_CRIMSON);
            // Arched top handle
            gfx.drawRingThick(kx, ky - 14, 12, 2, C_OUTLINE);
            // Spout pointing upper-right
            gfx.drawLine(kx + 14, ky - 2, kx + 27, ky - 14, bodyCol, 5);
            gfx.drawLine(kx + 14, ky - 3, kx + 27, ky - 15, C_GOLD, 1);
            // Kettle domed body
            gfx.fillCircle(kx, ky, 18, bodyCol);
            gfx.fillRect(kx - 18, ky + 6, 36, 10, bodyCol);
            gfx.drawCircle(kx, ky, 18, C_OUTLINE);
            gfx.fillRect(kx - 10, ky - 8, 5, 10, C_WHITE); // shine!
            // Lid
            int lidLift = (_outcome == Outcome::LOST && _m.step == 1) ? 18 : 0;
            gfx.fillRoundedRect(kx - 10, ky - 20 - lidLift, 20, 5, C_GOLD);
            gfx.fillCircle(kx, ky - 22 - lidLift, 3, C_OUTLINE);

            // GIANT WHISTLE STEAM PLUME!
            if (_m.step == 1 && _outcome != Outcome::WON) {
                gfx.fillTriangle(kx + 26, ky - 15, kx + 76, ky - 44, kx + 86, ky - 18, C_WHITE, true);
                gfx.fillCircle(kx + 46, ky - 26, 9, C_WHITE);
                gfx.fillCircle(kx + 64, ky - 34, 12, C_CYAN);
                gfx.fillCircle(kx + 78, ky - 28, 10, C_WHITE);
                bool blink = (((int)(_mgTime * 20.0f)) & 1) == 0;
                gfx.drawTextOutlinedCentered(CANVAS_CX, 14, "WHISTLE!!", blink ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 2);
            } else if (_m.step == 0 && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 16, "HEATING...", C_CREAM, C_OUTLINE, 1);
            }
            break;
        }

        // ---- 32. MG_C_COOKIE_DUNK ----
        case MG_C_COOKIE_DUNK: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Red watching eagerly on left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 52, 94, 2, false);

            // Back rim of milk mug
            gfx.fillRoundedRect(108, 52, 52, 38, C_SKY);
            gfx.fillRect(112, 56, 44, 30, C_WHITE); // creamy milk!

            // Chocolate chip cookie (behind front glass/rim when submerged!)
            int cy = (int)_m.py;
            uint16_t ckCol = (_m.valueA > _m.valueC) ? C_WOOD :
                             ((_m.valueA >= _m.valueB) ? C_GOLD : C_AMBER);
            if (!(_outcome == Outcome::LOST && _m.valueA >= 1.0f)) {
                // Holding tongs/fingers from top
                gfx.fillRect(CANVAS_CX - 3, 0, 6, cy - 8, rgb565BE(255, 206, 168));
                gfx.fillCircle(CANVAS_CX, cy, 12, ckCol);
                gfx.drawCircle(CANVAS_CX, cy, 12, C_WOOD_DARK);
                // Chocolate chips!
                gfx.fillCircle(CANVAS_CX - 5, cy - 3, 2, C_WOOD_DARK);
                gfx.fillCircle(CANVAS_CX + 4, cy - 4, 2, C_WOOD_DARK);
                gfx.fillCircle(CANVAS_CX - 2, cy + 4, 2, C_WOOD_DARK);
                gfx.fillCircle(CANVAS_CX + 5, cy + 3, 2, C_WOOD_DARK);
                // Milk drip gloss if dipped!
                if (_m.valueA >= _m.valueB) {
                    gfx.fillCircle(CANVAS_CX - 4, cy + 9, 2, C_WHITE);
                    gfx.fillCircle(CANVAS_CX + 3, cy + 10, 2, C_WHITE);
                }
            } else {
                // Dissolved cookie crumbs at mug bottom!
                for (int i = -14; i <= 14; i += 7) {
                    gfx.fillCircle(CANVAS_CX + i, 82, 3, C_WOOD);
                }
            }

            // Front translucent milk surface & ceramic mug body + handle
            gfx.fillRectBlend50(112, 60, 44, 26, C_WHITE);
            gfx.drawHLine(112, 60, 44, C_CREAM);
            gfx.fillRect(108, 74, 52, 16, C_SKY);
            gfx.fillRect(108, 79, 52, 4, C_WHITE); // cute mug stripe
            gfx.drawRect(108, 52, 52, 38, C_OUTLINE);
            gfx.drawRingThick(164, 72, 9, 3, C_SKY); // mug handle

            // Soggy-Sweet vertical meter on right (x=194..212, y=18..88)
            int mx = 194, my = 18, mh = 70;
            gfx.fillRect(mx, my, 18, mh, C_OUTLINE);
            int gy1 = my + mh - 2 - (int)(_m.valueC * (float)(mh - 4));
            int gy0 = my + mh - 2 - (int)(_m.valueB * (float)(mh - 4));
            gfx.fillRect(mx + 2, gy1, 14, gy0 - gy1, C_EMERALD);           // GREEN sweet zone!
            gfx.fillRect(mx + 2, my + 2, 14, gy1 - my - 2, rgb565BE(124, 24, 34)); // dissolve danger!
            int fillH = (int)(clampf(_m.valueA, 0.0f, 1.0f) * (float)(mh - 4));
            bool inGreen = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
            uint16_t barC = (_m.valueA > _m.valueC) ? C_RED_BRIGHT : (inGreen ? C_WHITE : C_GOLD);
            if (fillH > 0) gfx.fillRect(mx + 5, my + mh - 2 - fillH, 8, fillH, barC);
            gfx.drawRect(mx, my, 18, mh, C_WHITE);
            if (inGreen && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlined(184, 6, "PULL!", C_EMERALD, C_OUTLINE, 1);
            }
            break;
        }

        // ---- 33. MG_C_CHIMNEY_PUFF ----
        case MG_C_CHIMNEY_PUFF: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Sloped cozy cottage roof on left & chimney stack center!
            gfx.fillTriangle(0, 82, 108, 82, 0, 106, C_WOOD_DARK);
            gfx.fillRect(0, 82, 108, 24, C_WOOD);
            gfx.drawHLine(0, 82, 108, C_AMBER);
            // Brick chimney
            gfx.fillRect(128, 66, 36, 40, C_BRICK);
            for (int y = 72; y < 106; y += 8) gfx.drawHLine(128, y, 36, C_WOOD_DARK);
            gfx.drawVLine(146, 66, 40, C_WOOD_DARK);
            gfx.fillRect(124, 62, 44, 6, C_STONE); // stone chimney cap
            gfx.drawRect(124, 62, 44, 6, C_OUTLINE);

            // Highlighted Gust Target Zone (y = 20..58)
            bool anyInZone = false;
            for (int i = 0; i < _m.targetCount; ++i) {
                if (_m.eAlive[i] && _m.eType[i] == 0 && _m.ey[i] >= 18.0f && _m.ey[i] <= 60.0f) {
                    anyInZone = true;
                }
            }
            uint16_t zCol = anyInZone ? C_CYAN : C_GOLD;
            gfx.drawRect(118, 20, 56, 38, zCol);
            if (anyInZone && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(146, 8, "PUFF!", C_CYAN, C_OUTLINE, 1);
            }

            // Red standing on roof whipping crimson cape!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 56, 84, 2, false);

            // Cape wind-gust ribbons when tapped!
            if (_m.actionTimer > 0.0f) {
                int wx = 78 + (int)((0.22f - _m.actionTimer) * 320.0f);
                gfx.drawLine(wx, 28, wx + 42, 26, C_WHITE, 2);
                gfx.drawLine(wx - 10, 39, wx + 48, 39, C_CYAN, 3);
                gfx.drawLine(wx - 4, 50, wx + 38, 52, C_WHITE, 2);
            }

            // Rising mischievous soot ghosts!
            for (int i = 0; i < _m.targetCount; ++i) {
                if (!_m.eAlive[i]) continue;
                int sx = (int)_m.ex[i], sy = (int)_m.ey[i];
                if (sy > 66) continue; // still inside chimney shaft
                gfx.fillCircle(sx, sy, 9, C_OUTLINE);
                gfx.fillCircle(sx - 6, sy + 2, 6, C_STONE_DK);
                gfx.fillCircle(sx + 6, sy + 2, 6, C_STONE_DK);
                gfx.fillCircle(sx, sy - 2, 7, C_NIGHT);
                gfx.drawCircle(sx, sy, 9, C_STONE);
                // Glowing mischievous eyes!
                gfx.fillRect(sx - 4, sy - 2, 3, 3, C_GOLD);
                gfx.fillRect(sx + 2, sy - 2, 3, 3, C_GOLD);
            }

            // Cleared counter top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/%d", _m.count, _m.targetCount);
            gfx.drawTextOutlined(232, 6, buf, C_CYAN, C_OUTLINE, 1);
            break;
        }

        default: break;
    }
}
