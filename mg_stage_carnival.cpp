#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//  STAGE 6: PIP'S CARNIVAL & ROOFTOPS (IDs 64..73 — 10 Microgames!)
// =========================================================================

static float angleDiffAbs(float a, float b) {
    float d = fmodf(a - b + 9.424778f, 6.283185f) - 3.141593f;
    return fabsf(d);
}

bool RedWareGame::initStageCarnival() {
    switch (_curMg) {
        case MG_P_BALLOON_PUMP: {
            _cmdText    = "PUMP IT!";
            _hintText   = "PAST GREEN! DONT POP!";
            _mgDuration = 4.3f / _speedMult;
            _m.valueA   = 8.0f;                            // balloon radius
            _m.valueB   = 25.0f + (_diffLevel - 1) * 2.0f; // green target ring
            _m.valueC   = _m.valueB + (11.5f - (_diffLevel - 1) * 1.5f); // red pop ring
            _m.timerA   = 0.0f;                            // settle-in-green timer
            _m.flagA    = false;                           // popped
            return true;
        }
        case MG_P_ROULETTE_WIN: {
            _cmdText    = "JACKPOT!";
            _hintText   = "TAP IN GOLD WEDGE";
            _mgDuration = 4.2f / _speedMult;
            _m.valueC   = randf(0.0f, 6.283185f);          // gold wedge center angle
            _m.valueD   = 0.56f - (_diffLevel - 1) * 0.08f; // gold wedge half-width (rad)
            _m.valueA   = fmodf(_m.valueC + 2.7f, 6.283185f); // needle angle
            _m.valueB   = (3.3f + _diffLevel * 0.65f) * _speedMult; // rad/s
            _m.step     = 0;                               // 0=spinning, 1=stopped
            return true;
        }
        case MG_P_RING_TOSS: {
            _cmdText    = "RING TOSS!";
            _hintText   = "TAP OVER THE PEG";
            _mgDuration = 4.2f / _speedMult;
            _m.ex[0]    = randf(104.0f, 164.0f);           // prize peg X
            bool left   = (esp_random() & 1) == 0;
            _m.px       = left ? 48.0f : 220.0f;           // ring X
            _m.pvx      = (left ? 1.0f : -1.0f) * (148.0f + _diffLevel * 30.0f) * _speedMult;
            _m.step     = 0;                               // 0=aiming, 1=tossed, 2=settled
            _m.timerA   = 0.0f;                            // flight progress 0..1
            _m.valueA   = _m.px;                           // locked toss X
            _m.valueB   = 17.0f - (_diffLevel - 1) * 2.5f; // win tolerance
            return true;
        }
        case MG_P_DUCK_HOOK: {
            _cmdText    = "HOOK GOLD!";
            _hintText   = "TAP GOLDEN DUCK";
            _mgDuration = 4.5f / _speedMult;
            _m.count    = (int)(esp_random() % 5);         // golden duck index (0..4)
            float gX    = randf(14.0f, 44.0f);             // approaches center cleanly!
            float spd   = (84.0f + _diffLevel * 19.0f) * _speedMult;
            for (int i = 0; i < 5; ++i) {
                float pos = fmodf(gX + (float)(i - _m.count + 5) * 62.0f, 310.0f) - 20.0f;
                _m.ex[i]    = pos;
                _m.evx[i]   = spd;
                _m.eType[i] = (i == _m.count) ? 1 : (uint8_t)(2 + (i % 3));
                _m.eAlive[i]= true;
            }
            _m.py       = 30.0f;                           // hook tip Y
            _m.step     = 0;                               // 0=ready, 1=dropping, 2=caught
            _m.valueA   = 20.0f - (_diffLevel - 1) * 2.0f; // hook tolerance
            return true;
        }
        case MG_P_CANNON_LAUNCH: {
            _cmdText    = "FIRE!!";
            _hintText   = "TAP AT GREEN ANGLE";
            _mgDuration = 4.3f / _speedMult;
            // Pick target angle & derive exact hoop Y along parabola (V=295, G=300, dx=160)
            float theta = randf(0.47f, 0.61f);
            float vx    = 295.0f * cosf(theta);
            float vy    = -295.0f * sinf(theta);
            float tHit  = 160.0f / vx;
            float hoopY = 78.0f + vy * tHit + 0.5f * 300.0f * tHit * tHit;
            _m.ex[0]    = 206.0f;                          // hoop X
            _m.ey[0]    = hoopY;                           // hoop Y
            _m.valueC   = theta;                           // ideal angle (rad)
            _m.valueD   = 0.095f - (_diffLevel - 1) * 0.012f; // green tolerance (rad)
            _m.valueA   = 0.22f;                           // current cannon angle
            _m.valueB   = (0.95f + _diffLevel * 0.22f) * _speedMult; // sweep rad/s
            _m.step     = 0;                               // 0=aiming, 1=pip flying
            return true;
        }
        case MG_P_ODD_MUSHROOM: {
            _cmdText    = "ODD ONE OUT!";
            _hintText   = "TAP THE DIFFERENT ONE";
            _mgDuration = 4.0f / _speedMult;
            _m.count    = (int)(esp_random() % 3);         // odd slot 0..2
            _m.flagA    = (esp_random() & 1) == 0;         // true=wolf disguise, false=gold shroom
            _m.step     = (_m.count + 1) % 3;              // cursor starts away from answer
            _m.timerA   = 0.0f;
            _m.valueA   = (0.48f - (_diffLevel - 1) * 0.06f) / (0.85f + 0.15f * _speedMult);
            return true;
        }
        case MG_P_COUNT_CROWS: {
            int lo = (_diffLevel == 3) ? 3 : 2;
            int hi = (_diffLevel == 1) ? 3 : 4;
            _m.targetCount = lo + (int)(esp_random() % (uint32_t)(hi - lo + 1));
            static const char* CROW_CMDS[3] = { "TAP 2 TIMES!", "TAP 3 TIMES!", "TAP 4 TIMES!" };
            _cmdText    = CROW_CMDS[_m.targetCount - 2];
            _hintText   = "COUNT CROWS & STOP!";
            _mgDuration = 3.9f / _speedMult;
            _m.count    = 0;
            _m.timerA   = 0.0f;                            // stop-settle timer
            for (int i = 0; i < _m.targetCount; ++i) {
                float frac = (float)(i + 1) / (float)(_m.targetCount + 1);
                _m.ex[i]    = 24.0f + frac * 220.0f;
                float sag   = sinf(frac * 3.14159f) * 10.0f;
                _m.ey[i]    = 52.0f + sag;
                _m.eAlive[i]= true;
            }
            return true;
        }
        case MG_P_CHIMNEY_HOP: {
            _cmdText    = "ROOF LEAP!";
            _hintText   = "TAP TO JUMP CHIMNEYS";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 54.0f;
            _m.py       = 92.0f;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.count    = 2;
            float spd   = (126.0f + _diffLevel * 20.0f);
            float gap   = 148.0f - (_diffLevel - 1) * 8.0f;
            for (int i = 0; i < 2; ++i) {
                _m.ex[i]  = 256.0f + i * gap;
                _m.evx[i] = -spd;
            }
            return true;
        }
        case MG_P_LASER_POUNCE: {
            _cmdText    = "POUNCE!!";
            _hintText   = "TAP DOT IN RING";
            _mgDuration = 4.1f / _speedMult;
            _m.valueA   = 1.25f;                           // Lissajous phase
            _m.valueB   = (2.05f + _diffLevel * 0.42f) * _speedMult;
            _m.valueC   = 21.0f - (_diffLevel - 1) * 2.5f; // pounce ring radius
            _m.px       = 54.0f;
            _m.py       = 86.0f;
            _m.step     = 0;                               // 0=stalking, 1=pounced
            float dx    = (float)CANVAS_CX + sinf(_m.valueA) * 94.0f;
            float dy    = 72.0f + sinf(_m.valueA * 2.0f) * 15.0f;
            for (int i = 0; i < 4; ++i) { _m.ex[i] = dx; _m.ey[i] = dy; }
            return true;
        }
        case MG_P_LUTE_STRUM: {
            _cmdText       = "STRUM 3X!";
            _hintText      = "TAP NOTES ON BAR";
            _mgDuration    = 4.6f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 3;
            float spd      = (106.0f + _diffLevel * 18.0f) * _speedMult;
            float gap      = 72.0f - (_diffLevel - 1) * 6.0f;
            static const float LANES[3] = { 38.0f, 48.0f, 56.0f };
            int startLane  = (int)(esp_random() % 3);
            for (int i = 0; i < 3; ++i) {
                _m.ex[i]     = 204.0f + i * gap;
                _m.ey[i]     = LANES[(startLane + i) % 3];
                _m.evx[i]    = -spd;
                _m.eAlive[i] = true;
                _m.eType[i]  = (uint8_t)i;
            }
            _m.valueA   = 20.0f - (_diffLevel - 1) * 2.0f; // strike bar tolerance
            _m.cooldown = 0.0f;
            _m.timerB   = 0.0f;                            // sour-chord flash timer
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateStageCarnival(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 64. MG_P_BALLOON_PUMP
        // -----------------------------------------------------------------
        case MG_P_BALLOON_PUMP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (in.justPressed) {
                _m.valueA += 4.2f;
                _m.actionTimer = 0.14f;
                _m.timerA = 0.0f;
                spawnBurst(134.0f, 84.0f, 4, C_WHITE, C_CYAN, 12.0f, 42.0f, false, 1);
            }
            if (in.down) {
                _m.valueA += (22.0f + _diffLevel * 3.5f) * _speedMult * dt;
                _m.timerA = 0.0f;
            } else if (_m.valueA < _m.valueB) {
                _m.valueA -= 4.5f * dt;
                if (_m.valueA < 7.0f) _m.valueA = 7.0f;
            }

            if (_m.valueA >= _m.valueC) {
                _m.flagA = true;
                addShake(6.0f);
                spawnBurst(134.0f, 48.0f, 36, C_PINK, C_GOLD, 55.0f, 165.0f, true, 2);
                resolveOutcome(false, "POPPED!!");
                return;
            }

            if (_m.valueA >= _m.valueB && !in.down) {
                _m.timerA += dt;
                if (_m.timerA >= 0.45f / (0.85f + 0.15f * _speedMult)) {
                    addHitstop(0.06f);
                    spawnBurst(134.0f, 48.0f, 26, C_EMERALD, C_GOLD, 40.0f, 125.0f, true, 2);
                    resolveOutcome(true, "NICE & FULL!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                if (_m.valueA >= _m.valueB) resolveOutcome(true, "PERFECT SIZE!");
                else                        resolveOutcome(false, "TOO SMALL!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 65. MG_P_ROULETTE_WIN
        // -----------------------------------------------------------------
        case MG_P_ROULETTE_WIN: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA >= 6.283185f) _m.valueA -= 6.283185f;
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    float diff = angleDiffAbs(_m.valueA, _m.valueC);
                    if (diff <= _m.valueD) {
                        addHitstop(0.07f);
                        addShake(3.5f);
                        spawnBurst(134.0f, 54.0f, 34, C_GOLD, C_WHITE, 55.0f, 160.0f, true, 2);
                        resolveOutcome(true, "JACKPOT!!");
                    } else {
                        resolveOutcome(false, "NO PRIZE!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 66. MG_P_RING_TOSS
        // -----------------------------------------------------------------
        case MG_P_RING_TOSS: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (_m.px > 224.0f) { _m.px = 224.0f; _m.pvx = -fabsf(_m.pvx); }
                if (_m.px < 44.0f)  { _m.px = 44.0f;  _m.pvx =  fabsf(_m.pvx); }
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step   = 1;
                    _m.valueA = _m.px;
                    _m.timerA = 0.0f;
                    spawnBurst(_m.px, 90.0f, 8, C_GOLD, C_WHITE, 20.0f, 65.0f, false, 1);
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "DIDN'T TOSS!");
            } else if (_m.step == 1) {
                _m.timerA += (2.8f * (0.85f + 0.15f * _speedMult)) * dt;
                if (_m.timerA >= 1.0f) {
                    _m.timerA = 1.0f;
                    _m.step   = 2;
                    if (fabsf(_m.valueA - _m.ex[0]) <= _m.valueB) {
                        _m.valueA = _m.ex[0]; // snap snugly around peg!
                        addHitstop(0.06f);
                        addShake(3.0f);
                        spawnBurst(_m.ex[0], 68.0f, 28, C_GOLD, C_EMERALD, 45.0f, 130.0f, true, 2);
                        resolveOutcome(true, "RINGER!!");
                    } else {
                        addShake(2.5f);
                        spawnBurst(_m.valueA, 78.0f, 14, C_AMBER, C_WHITE, 30.0f, 90.0f, true, 1);
                        resolveOutcome(false, "CLANK!");
                    }
                    return;
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 67. MG_P_DUCK_HOOK
        // -----------------------------------------------------------------
        case MG_P_DUCK_HOOK: {
            for (int i = 0; i < 5; ++i) {
                _m.ex[i] += _m.evx[i] * dt;
                if (_m.ex[i] > 290.0f) _m.ex[i] -= 310.0f;
            }
            if (_m.step == 0) {
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "DUCK SWAM OFF!");
            } else if (_m.step == 1) {
                _m.py += 640.0f * _speedMult * dt;
                if (_m.py >= 72.0f) {
                    _m.py = 72.0f;
                    _m.step = 2;
                    float gDist = fabsf(_m.ex[_m.count] - (float)CANVAS_CX);
                    if (gDist <= _m.valueA) {
                        _m.ex[_m.count] = (float)CANVAS_CX;
                        addHitstop(0.06f);
                        spawnBurst(CANVAS_CX, 72.0f, 28, C_GOLD, C_CYAN, 40.0f, 130.0f, true, 2);
                        resolveOutcome(true, "GOLD DUCK!");
                        return;
                    }
                    bool hitDecoy = false;
                    for (int i = 0; i < 5; ++i) {
                        if (i != _m.count && fabsf(_m.ex[i] - (float)CANVAS_CX) <= 18.0f) {
                            hitDecoy = true;
                            break;
                        }
                    }
                    spawnBurst(CANVAS_CX, 76.0f, 18, C_CYAN, C_WHITE, 35.0f, 100.0f, true, 2);
                    resolveOutcome(false, hitDecoy ? "WRONG DUCK!" : "SPLASH!");
                    return;
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 68. MG_P_CANNON_LAUNCH
        // -----------------------------------------------------------------
        case MG_P_CANNON_LAUNCH: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA > 0.94f) { _m.valueA = 0.94f; _m.valueB = -fabsf(_m.valueB); }
                if (_m.valueA < 0.20f) { _m.valueA = 0.20f; _m.valueB =  fabsf(_m.valueB); }
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    _m.px   = 46.0f;
                    _m.py   = 78.0f;
                    _m.pvx  = 295.0f * cosf(_m.valueA);
                    _m.pvy  = -295.0f * sinf(_m.valueA);
                    addShake(4.0f);
                    addFlash(C_AMBER, 0.05f);
                    spawnBurst(46.0f + cosf(_m.valueA) * 22.0f, 78.0f - sinf(_m.valueA) * 22.0f,
                               22, C_ORANGE, C_CREAM, 35.0f, 120.0f, false, 2);
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "DUD FUSE!");
            } else if (_m.step == 1) {
                float dtSim = dt * (0.90f + 0.10f * _speedMult);
                _m.pvy += 300.0f * dtSim;
                _m.px  += _m.pvx * dtSim;
                _m.py  += _m.pvy * dtSim;
                if ((esp_random() & 1) == 0) {
                    spawnBurst(_m.px - 4.0f, _m.py, 1, C_GOLD, C_ORANGE, 6.0f, 20.0f, false, 1);
                }
                if (_m.px >= _m.ex[0] - 4.0f) {
                    float tolY = 17.5f - (_diffLevel - 1) * 1.5f;
                    if (fabsf(_m.py - _m.ey[0]) <= tolY) {
                        addHitstop(0.07f);
                        addShake(3.5f);
                        spawnBurst(_m.ex[0], _m.ey[0], 32, C_GOLD, C_ORANGE, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "TA-DA!!");
                    } else {
                        resolveOutcome(false, _m.py < _m.ey[0] ? "TOO HIGH!" : "TOO LOW!");
                    }
                    return;
                }
                if (_m.py > 100.0f || _m.py < -8.0f) {
                    resolveOutcome(false, "MISSED HOOP!");
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 69. MG_P_ODD_MUSHROOM
        // -----------------------------------------------------------------
        case MG_P_ODD_MUSHROOM: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 3;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                float sx = 56.0f + _m.step * 78.0f;
                if (_m.step == _m.count) {
                    addHitstop(0.06f);
                    spawnBurst(sx, 68.0f, 28, C_GOLD, C_EMERALD, 45.0f, 130.0f, true, 2);
                    resolveOutcome(true, "SHARP EYE!");
                } else {
                    spawnBurst(sx, 68.0f, 16, C_CRIMSON, C_CREAM, 30.0f, 90.0f, true, 2);
                    resolveOutcome(false, "NORMAL SHROOM!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 70. MG_P_COUNT_CROWS
        // -----------------------------------------------------------------
        case MG_P_COUNT_CROWS: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_mgTime > 0.12f && in.justPressed) {
                _m.count++;
                _m.actionTimer = 0.16f;
                _m.timerA = 0.0f;
                if (_m.count > _m.targetCount) {
                    addShake(4.0f);
                    spawnBurst(CANVAS_CX, 54.0f, 24, C_CRIMSON, C_NIGHT, 45.0f, 130.0f, true, 2);
                    resolveOutcome(false, "TOO MANY!!");
                    return;
                }
                int idx = _m.count - 1;
                spawnBurst(_m.ex[idx], _m.ey[idx] - 10.0f, 12, C_GOLD, C_CYAN, 25.0f, 80.0f, false, 2);
            }
            if (_m.count == _m.targetCount) {
                _m.timerA += dt;
                float settleT = 0.64f / (0.85f + 0.15f * _speedMult);
                if (_m.timerA >= settleT || _mgTime >= _mgDuration) {
                    addHitstop(0.06f);
                    spawnBurst(CANVAS_CX, 54.0f, 28, C_GOLD, C_EMERALD, 45.0f, 130.0f, true, 2);
                    resolveOutcome(true, "EXACT COUNT!");
                    return;
                }
            } else if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO FEW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 71. MG_P_CHIMNEY_HOP
        // -----------------------------------------------------------------
        case MG_P_CHIMNEY_HOP: {
            const float groundY = 92.0f;
            float dtSim = dt * _speedMult;
            if (in.justPressed && _m.onGround) {
                _m.pvy      = -246.0f;
                _m.onGround = false;
                spawnBurst(_m.px, groundY, 8, C_CREAM, C_CYAN, 20.0f, 65.0f, true, 1);
            }
            if (!_m.onGround) {
                _m.pvy += 820.0f * dtSim;
                _m.py  += _m.pvy * dtSim;
                if (_m.py >= groundY) {
                    _m.py = groundY;
                    _m.pvy = 0.0f;
                    _m.onGround = true;
                    spawnBurst(_m.px, groundY, 6, C_STONE, C_CREAM, 15.0f, 45.0f, true, 1);
                }
            }
            bool anyAhead = false;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i] += _m.evx[i] * dtSim;
                if (_m.ex[i] > 14.0f) anyAhead = true;
                if (fabsf(_m.ex[i] - _m.px) < 12.0f && _m.py > 74.0f) {
                    spawnBurst(_m.px, _m.py - 12.0f, 22, C_BRICK, C_STONE, 40.0f, 120.0f, true, 2);
                    resolveOutcome(false, "SOOTY!!");
                    return;
                }
            }
            if (!anyAhead || _mgTime >= _mgDuration) {
                resolveOutcome(true, "PURR-FECT!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 72. MG_P_LASER_POUNCE
        // -----------------------------------------------------------------
        case MG_P_LASER_POUNCE: {
            if (_m.step == 0) {
                // Shift laser dot trail
                for (int i = 3; i > 0; --i) {
                    _m.ex[i] = _m.ex[i - 1];
                    _m.ey[i] = _m.ey[i - 1];
                }
                _m.valueA += _m.valueB * dt;
                _m.ex[0] = (float)CANVAS_CX + sinf(_m.valueA) * 94.0f;
                _m.ey[0] = 72.0f + sinf(_m.valueA * 2.0f) * 15.0f;

                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    _m.px   = (float)CANVAS_CX;
                    _m.py   = 82.0f;
                    float dx = _m.ex[0] - (float)CANVAS_CX;
                    float dy = _m.ey[0] - 72.0f;
                    float dist = sqrtf(dx * dx + dy * dy);
                    if (dist <= _m.valueC + 4.0f) {
                        addHitstop(0.07f);
                        addShake(3.5f);
                        spawnBurst(CANVAS_CX, 72.0f, 30, C_RED_BRIGHT, C_GOLD, 45.0f, 140.0f, true, 2);
                        resolveOutcome(true, "GOT IT!!");
                    } else {
                        addShake(2.5f);
                        resolveOutcome(false, "SLIPPED!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "ESCAPED!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 73. MG_P_LUTE_STRUM
        // -----------------------------------------------------------------
        case MG_P_LUTE_STRUM: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;
            if (_m.timerB > 0.0f)      _m.timerB -= dt;

            for (int i = 0; i < 3; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ex[i] += _m.evx[i] * dt;
                if (_m.ex[i] < 48.0f) {
                    resolveOutcome(false, "MISSED NOTE!");
                    return;
                }
            }

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                _m.actionTimer = 0.20f;
                int hitIdx = -1;
                float bestD = 999.0f;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float d = fabsf(_m.ex[i] - 72.0f);
                    if (d <= _m.valueA && d < bestD) { bestD = d; hitIdx = i; }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.count++;
                    addShake(2.0f);
                    spawnBurst(72.0f, _m.ey[hitIdx], 18, C_GOLD, C_CYAN, 35.0f, 105.0f, false, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        spawnBurst(CANVAS_CX, 46.0f, 28, C_GOLD, C_PINK, 45.0f, 135.0f, true, 2);
                        resolveOutcome(true, "BRAVO!!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.26f / _speedMult;
                    _m.timerB   = 0.22f;
                    addShake(1.6f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "OUT OF TUNE!");
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageCarnival(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 64. MG_P_BALLOON_PUMP
        // -----------------------------------------------------------------
        case MG_P_BALLOON_PUMP: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            // Air pump + hose from Pip to balloon
            int plunge = (_btnDownVisual || _m.actionTimer > 0.0f) ? 6 : 0;
            gfx.drawLine(86, 86, 134, 86, C_STONE, 2);
            gfx.drawLine(134, 86, 134, 68, C_STONE, 2);
            gfx.fillRect(76, 68, 12, 22, C_CRIMSON);
            gfx.drawRect(76, 68, 12, 22, C_OUTLINE);
            gfx.drawVLine(82, 54 + plunge, 14 - plunge, C_WHITE);
            gfx.fillRect(73, 52 + plunge, 18, 4, C_GOLD);

            // Pip pumping left, Red watching right!
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, _btnDownVisual ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.2f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.valueA > _m.valueB + 4.0f) ? ANIM_HIT : ANIM_IDLE, _mgTime * 1.6f);
            gfx.fillEllipseShadow(44, 92, 14, 4);
            gfx.fillEllipseShadow(224, 92, 14, 4);
            gfx.drawSpriteFeet(SPR_PIP, pFr, 44, 92, 2, false);
            gfx.drawSpriteFeet(SPR_RED, rFr, 224, 92, 2, true);

            // Target dashed GREEN ring & danger RED ring centered at (134, 48)
            int cx = CANVAS_CX, cy = 48;
            bool inGreen = (_m.valueA >= _m.valueB && !_m.flagA);
            int gr = (int)_m.valueB;
            int rr = (int)_m.valueC;
            if (inGreen) {
                gfx.drawRingThick(cx, cy, gr, 2, C_EMERALD);
            } else {
                for (int i = 0; i < 24; ++i) {
                    float a = (float)i * (6.283185f / 24.0f);
                    gfx.fillRect(cx + (int)(cosf(a) * gr) - 1, cy + (int)(sinf(a) * gr) - 1, 2, 2, C_EMERALD);
                }
            }
            bool pulseRed = (_m.valueA > _m.valueB + 3.0f) && (((int)(_mgTime * 14.0f) & 1) == 0);
            gfx.drawRingThick(cx, cy, rr, pulseRed ? 2 : 1, pulseRed ? C_WHITE : C_RED_BRIGHT);

            // Balloon or POP graphic!
            if (!_m.flagA) {
                bool nearPop = (_m.valueA > _m.valueC - 4.0f);
                int jx = nearPop ? (((int)(_mgTime * 40.0f) & 1) ? 1 : -1) : 0;
                uint16_t bCol = nearPop ? C_RED_BRIGHT : (inGreen ? C_EMERALD : C_PINK);
                MgScenes::drawBalloon(gfx, cx + jx, cy, (int)_m.valueA, bCol);
                if (inGreen && !_btnDownVisual && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(cx, 12, "HOLD IT!", C_EMERALD, C_OUTLINE, 1);
                }
            } else {
                for (int i = 0; i < 8; ++i) {
                    float a = (float)i * 0.7854f;
                    gfx.drawLine(cx, cy, cx + (int)(cosf(a) * 28.0f), cy + (int)(sinf(a) * 28.0f), C_GOLD, 2);
                }
                gfx.drawTextOutlinedCentered(cx, 40, "POP!", C_RED_BRIGHT, C_OUTLINE, 2);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 65. MG_P_ROULETTE_WIN
        // -----------------------------------------------------------------
        case MG_P_ROULETTE_WIN: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            // Barker Pip left & glowing trophy pie right
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_IDLE, _mgTime * 2.0f);
            gfx.fillEllipseShadow(40, 94, 14, 4);
            gfx.drawSpriteFeet(SPR_PIP, pFr, 40, 94, 2, false);
            gfx.fillRoundedRect(212, 74, 34, 18, C_WOOD_DARK);
            gfx.drawRect(212, 74, 34, 18, C_GOLD);
            MgScenes::drawPie(gfx, 229, 68);
            gfx.drawTextOutlinedCentered(229, 80, "PRIZE", C_GOLD, C_OUTLINE, 1);

            int cx = CANVAS_CX, cy = 54, R = 37;
            // Wooden stand & wheel rim
            gfx.fillTriangle(cx, cy + 16, cx - 18, 94, cx + 18, 94, C_WOOD_DARK);
            bool inGold = (angleDiffAbs(_m.valueA, _m.valueC) <= _m.valueD);
            gfx.fillCircle(cx, cy, R + 4, C_WOOD_DARK);
            gfx.drawRingThick(cx, cy, R + 3, 2, inGold ? C_EMERALD : C_GOLD);

            // 8 alternating carnival wedges
            for (int i = 0; i < 8; ++i) {
                float a0 = (float)i * 0.785398f;
                float a1 = a0 + 0.785398f;
                int x1 = cx + (int)(cosf(a0) * R), y1 = cy + (int)(sinf(a0) * R);
                int x2 = cx + (int)(cosf(a1) * R), y2 = cy + (int)(sinf(a1) * R);
                uint16_t col = (i & 1) ? rgb565BE(172, 28, 52) : rgb565BE(44, 32, 86);
                gfx.fillTriangle(cx, cy, x1, y1, x2, y2, col);
            }

            // Glowing GOLD JACKPOT WEDGE (4 smooth sub-triangles)
            for (int s = 0; s < 4; ++s) {
                float a0 = (_m.valueC - _m.valueD) + (2.0f * _m.valueD) * ((float)s / 4.0f);
                float a1 = (_m.valueC - _m.valueD) + (2.0f * _m.valueD) * ((float)(s + 1) / 4.0f);
                int x1 = cx + (int)(cosf(a0) * R), y1 = cy + (int)(sinf(a0) * R);
                int x2 = cx + (int)(cosf(a1) * R), y2 = cy + (int)(sinf(a1) * R);
                gfx.fillTriangle(cx, cy, x1, y1, x2, y2, inGold ? C_WHITE : C_GOLD);
                gfx.fillTriangle(cx, cy, cx + (int)(cosf(a0) * (R - 4)), cy + (int)(sinf(a0) * (R - 4)),
                                 cx + (int)(cosf(a1) * (R - 4)), cy + (int)(sinf(a1) * (R - 4)), C_GOLD);
            }
            // Gold wedge marker star
            int sx = cx + (int)(cosf(_m.valueC) * 23.0f);
            int sy = cy + (int)(sinf(_m.valueC) * 23.0f);
            gfx.fillCircle(sx, sy, 3, C_WHITE);

            // Twinkling marquee rim lights
            for (int i = 0; i < 12; ++i) {
                float a = (float)i * (6.283185f / 12.0f);
                bool lit = (((int)(_mgTime * 10.0f) + i) & 1) == 0;
                gfx.fillCircle(cx + (int)(cosf(a) * (R + 2)), cy + (int)(sinf(a) * (R + 2)), 1,
                               lit ? C_WHITE : C_AMBER);
            }

            // Spinning carnival needle!
            int nx = cx + (int)(cosf(_m.valueA) * (R - 3));
            int ny = cy + (int)(sinf(_m.valueA) * (R - 3));
            gfx.drawLine(cx, cy, nx, ny, C_OUTLINE, 4);
            gfx.drawLine(cx, cy, nx, ny, inGold ? C_EMERALD : C_RED_BRIGHT, 2);
            gfx.drawLine(cx, cy, nx, ny, C_WHITE, 1);
            gfx.fillCircle(nx, ny, 3, inGold ? C_EMERALD : C_WHITE);
            gfx.fillCircle(cx, cy, 6, C_GOLD);
            gfx.drawCircle(cx, cy, 6, C_OUTLINE);
            break;
        }

        // -----------------------------------------------------------------
        // 66. MG_P_RING_TOSS
        // -----------------------------------------------------------------
        case MG_P_RING_TOSS: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            // Booth counter table
            gfx.fillRect(16, 76, 236, 16, C_WOOD);
            gfx.drawHLine(16, 76, 236, C_GOLD);
            gfx.drawRect(16, 76, 236, 16, C_WOOD_DARK);

            // Cheering Pip behind booth
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_PIP, pFr, 46, 76, 1, false);
            // Decorative carnival milk bottles on right
            gfx.fillRoundedRect(216, 58, 10, 18, C_CREAM);
            gfx.fillRoundedRect(230, 58, 10, 18, C_CREAM);
            gfx.drawRect(216, 58, 10, 18, C_OUTLINE);
            gfx.drawRect(230, 58, 10, 18, C_OUTLINE);

            int pegX = (int)_m.ex[0];
            bool aligned = (_m.step == 0 && fabsf(_m.px - _m.ex[0]) <= _m.valueB);

            // Compute ring screen pos & scale
            float rx = (_m.step == 0) ? _m.px : _m.valueA;
            float ry = 92.0f;
            int rw = 20;
            if (_m.step == 1) {
                float p = _m.timerA;
                ry = 92.0f - p * 22.0f - sinf(p * 3.14159f) * 44.0f;
                rw = 20 - (int)(p * 5.0f);
            } else if (_m.step == 2) {
                ry = (_outcome == Outcome::WON) ? 70.0f : 79.0f;
                rw = 15;
            }

            // Back half of golden ring (drawn BEFORE peg when ringed!)
            if (_m.step == 2 && _outcome == Outcome::WON) {
                gfx.drawLine((int)rx - rw, (int)ry, (int)rx + rw, (int)ry - 3, C_AMBER, 3);
            }

            // Red-and-white striped prize peg!
            gfx.fillEllipseShadow(pegX, 80, 12, 3);
            gfx.fillRect(pegX - 5, 48, 10, 32, C_WHITE);
            for (int y = 50; y < 78; y += 8) {
                gfx.fillRect(pegX - 5, y, 10, 4, C_CRIMSON);
            }
            gfx.drawRect(pegX - 5, 48, 10, 32, C_OUTLINE);
            gfx.fillCircle(pegX, 44, 6, aligned ? C_EMERALD : C_GOLD);
            gfx.drawCircle(pegX, 44, 6, C_OUTLINE);
            if (aligned) {
                gfx.drawDottedLine(pegX, 44, pegX, 92, C_EMERALD, 3);
                gfx.drawTextOutlinedCentered(pegX, 28, "NOW!", C_EMERALD, C_OUTLINE, 1);
            }

            // Golden carnival ring (oval drawn with crisp pixel ellipses/arcs)
            int irx = (int)rx, iry = (int)ry;
            if (_m.step == 2 && _outcome == Outcome::WON) {
                // Front half overlaps peg cleanly!
                gfx.drawLine(irx - rw, iry, irx, iry + 4, C_GOLD, 3);
                gfx.drawLine(irx, iry + 4, irx + rw, iry, C_GOLD, 3);
                gfx.drawLine(irx - rw + 2, iry, irx, iry + 3, C_WHITE, 1);
            } else {
                gfx.drawRect(irx - rw, iry - 4, rw * 2, 9, C_OUTLINE);
                gfx.drawRect(irx - rw + 1, iry - 3, rw * 2 - 2, 7, aligned ? C_EMERALD : C_GOLD);
                gfx.drawHLine(irx - rw + 3, iry - 2, rw * 2 - 6, C_WHITE);
                gfx.drawHLine(irx - rw + 3, iry + 2, rw * 2 - 6, C_AMBER);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 67. MG_P_DUCK_HOOK
        // -----------------------------------------------------------------
        case MG_P_DUCK_HOOK: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            // Carnival duck pond trough!
            gfx.fillRect(0, 62, CANVAS_W, 44, C_WOOD_DARK);
            gfx.fillGradientV(66, 96, 32, 168, 224, 16, 86, 152);
            gfx.fillRect(0, 62, CANVAS_W, 4, C_GOLD);
            gfx.fillRect(0, 96, CANVAS_W, 10, C_WOOD);
            gfx.drawHLine(0, 96, CANVAS_W, C_AMBER);

            // Animated water ripples
            for (int x = -12; x < CANVAS_W + 12; x += 28) {
                int wx = x + ((int)(_mgTime * 36.0f) % 28);
                gfx.drawHLine(wx, 72, 12, C_CYAN);
                gfx.drawHLine(wx + 8, 86, 10, C_SKY);
            }

            // Hook alignment guide line & crane pole!
            bool goldUnder = (fabsf(_m.ex[_m.count] - (float)CANVAS_CX) <= _m.valueA);
            gfx.drawDottedLine(CANVAS_CX, (int)_m.py + 6, CANVAS_CX, 80, goldUnder ? C_GOLD : C_WHITE, 4);
            gfx.drawVLine(CANVAS_CX, 0, (int)_m.py, C_CREAM);
            // Gleaming silver J-hook
            int hy = (int)_m.py;
            gfx.fillRect(CANVAS_CX - 2, hy - 3, 5, 5, C_GOLD);
            gfx.drawVLine(CANVAS_CX, hy, 8, C_WHITE);
            gfx.drawHLine(CANVAS_CX - 5, hy + 8, 6, C_WHITE);
            gfx.drawVLine(CANVAS_CX - 5, hy + 5, 4, C_WHITE);

            // Rubber ducks floating across!
            auto drawDuck = [&](int dx, int dy, uint8_t type) {
                bool isGold = (type == 1);
                uint16_t bodyCol = isGold ? C_GOLD : ((type == 2) ? C_CREAM : ((type == 3) ? C_PINK : C_CYAN));
                uint16_t wingCol = isGold ? C_AMBER : C_WHITE;
                if (isGold) {
                    gfx.fillCircleBlend50(dx, dy - 2, 15, C_GOLD);
                }
                // Plump duck body & tail
                gfx.fillRoundedRect(dx - 11, dy - 3, 22, 10, bodyCol);
                gfx.fillTriangle(dx - 11, dy - 2, dx - 16, dy - 6, dx - 9, dy + 3, bodyCol);
                gfx.drawRect(dx - 11, dy - 3, 22, 10, C_OUTLINE);
                // Wing accent
                gfx.fillRoundedRect(dx - 6, dy, 10, 4, wingCol);
                // Head & orange beak
                gfx.fillCircle(dx + 7, dy - 8, 6, bodyCol);
                gfx.drawCircle(dx + 7, dy - 8, 6, C_OUTLINE);
                gfx.fillTriangle(dx + 12, dy - 9, dx + 18, dy - 7, dx + 12, dy - 5, C_ORANGE);
                gfx.putPixel(dx + 9, dy - 9, C_BLACK);
                // Golden crown on the prize duck!
                if (isGold) {
                    gfx.fillRect(dx + 3, dy - 16, 8, 3, C_GOLD);
                    gfx.putPixel(dx + 3, dy - 17, C_WHITE);
                    gfx.putPixel(dx + 7, dy - 18, C_RED_BRIGHT);
                    gfx.putPixel(dx + 10, dy - 17, C_WHITE);
                }
            };

            for (int i = 0; i < 5; ++i) {
                int dx = (int)_m.ex[i];
                int bob = (int)(sinf(_mgTime * 6.0f + i * 1.4f) * 2.0f);
                int dy = 78 + bob;
                if (_outcome == Outcome::WON && i == _m.count) dy = 60; // lifted!
                drawDuck(dx, dy, _m.eType[i]);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 68. MG_P_CANNON_LAUNCH
        // -----------------------------------------------------------------
        case MG_P_CANNON_LAUNCH: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            int hx = (int)_m.ex[0], hy = (int)_m.ey[0];
            // Hoop stand post
            gfx.fillRect(hx - 2, hy + 18, 4, 90 - (hy + 18), C_STONE);

            // Back half of flaming hoop!
            gfx.drawLine(hx - 2, hy - 18, hx - 7, hy, C_AMBER, 3);
            gfx.drawLine(hx - 7, hy, hx - 2, hy + 18, C_AMBER, 3);

            // Animated flames around hoop perimeter
            for (int i = 0; i < 8; ++i) {
                float a = (float)i * 0.7854f + _mgTime * 4.0f;
                int fx = hx + (int)(cosf(a) * 6.0f);
                int fy = hy + (int)(sinf(a) * 19.0f);
                int flick = ((int)(_mgTime * 16.0f) + i) & 1;
                gfx.fillCircle(fx, fy - flick * 2, 3, (i & 1) ? C_ORANGE : C_GOLD);
            }

            // Live aiming dotted arc while aiming!
            bool inGreen = (fabsf(_m.valueA - _m.valueC) <= _m.valueD);
            if (_m.step == 0) {
                float vx = 295.0f * cosf(_m.valueA);
                float vy = -295.0f * sinf(_m.valueA);
                uint16_t arcCol = inGreen ? C_EMERALD : C_WHITE;
                for (int i = 1; i <= 7; ++i) {
                    float t = (float)i * 0.085f;
                    int ax = (int)(46.0f + vx * t);
                    int ay = (int)(78.0f + vy * t + 150.0f * t * t);
                    gfx.fillCircle(ax, ay, (i == 7) ? 2 : 1, arcCol);
                }
                if (inGreen) {
                    gfx.drawTextOutlinedCentered(120, 18, "FIRE!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Flying Pip!
            if (_m.step == 1) {
                uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_RUN, _mgTime * 3.0f);
                gfx.drawSprite(SPR_PIP, pFr, (int)_m.px, (int)_m.py, 1, false);
            }

            // Front half of flaming hoop (overlaps Pip cleanly!)
            gfx.drawLine(hx + 2, hy - 18, hx + 7, hy, C_GOLD, 3);
            gfx.drawLine(hx + 7, hy, hx + 2, hy + 18, C_GOLD, 3);
            gfx.drawLine(hx + 2, hy - 18, hx + 6, hy, C_WHITE, 1);

            // Circus cannon barrel & carriage at (46, 80)
            int bx0 = 42, by0 = 80;
            int bx1 = bx0 + (int)(cosf(_m.valueA) * 28.0f);
            int by1 = by0 - (int)(sinf(_m.valueA) * 28.0f);
            gfx.drawLine(bx0, by0, bx1, by1, C_STONE_DK, 10);
            gfx.drawLine(bx0, by0, bx1, by1, C_STONE, 6);
            gfx.fillCircle(bx1, by1, 5, inGreen ? C_EMERALD : C_GOLD);
            gfx.fillCircle(bx1, by1, 3, C_BLACK);
            // Red carnival wheel
            gfx.fillCircle(44, 86, 10, C_CRIMSON);
            gfx.drawRingThick(44, 86, 10, 2, C_GOLD);
            gfx.fillCircle(44, 86, 3, C_GOLD);
            break;
        }

        // -----------------------------------------------------------------
        // 69. MG_P_ODD_MUSHROOM
        // -----------------------------------------------------------------
        case MG_P_ODD_MUSHROOM: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            // Overhead spotlight cone on currently selected slot
            int selX = 56 + _m.step * 78;
            gfx.fillTriangle(selX, 8, selX - 30, 92, selX + 30, 92, C_GOLD, true);

            for (int i = 0; i < 3; ++i) {
                int sx = 56 + i * 78;
                // Stage pedestal
                gfx.fillRoundedRect(sx - 24, 84, 48, 10, C_CRIMSON);
                gfx.drawRect(sx - 24, 84, 48, 10, C_GOLD);
                gfx.fillEllipseShadow(sx, 85, 16, 3);

                bool isOdd = (i == _m.count);
                int bob = (int)(fabsf(sinf(_mgTime * 5.0f + i * 1.1f)) * 3.0f);
                if (isOdd && _m.flagA) {
                    // Disguised Wolf impostor!
                    uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF_DISGUISE, ANIM_IDLE, _mgTime * 1.8f);
                    gfx.drawSpriteFeet(SPR_WOLF_DISGUISE, wFr, sx, 85 - bob, 2, true);
                } else if (isOdd && !_m.flagA) {
                    // Radiant Golden Shroom!
                    gfx.fillCircleBlend50(sx, 62 - bob, 22, C_GOLD);
                    uint8_t mFr = GfxCanvas::animFrame(SPR_MUSHROOM, ANIM_SPECIAL, _mgTime * 2.2f);
                    gfx.drawSpriteFeet(SPR_MUSHROOM, mFr, sx, 85 - bob, 2, false, TINT_GOLD);
                    int spX = sx + (int)(cosf(_mgTime * 7.0f) * 16.0f);
                    int spY = 54 + (int)(sinf(_mgTime * 7.0f) * 10.0f);
                    gfx.fillRect(spX - 1, spY - 1, 3, 3, C_WHITE);
                } else {
                    // Regular Mushroom
                    uint8_t mFr = GfxCanvas::animFrame(SPR_MUSHROOM, ANIM_IDLE, _mgTime * 1.6f);
                    gfx.drawSpriteFeet(SPR_MUSHROOM, mFr, sx, 85 - bob, 2, false);
                }
            }

            // Bouncing golden selector arrow!
            if (_outcome == Outcome::PENDING) {
                int abob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 4.0f);
                gfx.fillTriangle(selX, 34 - abob, selX - 9, 20 - abob, selX + 9, 20 - abob, C_GOLD);
                gfx.drawLine(selX - 9, 20 - abob, selX, 34 - abob, C_WHITE, 1);
                gfx.drawLine(selX + 9, 20 - abob, selX, 34 - abob, C_WHITE, 1);
                gfx.drawRect(selX - 26, 36, 52, 58, C_GOLD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 70. MG_P_COUNT_CROWS
        // -----------------------------------------------------------------
        case MG_P_COUNT_CROWS: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Telegraph poles left & right
            gfx.fillRect(14, 34, 6, 72, C_WOOD_DARK);
            gfx.fillRect(248, 34, 6, 72, C_WOOD_DARK);
            gfx.fillRect(8, 44, 18, 3, C_WOOD);
            gfx.fillRect(242, 44, 18, 3, C_WOOD);

            // Sagging moonlit wire across poles
            for (int s = 0; s < 16; ++s) {
                float f0 = (float)s / 16.0f, f1 = (float)(s + 1) / 16.0f;
                int x0 = 20 + (int)(f0 * 228.0f), x1 = 20 + (int)(f1 * 228.0f);
                int y0 = 52 + (int)(sinf(f0 * 3.14159f) * 10.0f);
                int y1 = 52 + (int)(sinf(f1 * 3.14159f) * 10.0f);
                gfx.drawLine(x0, y0, x1, y1, C_STONE, 2);
            }

            // Perched SPR_CROWs!
            for (int i = 0; i < _m.targetCount; ++i) {
                bool counted = (i < _m.count);
                bool justHit = (i == _m.count - 1 && _m.actionTimer > 0.0f);
                int hop = justHit ? 8 : (int)(fabsf(sinf(_mgTime * 4.5f + i)) * 2.0f);
                int cx = (int)_m.ex[i];
                int cy = (int)_m.ey[i] - hop;
                if (_outcome == Outcome::LOST && _m.count > _m.targetCount) {
                    cy -= (int)(_outcomeTime * 80.0f); // panic scatter!
                }
                if (counted) gfx.fillCircleBlend50(cx, cy - 10, 14, C_GOLD);
                uint8_t cFr = GfxCanvas::animFrame(SPR_CROW, counted ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.0f + i);
                gfx.drawSpriteFeet(SPR_CROW, cFr, cx, cy + 2, 1, (i & 1) != 0,
                                   counted ? TINT_GOLD : TINT_NONE);
            }

            // Crisp live counter badge!
            bool matched = (_m.count == _m.targetCount);
            bool over    = (_m.count > _m.targetCount);
            uint16_t bCol = over ? C_RED_BRIGHT : (matched ? C_EMERALD : C_GOLD);
            gfx.fillRoundedRect(88, 78, 92, 20, rgb565BE(16, 12, 34));
            gfx.drawRect(88, 78, 92, 20, bCol);
            char buf[24];
            if (matched && _outcome == Outcome::PENDING) {
                snprintf(buf, sizeof(buf), "%d/%d STOP!", _m.count, _m.targetCount);
            } else {
                snprintf(buf, sizeof(buf), "TAPS: %d/%d", _m.count, _m.targetCount);
            }
            gfx.drawTextOutlinedCentered(CANVAS_CX, 84, buf, bCol, C_OUTLINE, 1);
            break;
        }

        // -----------------------------------------------------------------
        // 71. MG_P_CHIMNEY_HOP
        // -----------------------------------------------------------------
        case MG_P_CHIMNEY_HOP: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Scrolling moonlit slate rooftop foreground!
            gfx.fillRect(0, 90, CANVAS_W, 18, rgb565BE(34, 32, 54));
            gfx.drawHLine(0, 90, CANVAS_W, C_STONE);
            int tileOff = ((int)(_mgTime * 130.0f * _speedMult)) % 18;
            for (int x = -18; x < CANVAS_W + 18; x += 18) {
                gfx.drawLine(x - tileOff, 91, x - tileOff - 6, 106, C_STONE_DK, 1);
            }

            // Steaming brick chimneys!
            for (int i = 0; i < _m.count; ++i) {
                int cx = (int)_m.ex[i];
                // Rising puffs of white rooftop steam
                for (int p = 0; p < 3; ++p) {
                    float age = fmodf(_mgTime * 1.8f + p * 0.33f + i * 0.5f, 1.0f);
                    int sx = cx + (int)(sinf(age * 6.0f + i) * 4.0f) - (int)(age * 10.0f);
                    int sy = 68 - (int)(age * 24.0f);
                    gfx.fillCircleBlend50(sx, sy, 3 + (int)(age * 3.0f), C_WHITE);
                }
                gfx.fillRect(cx - 8, 72, 16, 20, C_BRICK);
                gfx.drawHLine(cx - 8, 78, 16, C_WOOD_DARK);
                gfx.drawHLine(cx - 8, 84, 16, C_WOOD_DARK);
                gfx.drawVLine(cx, 72, 6, C_WOOD_DARK);
                gfx.drawVLine(cx - 4, 78, 6, C_WOOD_DARK);
                gfx.drawVLine(cx + 4, 78, 6, C_WOOD_DARK);
                gfx.fillRect(cx - 10, 69, 20, 4, C_STONE);
                gfx.drawRect(cx - 10, 69, 20, 4, C_OUTLINE);
            }

            // Sprinting / leaping Cat Woman (48x48, scale 1)!
            gfx.fillEllipseShadow((int)_m.px, 92, _m.onGround ? 14 : 8, 3);
            AnimId cAnim = (_outcome == Outcome::LOST) ? ANIM_IDLE : (_m.onGround ? ANIM_RUN : ANIM_SPECIAL);
            uint8_t cFr  = GfxCanvas::animFrame(SPR_CAT_WOMAN, cAnim, _mgTime * 1.9f);
            gfx.drawSpriteFeet(SPR_CAT_WOMAN, cFr, (int)_m.px, (int)_m.py, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 72. MG_P_LASER_POUNCE
        // -----------------------------------------------------------------
        case MG_P_LASER_POUNCE: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Moonlit rooftop terrace deck
            gfx.fillRect(0, 56, CANVAS_W, 50, rgb565BE(26, 24, 46));
            gfx.drawHLine(0, 56, CANVAS_W, C_STONE);
            for (int x = 10; x < CANVAS_W; x += 24) {
                gfx.drawVLine(x, 56, 8, C_STONE_DK);
            }

            // Pounce target ring at (134, 72)
            float dx = _m.ex[0] - (float)CANVAS_CX;
            float dy = _m.ey[0] - 72.0f;
            bool inside = (dx * dx + dy * dy) <= ((_m.valueC + 4.0f) * (_m.valueC + 4.0f));
            int ringR = (int)_m.valueC;
            if (inside) gfx.fillCircleBlend50(CANVAS_CX, 72, ringR, C_EMERALD);
            gfx.drawRingThick(CANVAS_CX, 72, ringR, inside ? 2 : 1, inside ? C_EMERALD : C_GOLD);
            if (inside && _m.step == 0) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 38, "POUNCE!", C_EMERALD, C_OUTLINE, 1);
            }

            // Faint red laser beam coming from upper-right window
            gfx.drawDottedLine(254, 14, (int)_m.ex[0], (int)_m.ey[0], rgb565BE(140, 22, 36), 6);

            // Laser dot motion trail + blazing red core!
            for (int i = 3; i >= 1; --i) {
                gfx.fillCircle((int)_m.ex[i], (int)_m.ey[i], 2, C_CRIMSON);
            }
            gfx.fillCircleBlend50((int)_m.ex[0], (int)_m.ey[0], 7, C_RED_BRIGHT);
            gfx.fillCircle((int)_m.ex[0], (int)_m.ey[0], 3, C_RED_BRIGHT);
            gfx.putPixel((int)_m.ex[0], (int)_m.ey[0], C_WHITE);

            // Cat Woman stalking or pouncing!
            gfx.fillEllipseShadow((int)_m.px, (int)_m.py, 15, 4);
            AnimId cAnim = (_m.step == 1) ? ANIM_ATTACK : ANIM_IDLE;
            uint8_t cFr  = GfxCanvas::animFrame(SPR_CAT_WOMAN, cAnim, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_CAT_WOMAN, cFr, (int)_m.px, (int)_m.py, 1, false);
            break;
        }

        // -----------------------------------------------------------------
        // 73. MG_P_LUTE_STRUM
        // -----------------------------------------------------------------
        case MG_P_LUTE_STRUM: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Pip playing lute on left, Cat Woman listening on right!
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, (_m.actionTimer > 0.0f) ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.2f);
            uint8_t cFr = GfxCanvas::animFrame(SPR_CAT_WOMAN, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            gfx.drawSpriteFeet(SPR_PIP, pFr, 34, 96, 1, false);
            gfx.drawSpriteFeet(SPR_CAT_WOMAN, cFr, 234, 98, 1, true);

            // Translucent musical staff backdrop & 5 golden lines
            gfx.fillRectBlend50(14, 28, 240, 42, C_BLACK);
            gfx.drawRect(14, 28, 240, 42, C_GOLD);
            for (int l = 0; l < 5; ++l) {
                gfx.drawHLine(18, 34 + l * 7, 232, rgb565BE(184, 146, 54));
            }

            // Check if any note is inside the strike bar right now
            bool noteInBar = false;
            for (int i = 0; i < 3; ++i) {
                if (_m.eAlive[i] && fabsf(_m.ex[i] - 72.0f) <= _m.valueA) { noteInBar = true; break; }
            }

            // Glowing vertical strike bar at x = 72!
            uint16_t barCol = (_m.timerB > 0.0f) ? C_RED_BRIGHT :
                              ((_m.actionTimer > 0.0f || noteInBar) ? C_EMERALD : C_GOLD);
            gfx.fillRectBlend50(62, 29, 20, 40, barCol);
            gfx.drawVLine(72, 28, 42, C_WHITE);
            gfx.drawVLine(71, 28, 42, barCol);
            gfx.drawVLine(73, 28, 42, barCol);

            // Floating eighth-notes!
            static const uint16_t NOTE_COLS[3] = { C_CYAN, C_PINK, C_GOLD };
            for (int i = 0; i < 3; ++i) {
                if (!_m.eAlive[i]) continue;
                int nx = (int)_m.ex[i];
                int ny = (int)_m.ey[i];
                bool hot = fabsf(_m.ex[i] - 72.0f) <= _m.valueA;
                uint16_t col = hot ? C_WHITE : NOTE_COLS[_m.eType[i] % 3];
                if (hot) gfx.fillCircleBlend50(nx, ny, 9, C_EMERALD);
                gfx.fillCircle(nx, ny, 4, col);
                gfx.drawCircle(nx, ny, 4, C_OUTLINE);
                gfx.drawVLine(nx + 4, ny - 13, 13, col);
                gfx.drawVLine(nx + 5, ny - 13, 13, col);
                gfx.drawLine(nx + 5, ny - 13, nx + 10, ny - 9, col, 2);
            }

            // 3 musical progress stars along bottom center!
            for (int i = 0; i < 3; ++i) {
                int sx = 114 + i * 20;
                bool done = (i < _m.count);
                gfx.fillCircle(sx, 86, 6, done ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(sx, 86, 6, done ? C_WHITE : C_STONE);
            }
            break;
        }

        default: break;
    }
}
