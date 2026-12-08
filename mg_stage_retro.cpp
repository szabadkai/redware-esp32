#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//  STAGE 7: 9-BIT RETRO FAIRYTALE ARCADE (IDs 74..82 — 9 Microgames!)
// =========================================================================

static float retroStairFloorY(float x) {
    if (x < 54.0f)   return 90.0f;
    if (x < 70.0f)   return 81.0f;
    if (x < 86.0f)   return 72.0f;
    if (x < 102.0f)  return 63.0f;
    if (x <= 130.0f) return 54.0f;
    return 90.0f;
}

bool RedWareGame::initStageRetro() {
    switch (_curMg) {
        case MG_T_BARREL_JUMP: {
            _cmdText    = "JUMP BARREL!";
            _hintText   = "TAP TO JUMP OVER";
            _mgDuration = 4.4f / _speedMult;
            _m.px       = 58.0f;
            _m.py       = 84.0f;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.count    = 2;
            float spd   = 124.0f + _diffLevel * 20.0f;
            float gap   = 146.0f - (_diffLevel - 1) * 8.0f;
            for (int i = 0; i < 2; ++i) {
                _m.ex[i]    = 216.0f + i * gap;
                _m.evx[i]   = -spd;
                _m.eType[i] = 0; // 1 once jumped over cleanly!
            }
            _m.actionTimer = 0.0f; // "+100" arcade pop timer
            return true;
        }
        case MG_T_SPACE_ZAP: {
            _cmdText    = "BLAST UFO!";
            _hintText   = "TAP TO FIRE LASER";
            _mgDuration = 4.2f / _speedMult;
            bool left   = (esp_random() & 1) == 0;
            _m.ex[0]    = left ? 32.0f : 236.0f;           // UFO X
            _m.evx[0]   = (left ? 1.0f : -1.0f) * (142.0f + _diffLevel * 30.0f) * _speedMult;
            _m.step     = 0;                               // 0=ready, 1=bolt flying
            _m.ey[1]    = 80.0f;                           // bolt Y
            _m.cooldown = 0.0f;
            _m.valueA   = 22.0f - (_diffLevel - 1) * 2.0f; // UFO hit half-width
            _m.flagA    = false;                           // UFO destroyed
            return true;
        }
        case MG_T_PONG_SAVE: {
            _cmdText       = "PONG SAVE!";
            _hintText      = "HOLD=UP  RELEASE=DOWN";
            _mgDuration    = 4.6f / _speedMult;
            _m.py          = 54.0f;                        // player paddle Y
            _m.ey[1]       = 54.0f;                        // CPU paddle Y
            _m.valueA      = 28.0f - (_diffLevel - 1) * 3.0f; // paddle height
            _m.ex[0]       = 216.0f;                       // ball X
            _m.ey[0]       = randf(28.0f, 80.0f);          // ball Y
            _m.evx[0]      = -(178.0f + _diffLevel * 22.0f) * _speedMult;
            _m.evy[0]      = ((esp_random() & 1) ? 1.0f : -1.0f) * randf(52.0f, 82.0f) * _speedMult;
            _m.count       = 0;                            // volleys deflected
            _m.targetCount = 2;
            for (int i = 2; i < 5; ++i) { _m.ex[i] = _m.ex[0]; _m.ey[i] = _m.ey[0]; }
            return true;
        }
        case MG_T_FROG_CROSS: {
            _cmdText    = "CROSS ROAD!";
            _hintText   = "HOLD TO HOP UP";
            _mgDuration = 4.4f / _speedMult;
            _m.px       = (float)CANVAS_CX;
            _m.py       = 94.0f;
            float spd0  = (94.0f  + _diffLevel * 18.0f) * _speedMult;
            float spd1  = (102.0f + _diffLevel * 20.0f) * _speedMult;
            float off0  = randf(0.0f, 45.0f);
            float off1  = randf(0.0f, 45.0f);
            // Lane 0 (bottom, y=74, moving LEFT): 2 boars spaced 152px apart
            _m.ex[0] = 44.0f + off0;  _m.ey[0] = 74.0f; _m.evx[0] = -spd0;
            _m.ex[1] = 196.0f + off0; _m.ey[1] = 74.0f; _m.evx[1] = -spd0;
            // Lane 1 (top, y=48, moving RIGHT): 2 wolves spaced 152px apart
            _m.ex[2] = 28.0f + off1;  _m.ey[2] = 48.0f; _m.evx[2] =  spd1;
            _m.ex[3] = 180.0f + off1; _m.ey[3] = 48.0f; _m.evx[3] =  spd1;
            _m.timerA = 0.0f;
            return true;
        }
        case MG_T_BRICK_BOUNCE: {
            _cmdText    = "SMASH BRICK!";
            _hintText   = "TAP IN PADDLE ZONE";
            _mgDuration = 4.2f / _speedMult;
            bool left   = (esp_random() & 1) == 0;
            _m.ex[0]    = left ? 44.0f : 224.0f;
            _m.ey[0]    = 24.0f;
            float flT   = (1.18f - (_diffLevel - 1) * 0.14f) / _speedMult;
            _m.evx[0]   = ((float)CANVAS_CX - _m.ex[0]) / flT;
            _m.evy[0]   = (86.0f - _m.ey[0]) / flT;
            _m.valueA   = 68.0f + (_diffLevel - 1) * 3.0f; // strike zone top Y
            _m.step     = 0;                               // 0=dropping, 1=smashing up
            _m.flagA    = false;                           // brick shattered
            _m.actionTimer = 0.0f;
            return true;
        }
        case MG_T_LUNAR_LAND: {
            _cmdText    = "SOFT LAND!";
            _hintText   = "HOLD TO THRUST SLOW";
            _mgDuration = 4.6f / _speedMult;
            _m.px       = (float)CANVAS_CX;
            _m.py       = 18.0f;
            _m.pvy      = 16.0f + (_diffLevel - 1) * 6.0f;
            _m.flagA    = false;                           // safely landed
            _m.flagB    = false;                           // crashed
            return true;
        }
        case MG_T_DUCK_BLASTER: {
            _cmdText    = "ZAP BIRD!";
            _hintText   = "TAP IN CROSSHAIR";
            _mgDuration = 4.2f / _speedMult;
            _m.valueA   = -1.0f;                           // parametric -1..+1 (0 = dead center!)
            _m.valueB   = (esp_random() & 1) ? 1.0f : -1.0f; // horiz dir
            _m.valueC   = (esp_random() & 1) ? 1.0f : -1.0f; // vert dir
            _m.valueD   = 21.0f - (_diffLevel - 1) * 2.5f; // reticle radius
            _m.count    = 2;                               // arcade ammo shells
            _m.flagA    = false;                           // zapped
            _m.actionTimer = 0.0f;
            return true;
        }
        case MG_T_PAC_CHOMP: {
            _cmdText    = "CHOMP GHOST!";
            _hintText   = "TAP WHEN GHOST BLUE!";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 50.0f;                           // Red X
            _m.ex[0]    = 18.0f;                           // Ghost X chasing right behind!
            _m.valueA   = 168.0f;                          // Power Pellet X
            _m.step     = 0;                               // 0=chase, 1=ghost edible blue!, 2=chomped!
            _m.timerA   = (0.94f - (_diffLevel - 1) * 0.16f) / (0.85f + 0.15f * _speedMult);
            _m.flagA    = false;                           // pellet eaten
            return true;
        }
        case MG_T_FLAGPOLE_GRAB: {
            _cmdText    = "GRAB TOP!!";
            _hintText   = "TAP ON TOP STEP";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 12.0f;
            _m.py       = 90.0f;
            _m.pvx      = 104.0f;
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.valueA   = 50.0f - (_diffLevel - 1) * 4.0f; // top-half win cutoff Y
            _m.flagA    = false;                           // grabbed flagpole
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateStageRetro(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 74. MG_T_BARREL_JUMP (Donkey Kong Homage)
        // -----------------------------------------------------------------
        case MG_T_BARREL_JUMP: {
            const float girderY = 84.0f;
            float dtSim = dt * _speedMult;
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed && _m.onGround) {
                _m.pvy      = -240.0f;
                _m.onGround = false;
                spawnBurst(_m.px, girderY, 8, C_CYAN, C_WHITE, 20.0f, 65.0f, true, 1);
            }
            if (!_m.onGround) {
                _m.pvy += 820.0f * dtSim;
                _m.py  += _m.pvy * dtSim;
                if (_m.py >= girderY) {
                    _m.py = girderY; _m.pvy = 0.0f; _m.onGround = true;
                    spawnBurst(_m.px, girderY, 5, C_GOLD, C_WHITE, 15.0f, 45.0f, true, 1);
                }
            }

            bool anyAhead = false;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i] += _m.evx[i] * dtSim;
                if (_m.ex[i] > 14.0f) anyAhead = true;
                if (fabsf(_m.ex[i] - _m.px) < 11.0f && _m.py > 70.0f) {
                    spawnBurst(_m.px, _m.py - 10.0f, 24, C_AMBER, C_CRIMSON, 45.0f, 130.0f, true, 2);
                    resolveOutcome(false, "SMASHED!!");
                    return;
                }
                if (_m.eType[i] == 0 && _m.ex[i] < _m.px - 10.0f) {
                    _m.eType[i] = 1;
                    _m.actionTimer = 0.45f;
                    spawnBurst(_m.px, _m.py - 20.0f, 8, C_GOLD, C_EMERALD, 20.0f, 60.0f, false, 1);
                }
            }
            if (!anyAhead || _mgTime >= _mgDuration) {
                resolveOutcome(true, "25M CLEAR!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 75. MG_T_SPACE_ZAP (Space Invaders Homage)
        // -----------------------------------------------------------------
        case MG_T_SPACE_ZAP: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            _m.ex[0] += _m.evx[0] * dt;
            if (_m.ex[0] > 242.0f) { _m.ex[0] = 242.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
            if (_m.ex[0] < 26.0f)  { _m.ex[0] = 26.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }

            if (_m.step == 0) {
                if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                    _m.step  = 1;
                    _m.ey[1] = 80.0f;
                    addShake(1.8f);
                    spawnBurst(CANVAS_CX, 80.0f, 8, C_CYAN, C_WHITE, 25.0f, 70.0f, false, 1);
                }
            } else if (_m.step == 1) {
                _m.ey[1] -= 720.0f * _speedMult * dt;
                if (_m.ey[1] <= 34.0f && _m.ey[1] >= 12.0f) {
                    if (fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueA) {
                        _m.flagA = true;
                        addHitstop(0.07f);
                        addShake(4.0f);
                        spawnBurst(_m.ex[0], 26.0f, 34, C_EMERALD, C_GOLD, 55.0f, 160.0f, false, 2);
                        resolveOutcome(true, "UFO ZAPPED!");
                        return;
                    }
                }
                if (_m.ey[1] < 4.0f) {
                    _m.step     = 0;
                    _m.cooldown = 0.28f / _speedMult;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "INVADED!");
            break;
        }

        // -----------------------------------------------------------------
        // 76. MG_T_PONG_SAVE (Classic Pong Homage)
        // -----------------------------------------------------------------
        case MG_T_PONG_SAVE: {
            float halfPad = _m.valueA * 0.5f;
            float padSpd  = 148.0f * _speedMult;
            if (in.down) _m.py -= padSpd * dt;
            else         _m.py += padSpd * dt;
            _m.py = clampf(_m.py, 14.0f + halfPad, 94.0f - halfPad);

            // Shift ball trail
            for (int i = 4; i > 2; --i) { _m.ex[i] = _m.ex[i - 1]; _m.ey[i] = _m.ey[i - 1]; }
            _m.ex[2] = _m.ex[0]; _m.ey[2] = _m.ey[0];

            // Move ball
            _m.ex[0] += _m.evx[0] * dt;
            _m.ey[0] += _m.evy[0] * dt;
            if (_m.ey[0] < 15.0f) { _m.ey[0] = 15.0f; _m.evy[0] =  fabsf(_m.evy[0]); }
            if (_m.ey[0] > 93.0f) { _m.ey[0] = 93.0f; _m.evy[0] = -fabsf(_m.evy[0]); }

            // Right CPU paddle tracks ball smoothly
            float cpuMax = 175.0f * _speedMult * dt;
            _m.ey[1] += clampf(_m.ey[0] - _m.ey[1], -cpuMax, cpuMax);
            _m.ey[1]  = clampf(_m.ey[1], 24.0f, 84.0f);

            // Player left paddle collision (x = 32)
            if (_m.ex[0] <= 34.0f && _m.ex[0] >= 22.0f && _m.evx[0] < 0.0f) {
                if (fabsf(_m.ey[0] - _m.py) <= halfPad + 5.5f) {
                    _m.ex[0]  = 34.0f;
                    _m.evx[0] = fabsf(_m.evx[0]) * 1.14f;
                    _m.evy[0] += (_m.ey[0] - _m.py) * 3.0f;
                    _m.evy[0]  = clampf(_m.evy[0], -105.0f * _speedMult, 105.0f * _speedMult);
                    _m.count++;
                    addShake(2.2f);
                    spawnBurst(34.0f, _m.ey[0], 14, C_EMERALD, C_CYAN, 30.0f, 95.0f, false, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.06f);
                        resolveOutcome(true, "2X VOLLEY!");
                        return;
                    }
                }
            }
            if (_m.ex[0] < 10.0f) {
                resolveOutcome(false, "MISSED BALL!");
                return;
            }

            // CPU right paddle bounce (x = 236)
            if (_m.ex[0] >= 234.0f && _m.evx[0] > 0.0f) {
                _m.ex[0]  = 234.0f;
                _m.evx[0] = -fabsf(_m.evx[0]);
                spawnBurst(234.0f, _m.ey[0], 8, C_CRIMSON, C_GOLD, 25.0f, 70.0f, false, 1);
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(_m.count >= 1, _m.count >= 1 ? "NICE SAVE!" : "TOO SLOW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 77. MG_T_FROG_CROSS (Frogger Homage)
        // -----------------------------------------------------------------
        case MG_T_FROG_CROSS: {
            if (in.down) {
                _m.py     -= 78.0f * _speedMult * dt;
                _m.timerA += dt;
            }
            for (int i = 0; i < 4; ++i) {
                _m.ex[i] += _m.evx[i] * dt;
                if (_m.evx[i] < 0.0f && _m.ex[i] < -20.0f) _m.ex[i] += 304.0f;
                if (_m.evx[i] > 0.0f && _m.ex[i] > 284.0f) _m.ex[i] -= 304.0f;

                float dx = fabsf(_m.ex[i] - _m.px);
                float dy = fabsf((_m.ey[i] - 9.0f) - (_m.py - 10.0f));
                if (dx < 14.0f && dy < 10.0f) {
                    spawnBurst(_m.px, _m.py - 10.0f, 24, C_CRIMSON, C_GOLD, 45.0f, 130.0f, true, 2);
                    resolveOutcome(false, "SPLAT!!");
                    return;
                }
            }
            if (_m.py <= 26.0f) {
                _m.py = 24.0f;
                addHitstop(0.06f);
                spawnBurst(_m.px, 22.0f, 28, C_EMERALD, C_GOLD, 40.0f, 130.0f, true, 2);
                resolveOutcome(true, "SAFE BANK!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "STUCK!");
            break;
        }

        // -----------------------------------------------------------------
        // 78. MG_T_BRICK_BOUNCE (Breakout Homage)
        // -----------------------------------------------------------------
        case MG_T_BRICK_BOUNCE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.step == 0) {
                _m.ex[0] += _m.evx[0] * dt;
                _m.ey[0] += _m.evy[0] * dt;
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.actionTimer = 0.22f;
                    if (_m.ey[0] >= _m.valueA && _m.ey[0] <= 95.0f) {
                        _m.step   = 1;
                        _m.evx[0] = ((float)CANVAS_CX - _m.ex[0]) * 5.0f;
                        _m.evy[0] = -360.0f * _speedMult;
                        addHitstop(0.045f);
                        addShake(3.0f);
                        spawnBurst(_m.ex[0], 86.0f, 18, C_CYAN, C_GOLD, 35.0f, 110.0f, false, 2);
                        return;
                    } else {
                        resolveOutcome(false, "TOO EARLY!");
                        return;
                    }
                }
                if (_m.ey[0] > 97.0f) {
                    resolveOutcome(false, "DROPPED IT!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.ex[0] += _m.evx[0] * dt;
                _m.ey[0] += _m.evy[0] * dt;
                spawnBurst(_m.ex[0], _m.ey[0], 1, C_GOLD, C_WHITE, 8.0f, 22.0f, false, 1);
                if (_m.ey[0] <= 29.0f) {
                    _m.flagA = true;
                    addHitstop(0.07f);
                    addShake(4.5f);
                    addFlash(C_GOLD, 0.06f);
                    spawnBurst(CANVAS_CX, 24.0f, 36, C_GOLD, C_PINK, 60.0f, 175.0f, true, 2);
                    resolveOutcome(true, "BRICK SMASH!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 79. MG_T_LUNAR_LAND (Lunar Lander Homage)
        // -----------------------------------------------------------------
        case MG_T_LUNAR_LAND: {
            float grav = (66.0f + _diffLevel * 11.0f) * _speedMult;
            float acc  = in.down ? (grav - 154.0f * _speedMult) : grav;
            _m.pvy += acc * dt;
            _m.pvy  = clampf(_m.pvy, -40.0f, 125.0f);
            _m.py  += _m.pvy * dt;
            if (_m.py < 14.0f) { _m.py = 14.0f; if (_m.pvy < 0.0f) _m.pvy = 0.0f; }

            if (in.down && (esp_random() % 2) == 0) {
                spawnBurst(_m.px, _m.py + 14.0f, 1, C_GOLD, C_ORANGE, 12.0f, 36.0f, false, 1);
            }

            if (_m.py >= 76.0f) {
                _m.py = 76.0f;
                if (_m.pvy < 48.0f) {
                    _m.flagA = true;
                    _m.pvy   = 0.0f;
                    addHitstop(0.06f);
                    spawnBurst(_m.px, 86.0f, 28, C_EMERALD, C_GOLD, 40.0f, 125.0f, true, 2);
                    resolveOutcome(true, "EAGLE LANDED!");
                } else {
                    _m.flagB = true;
                    addShake(6.0f);
                    spawnBurst(_m.px, 82.0f, 38, C_ORANGE, C_CRIMSON, 60.0f, 175.0f, true, 2);
                    resolveOutcome(false, "CRASHED!!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "OUT OF FUEL!");
            break;
        }

        // -----------------------------------------------------------------
        // 80. MG_T_DUCK_BLASTER (Duck Hunt Homage)
        // -----------------------------------------------------------------
        case MG_T_DUCK_BLASTER: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            float spd = (0.92f + _diffLevel * 0.22f) * _speedMult;
            _m.valueA += spd * dt;
            if (_m.valueA > 1.08f) {
                _m.valueA = -1.08f;
                _m.valueB = -_m.valueB;
                _m.valueC = (esp_random() & 1) ? 1.0f : -1.0f;
            }
            float bx = (float)CANVAS_CX + _m.valueA * 112.0f * _m.valueB;
            float by = 48.0f + _m.valueA * 32.0f * _m.valueC;

            if (_mgTime > 0.18f && in.justPressed && _m.count > 0) {
                _m.count--;
                _m.actionTimer = 0.14f;
                addFlash(C_WHITE, 0.04f);
                addShake(2.5f);
                float dx = bx - (float)CANVAS_CX;
                float dy = by - 48.0f;
                if (sqrtf(dx * dx + dy * dy) <= _m.valueD + 4.0f) {
                    _m.flagA = true;
                    addHitstop(0.07f);
                    spawnBurst(bx, by, 30, C_CYAN, C_GOLD, 50.0f, 145.0f, true, 2);
                    resolveOutcome(true, "ZAPPED!!");
                    return;
                }
                if (_m.count <= 0) {
                    resolveOutcome(false, "OUT OF AMMO!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "FLEW AWAY!");
            break;
        }

        // -----------------------------------------------------------------
        // 81. MG_T_PAC_CHOMP (Pac-Man Homage)
        // -----------------------------------------------------------------
        case MG_T_PAC_CHOMP: {
            if (_m.step == 0) {
                float runSpd = (78.0f + _diffLevel * 14.0f) * _speedMult;
                _m.px    += runSpd * dt;
                _m.ex[0]  = _m.px - 36.0f;
                if (_mgTime > 0.20f && in.justPressed) {
                    resolveOutcome(false, "NOT BLUE YET!");
                    return;
                }
                if (_m.px >= _m.valueA) {
                    _m.step  = 1;
                    _m.flagA = true;
                    addFlash(C_CYAN, 0.06f);
                    addShake(2.8f);
                    spawnBurst(_m.valueA, 54.0f, 20, C_GOLD, C_CYAN, 35.0f, 105.0f, false, 2);
                }
            } else if (_m.step == 1) {
                // Scared blue ghost flees left!
                _m.ex[0] -= (48.0f + _diffLevel * 12.0f) * _speedMult * dt;
                _m.timerA -= dt;
                if (in.justPressed) {
                    _m.step = 2;
                    _m.px   = _m.ex[0] - 10.0f;
                    addHitstop(0.08f);
                    addShake(4.0f);
                    spawnBurst(_m.ex[0], 54.0f, 32, C_CYAN, C_GOLD, 50.0f, 150.0f, false, 2);
                    resolveOutcome(true, "WAKA CHOMP!");
                    return;
                }
                if (_m.timerA <= 0.0f || _m.ex[0] < 12.0f || _mgTime >= _mgDuration) {
                    resolveOutcome(false, "GHOST ESCAPED!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 82. MG_T_FLAGPOLE_GRAB (Super Mario Homage)
        // -----------------------------------------------------------------
        case MG_T_FLAGPOLE_GRAB: {
            float dtSim = dt * _speedMult;
            _m.px += _m.pvx * dtSim;

            if (_m.onGround) {
                float fy = retroStairFloorY(_m.px);
                if (fy <= _m.py + 2.0f) {
                    _m.py  = fy;
                    _m.pvy = 0.0f;
                } else {
                    _m.onGround = false;
                    _m.pvy      = 0.0f;
                }
            }

            if (_mgTime > 0.14f && in.justPressed && _m.onGround) {
                _m.onGround = false;
                _m.pvy      = -195.0f;
                spawnBurst(_m.px, _m.py, 10, C_GOLD, C_WHITE, 25.0f, 75.0f, true, 1);
            }

            if (!_m.onGround) {
                _m.pvy += 460.0f * dtSim;
                _m.py  += _m.pvy * dtSim;
                if (_m.py < 22.0f) { _m.py = 22.0f; if (_m.pvy < 0.0f) _m.pvy = 0.0f; }
                float fy = retroStairFloorY(_m.px);
                if (_m.pvy > 0.0f && _m.py >= fy) {
                    _m.py       = fy;
                    _m.pvy      = 0.0f;
                    _m.onGround = true;
                }
            }

            if (_m.px >= 182.0f) {
                _m.px    = 182.0f;
                _m.flagA = true;
                if (_m.py <= _m.valueA) {
                    addHitstop(0.07f);
                    addShake(3.5f);
                    spawnBurst(186.0f, _m.py, 26, C_GOLD, C_EMERALD, 45.0f, 135.0f, true, 2);
                    spawnBurst(234.0f, 34.0f, 18, C_RED_BRIGHT, C_CYAN, 40.0f, 110.0f, true, 2);
                    resolveOutcome(true, "1-UP TOP!!");
                } else {
                    resolveOutcome(false, "TOO LOW!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageRetro(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 74. MG_T_BARREL_JUMP
        // -----------------------------------------------------------------
        case MG_T_BARREL_JUMP: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Neon cyan pixel ladder on left
            gfx.drawVLine(18, 22, 62, C_CYAN);
            gfx.drawVLine(28, 22, 62, C_CYAN);
            for (int y = 26; y < 84; y += 8) gfx.drawHLine(18, y, 11, C_CYAN);

            // Iconic Donkey Kong crimson/pink steel truss girder!
            gfx.fillRect(6, 84, 256, 3, C_RED_BRIGHT);
            gfx.fillRect(6, 93, 256, 3, C_CRIMSON);
            for (int x = 10; x < 254; x += 14) {
                gfx.drawLine(x, 86, x + 7, 93, C_PINK, 1);
                gfx.drawLine(x + 7, 93, x + 14, 86, C_PINK, 1);
            }

            // Stacked spare barrels behind Wolf
            for (int s = 0; s < 2; ++s) {
                gfx.fillRoundedRect(244, 70 - s * 12, 14, 12, C_AMBER);
                gfx.drawRect(244, 70 - s * 12, 14, 12, C_WOOD_DARK);
                gfx.drawHLine(245, 76 - s * 12, 12, C_GOLD);
            }

            // Big Bad Wolf tossing barrels on right!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_ATTACK, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_WOLF, wFr, 226, 84, 2, true);

            // Rolling wooden barrels!
            for (int i = 0; i < _m.count; ++i) {
                int bx = (int)_m.ex[i], by = 76;
                gfx.fillCircle(bx, by, 8, C_AMBER);
                gfx.drawCircle(bx, by, 8, C_GOLD);
                float rot = -_mgTime * 11.0f * _speedMult + i * 2.0f;
                int rx = (int)(cosf(rot) * 5.0f), ry = (int)(sinf(rot) * 5.0f);
                gfx.drawLine(bx - rx, by - ry, bx + rx, by + ry, C_WOOD_DARK, 2);
                gfx.drawLine(bx - ry, by + rx, bx + ry, by - rx, C_WOOD_DARK, 1);
                gfx.fillCircle(bx, by, 2, C_GOLD);
            }

            // Red jumping!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_m.onGround ? ANIM_RUN : ANIM_SPECIAL);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            if (_m.actionTimer > 0.0f) {
                gfx.drawTextOutlinedCentered((int)_m.px, (int)_m.py - 32, "+100", C_GOLD, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 75. MG_T_SPACE_ZAP
        // -----------------------------------------------------------------
        case MG_T_SPACE_ZAP: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Retro arcade pixel bunker shields left & right
            for (int b = 0; b < 2; ++b) {
                int bx = (b == 0) ? 56 : 192;
                gfx.fillRoundedRect(bx, 74, 24, 12, C_EMERALD);
                gfx.fillRect(bx + 6, 81, 12, 6, C_BLACK);
            }

            // Red cheering next to cannon
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 28, 96, 1, false);

            // Dotted laser alignment line
            bool aligned = (!_m.flagA && fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueA);
            gfx.drawDottedLine(CANVAS_CX, 28, CANVAS_CX, 80, aligned ? C_GOLD : rgb565BE(32, 76, 92), 4);
            if (aligned && _outcome == Outcome::PENDING) {
                gfx.drawRingThick(CANVAS_CX, 26, 16, 1, C_GOLD);
            }

            // Gliding Neon UFO!
            if (!_m.flagA) {
                MgScenes::drawUfo(gfx, (int)_m.ex[0], 26, _mgTime);
            }

            // Blazing neon laser bolt!
            if (_m.step == 1) {
                int by = (int)_m.ey[1];
                gfx.fillRect(CANVAS_CX - 2, by, 5, 18, C_CYAN);
                gfx.fillRect(CANVAS_CX - 1, by, 3, 16, C_WHITE);
            }

            // Classic neon green Space Invaders turret at (134, 88)!
            gfx.fillRect(CANVAS_CX - 14, 88, 28, 7, C_EMERALD);
            gfx.fillRect(CANVAS_CX - 9,  84, 18, 5, C_EMERALD);
            gfx.fillRect(CANVAS_CX - 2,  79, 5,  6, C_CYAN);
            gfx.drawHLine(CANVAS_CX - 12, 89, 24, C_WHITE);
            if (_m.cooldown > 0.0f) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 66, "RELOAD", C_AMBER, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 76. MG_T_PONG_SAVE
        // -----------------------------------------------------------------
        case MG_T_PONG_SAVE: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Neon top & bottom court rails + dashed center net
            gfx.fillRect(12, 10, 244, 3, C_CYAN);
            gfx.fillRect(12, 95, 244, 3, C_CYAN);
            for (int y = 16; y < 94; y += 8) {
                gfx.fillRect(CANVAS_CX - 1, y, 2, 4, rgb565BE(44, 96, 128));
            }

            // Retro volley score readout
            char sc[16];
            snprintf(sc, sizeof(sc), "SAVES %d/2", _m.count);
            gfx.drawTextOutlinedCentered(CANVAS_CX, 16, sc, C_GOLD, C_OUTLINE, 1);

            // Left player paddle (neon emerald)
            int ph = (int)_m.valueA;
            int py0 = (int)_m.py - ph / 2;
            gfx.fillRect(24, py0, 6, ph, C_EMERALD);
            gfx.drawVLine(28, py0 + 1, ph - 2, C_WHITE);
            // Tiny directional arrow on paddle
            int arrowY = _btnDownVisual ? (py0 - 5) : (py0 + ph + 3);
            gfx.fillCircle(27, arrowY, 2, C_GOLD);

            // Right CPU paddle (neon crimson)
            int cpy0 = (int)_m.ey[1] - 13;
            gfx.fillRect(238, cpy0, 6, 26, C_CRIMSON);
            gfx.drawVLine(239, cpy0 + 1, 24, C_PINK);

            // Retro square Pong ball + glowing trail!
            for (int i = 4; i >= 2; --i) {
                gfx.fillRect((int)_m.ex[i] - 2, (int)_m.ey[i] - 2, 4, 4, rgb565BE(120, 100, 32));
            }
            gfx.fillRect((int)_m.ex[0] - 3, (int)_m.ey[0] - 3, 7, 7, C_GOLD);
            gfx.fillRect((int)_m.ex[0] - 1, (int)_m.ey[0] - 1, 3, 3, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 77. MG_T_FROG_CROSS
        // -----------------------------------------------------------------
        case MG_T_FROG_CROSS: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Top neon emerald GOAL bank
            gfx.fillRect(6, 8, 256, 20, rgb565BE(18, 88, 46));
            gfx.drawHLine(6, 28, 256, C_EMERALD);
            gfx.drawTextOutlinedCentered(CANVAS_CX, 14, "GOAL BANK", C_GOLD, C_OUTLINE, 1);

            // Dark arcade highway + neon median & direction arrows
            gfx.fillRect(6, 29, 256, 51, rgb565BE(14, 14, 24));
            for (int x = 14; x < 256; x += 22) {
                gfx.fillRect(x, 54, 12, 2, C_GOLD);
            }
            gfx.drawHLine(6, 80, 256, C_VIOLET);
            gfx.fillRect(6, 81, 256, 19, rgb565BE(28, 16, 48));

            // Zooming lane enemies (Boars left in bottom lane, Wolves right in top lane)
            for (int i = 0; i < 4; ++i) {
                bool isBoar = (i < 2);
                SpriteId sp = isBoar ? SPR_BOAR : SPR_WOLF;
                bool flip   = isBoar; // Boars face left, Wolves face right
                uint8_t fr  = GfxCanvas::animFrame(sp, ANIM_RUN, _mgTime * 2.4f);
                int ex = (int)_m.ex[i], ey = (int)_m.ey[i];
                // Retro neon headlight beam
                int dir = isBoar ? -1 : 1;
                gfx.fillTriangle(ex + dir * 10, ey - 8, ex + dir * 24, ey - 14, ex + dir * 24, ey - 2, C_GOLD, true);
                gfx.drawSpriteFeet(sp, fr, ex, ey, 1, flip);
            }

            // Red hopping upward!
            int hopOff = _btnDownVisual ? (int)(fabsf(sinf(_m.timerA * 18.0f)) * 4.0f) : 0;
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_btnDownVisual ? ANIM_RUN : ANIM_IDLE);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py - hopOff, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 78. MG_T_BRICK_BOUNCE
        // -----------------------------------------------------------------
        case MG_T_BRICK_BOUNCE: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Dim ghost outlines of already-cleared arcade bricks
            for (int row = 0; row < 2; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (row == 0 && col == 2) continue; // center is the last live brick!
                    gfx.drawRect(14 + col * 49, 16 + row * 15, 44, 11, rgb565BE(22, 34, 52));
                }
            }

            // Last radiant pulsing MASTER BRICK at (112, 16, 44, 12)!
            if (!_m.flagA) {
                bool pulse = (((int)(_mgTime * 10.0f)) & 1) == 0;
                gfx.fillRectBlend50(108, 12, 52, 20, C_GOLD);
                gfx.fillRect(112, 16, 44, 12, pulse ? C_GOLD : C_PINK);
                gfx.fillRect(115, 18, 38, 4, C_WHITE);
                gfx.drawRect(112, 16, 44, 12, C_WHITE);
            }

            // Paddle strike zone box
            bool inZone = (_m.step == 0 && _m.ey[0] >= _m.valueA && _m.ey[0] <= 95.0f);
            int zTop = (int)_m.valueA;
            if (inZone) gfx.fillRectBlend50(102, zTop, 64, 92 - zTop, C_EMERALD);
            gfx.drawRect(102, zTop, 64, 92 - zTop, inZone ? C_EMERALD : rgb565BE(44, 88, 96));
            if (inZone) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, zTop - 11, "SMASH!", C_EMERALD, C_OUTLINE, 1);
            }

            // Neon Breakout Paddle!
            int swingUp = (_m.actionTimer > 0.0f) ? 5 : 0;
            gfx.fillRoundedRect(106, 86 - swingUp, 56, 7, C_CYAN);
            gfx.fillRect(112, 87 - swingUp, 44, 2, C_WHITE);
            gfx.fillRect(106, 86 - swingUp, 8, 7, C_CRIMSON);
            gfx.fillRect(154, 86 - swingUp, 8, 7, C_CRIMSON);

            // Glowing energy ball!
            int bx = (int)_m.ex[0], by = (int)_m.ey[0];
            gfx.fillCircleBlend50(bx, by, 7, (_m.step == 1) ? C_GOLD : C_CYAN);
            gfx.fillCircle(bx, by, 4, (_m.step == 1) ? C_WHITE : C_GOLD);
            gfx.putPixel(bx - 1, by - 1, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 79. MG_T_LUNAR_LAND
        // -----------------------------------------------------------------
        case MG_T_LUNAR_LAND: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Vector-style lunar mountain terrain left & right
            gfx.fillTriangle(6, 98, 42, 62, 92, 98, rgb565BE(34, 40, 58));
            gfx.fillTriangle(176, 98, 226, 56, 262, 98, rgb565BE(34, 40, 58));
            gfx.drawLine(6, 98, 42, 62, C_STONE, 1);
            gfx.drawLine(42, 62, 92, 98, C_STONE, 1);
            gfx.drawLine(176, 98, 226, 56, C_STONE, 1);
            gfx.drawLine(226, 56, 262, 98, C_STONE, 1);
            gfx.fillRect(6, 92, 256, 10, rgb565BE(40, 44, 62));

            // Glowing Lunar Landing Pad at (104, 88, 60, 4)!
            bool safeSpd = (_m.pvy < 48.0f);
            uint16_t padCol = safeSpd ? C_EMERALD : C_RED_BRIGHT;
            gfx.fillRect(104, 88, 60, 5, padCol);
            gfx.drawHLine(104, 88, 60, C_WHITE);
            // Blinking pad beacons
            bool blink = (((int)(_mgTime * 10.0f)) & 1) == 0;
            gfx.fillCircle(104, 86, 2, blink ? C_WHITE : padCol);
            gfx.fillCircle(164, 86, 2, blink ? C_WHITE : padCol);

            // Vertical speed HUD gauge (left & right)
            char spdBuf[16];
            snprintf(spdBuf, sizeof(spdBuf), "SPD:%02d", (int)clampf(_m.pvy, 0.0f, 99.0f));
            gfx.drawTextOutlined(14, 24, spdBuf, padCol, C_OUTLINE, 1);
            gfx.drawTextOutlined(14, 35, safeSpd ? "SAFE!" : "TOO FAST!", padCol, C_OUTLINE, 1);

            // Right speed meter bar
            float sp01 = clampf(_m.pvy / 96.0f, 0.0f, 1.0f);
            MgScenes::drawMeterBar(gfx, 198, 24, 52, 10, sp01, padCol);
            gfx.drawVLine(198 + 26, 22, 14, C_WHITE); // 48-speed safe mark!

            // Lander (or fiery crash crater!)
            if (!_m.flagB) {
                MgScenes::drawLander(gfx, (int)_m.px, (int)_m.py, _btnDownVisual && _outcome == Outcome::PENDING);
            } else {
                gfx.fillCircle((int)_m.px, 84, 12, C_ORANGE);
                gfx.fillCircle((int)_m.px, 84, 6, C_GOLD);
                gfx.drawTextOutlinedCentered((int)_m.px, 60, "BOOM!", C_RED_BRIGHT, C_OUTLINE, 2);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 80. MG_T_DUCK_BLASTER
        // -----------------------------------------------------------------
        case MG_T_DUCK_BLASTER: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Retro Duck Hunt neon green pixel grass & tree silhouette!
            gfx.fillRect(20, 56, 8, 26, C_WOOD);
            gfx.fillCircle(24, 48, 12, rgb565BE(22, 118, 48));
            for (int x = 6; x < 262; x += 16) {
                gfx.fillTriangle(x, 96, x + 8, 76, x + 16, 96, C_GRASS);
            }
            gfx.fillRect(6, 90, 256, 12, rgb565BE(28, 96, 40));

            // Laughing Wolf peeking from bushes on fail!
            if (_outcome == Outcome::LOST) {
                uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE, _mgTime * 2.0f);
                gfx.drawSpriteFeet(SPR_WOLF, wFr, CANVAS_CX, 92, 1, false);
            }

            // Flying pixel crow/duck!
            float bx = (float)CANVAS_CX + _m.valueA * 112.0f * _m.valueB;
            float by = 48.0f + _m.valueA * 32.0f * _m.valueC;
            float dx = bx - (float)CANVAS_CX, dy = by - 48.0f;
            bool inCross = (sqrtf(dx * dx + dy * dy) <= _m.valueD + 4.0f);

            if (!_m.flagA) {
                uint8_t cFr = GfxCanvas::animFrame(SPR_CROW, ANIM_RUN, _mgTime * 3.0f);
                gfx.drawSprite(SPR_CROW, cFr, (int)bx, (int)by, 1, _m.valueB < 0.0f,
                               inCross ? TINT_GOLD : TINT_CYAN);
            } else {
                gfx.drawTextOutlinedCentered((int)bx, (int)by - 4, "+500", C_GOLD, C_OUTLINE, 1);
            }

            // Glowing neon crosshair reticle at (134, 48)!
            int r = (int)_m.valueD;
            uint16_t retCol = (_m.actionTimer > 0.0f) ? C_WHITE : (inCross ? C_EMERALD : C_RED_BRIGHT);
            gfx.drawRingThick(CANVAS_CX, 48, r, inCross ? 2 : 1, retCol);
            gfx.drawHLine(CANVAS_CX - r - 6, 48, 10, retCol);
            gfx.drawHLine(CANVAS_CX + r - 3, 48, 10, retCol);
            gfx.drawVLine(CANVAS_CX, 48 - r - 6, 10, retCol);
            gfx.drawVLine(CANVAS_CX, 48 + r - 3, 10, retCol);
            gfx.fillCircle(CANVAS_CX, 48, 2, retCol);

            // Ammo shell icons bottom-left
            gfx.drawText(14, 92, "SHOT:", C_CREAM, 1, false);
            for (int i = 0; i < 2; ++i) {
                gfx.fillRect(48 + i * 9, 91, 5, 8, (i < _m.count) ? C_GOLD : C_STONE_DK);
                gfx.fillRect(48 + i * 9, 91, 5, 3, (i < _m.count) ? C_RED_BRIGHT : C_STONE_DK);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 81. MG_T_PAC_CHOMP
        // -----------------------------------------------------------------
        case MG_T_PAC_CHOMP: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Glowing royal-blue Pac-Man maze walls!
            uint16_t wallCol = rgb565BE(44, 108, 255);
            gfx.drawRect(8, 10, 86, 18, wallCol);
            gfx.drawRect(174, 10, 86, 18, wallCol);
            gfx.drawRect(8, 80, 86, 18, wallCol);
            gfx.drawRect(174, 80, 86, 18, wallCol);
            gfx.drawHLine(6, 34, 256, wallCol);
            gfx.drawHLine(6, 36, 256, C_CYAN);
            gfx.drawHLine(6, 72, 256, C_CYAN);
            gfx.drawHLine(6, 74, 256, wallCol);

            // Pac-dots along corridor!
            for (int x = 22; x < 248; x += 18) {
                if (fabsf((float)x - _m.valueA) < 10.0f) continue;
                if ((float)x > _m.px && !_m.flagA) {
                    gfx.fillRect(x - 1, 53, 3, 3, C_CREAM);
                }
            }

            // Giant flashing Power Pellet!
            if (!_m.flagA) {
                bool flash = (((int)(_mgTime * 10.0f)) & 1) == 0;
                gfx.fillCircleBlend50((int)_m.valueA, 54, 10, C_GOLD);
                gfx.fillCircle((int)_m.valueA, 54, flash ? 6 : 4, flash ? C_WHITE : C_GOLD);
            }

            // Iconic pixel Pac-Man Ghost!
            int gx = (int)_m.ex[0], gy = 54;
            if (_m.step < 2) {
                bool edible = (_m.step == 1);
                bool warnFlash = (edible && _m.timerA < 0.25f && (((int)(_mgTime * 18.0f)) & 1) == 0);
                uint16_t gCol = !edible ? C_RED_BRIGHT : (warnFlash ? C_WHITE : rgb565BE(38, 86, 255));
                gfx.fillCircle(gx, gy - 3, 9, gCol);
                gfx.fillRect(gx - 9, gy - 3, 19, 10, gCol);
                // Animated wavy ghost feet
                int w = ((int)(_mgTime * 10.0f)) & 1;
                for (int k = -7; k <= 6; k += 5) {
                    gfx.fillCircle(gx + k + w, gy + 7, 2, gCol);
                }
                if (edible) {
                    uint16_t faceCol = warnFlash ? C_CRIMSON : C_CREAM;
                    gfx.fillRect(gx - 4, gy - 4, 2, 2, faceCol);
                    gfx.fillRect(gx + 3, gy - 4, 2, 2, faceCol);
                    gfx.drawLine(gx - 5, gy + 2, gx - 2, gy, faceCol, 1);
                    gfx.drawLine(gx - 2, gy, gx + 2, gy + 2, faceCol, 1);
                    gfx.drawLine(gx + 2, gy + 2, gx + 5, gy, faceCol, 1);
                    gfx.drawTextOutlinedCentered(gx, 16, "CHOMP!", C_CYAN, C_OUTLINE, 1);
                } else {
                    // Fierce chasing white eyes looking right!
                    gfx.fillCircle(gx - 3, gy - 4, 3, C_WHITE);
                    gfx.fillCircle(gx + 4, gy - 4, 3, C_WHITE);
                    gfx.fillCircle(gx - 2, gy - 4, 1, C_BLACK);
                    gfx.fillCircle(gx + 5, gy - 4, 1, C_BLACK);
                }
            } else {
                // Chomped! Classic retreating eyes + "200" popup
                gfx.fillCircle(gx - 3, gy - 3, 3, C_WHITE);
                gfx.fillCircle(gx + 4, gy - 3, 3, C_WHITE);
                gfx.putPixel(gx - 4, gy - 3, C_BLACK);
                gfx.putPixel(gx + 3, gy - 3, C_BLACK);
                gfx.drawTextOutlinedCentered(gx, 20, "200!", C_CYAN, C_OUTLINE, 1);
            }

            // Red running / power-chomping!
            if (_m.step >= 1) gfx.fillCircleBlend50((int)_m.px, 54, 16, C_GOLD);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 2) ? ANIM_ATTACK : ANIM_RUN, _mgTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 68, 1, _m.step >= 1,
                               (_m.step == 1) ? TINT_GOLD : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 82. MG_T_FLAGPOLE_GRAB
        // -----------------------------------------------------------------
        case MG_T_FLAGPOLE_GRAB: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Retro brick ground (y = 90..102)
            gfx.fillRect(6, 90, 256, 12, C_BRICK);
            gfx.drawHLine(6, 90, 256, C_AMBER);
            for (int x = 12; x < 260; x += 14) gfx.drawVLine(x, 90, 12, C_WOOD_DARK);

            // Iconic 4-step retro block staircase!
            for (int step = 0; step < 4; ++step) {
                int sx = 54 + step * 16;
                int sw = (step == 3) ? 28 : 16;
                int sy = 81 - step * 9;
                int sh = 90 - sy;
                gfx.fillRect(sx, sy, sw, sh, C_AMBER);
                gfx.drawRect(sx, sy, sw, sh, C_WOOD_DARK);
                gfx.drawHLine(sx + 1, sy + 1, sw - 2, C_GOLD);
                for (int by = sy + 9; by < 90; by += 9) gfx.drawHLine(sx, by, sw, C_WOOD_DARK);
            }
            // Flashing jump marker above top step!
            if (_m.px < 132.0f && _outcome == Outcome::PENDING) {
                int bob = (int)(fabsf(sinf(_mgTime * 10.0f)) * 3.0f);
                gfx.drawTextOutlinedCentered(116, 36 - bob, "JUMP!", C_EMERALD, C_OUTLINE, 1);
            }

            // Cute retro brick castle behind flagpole!
            gfx.fillRect(214, 58, 42, 32, rgb565BE(124, 52, 46));
            gfx.drawRect(214, 58, 42, 32, C_OUTLINE);
            for (int c = 0; c < 4; ++c) {
                gfx.fillRect(214 + c * 11, 52, 7, 6, rgb565BE(152, 68, 56));
            }
            gfx.fillRoundedRect(228, 72, 14, 18, C_BLACK); // castle door

            // Towering Flagpole at x = 186!
            int topCut = (int)_m.valueA;
            gfx.fillRect(182, 84, 9, 6, C_AMBER); // stone base block
            gfx.drawRect(182, 84, 9, 6, C_WOOD_DARK);
            // Bottom half (too low)
            gfx.fillRect(185, topCut, 3, 84 - topCut, C_STONE);
            // Top half (WIN ZONE — glowing emerald/gold!)
            gfx.fillRect(184, 14, 5, topCut - 14, C_EMERALD);
            gfx.drawVLine(186, 14, topCut - 14, C_WHITE);
            gfx.drawHLine(178, topCut, 17, C_GOLD);
            gfx.drawText(192, 24, "TOP!", C_EMERALD, 1, false);
            // Golden finial orb & pennant flag
            gfx.fillCircle(186, 14, 4, C_GOLD);
            gfx.putPixel(185, 13, C_WHITE);
            int flagY = (_outcome == Outcome::WON) ? (20 + (int)(_outcomeTime * 60.0f)) : 18;
            if (flagY > 72) flagY = 72;
            gfx.fillTriangle(184, flagY, 168, flagY + 6, 184, flagY + 12, C_RED_BRIGHT);

            // Red sprinting / jumping / grabbing!
            AnimId rAnim = _m.flagA ? ANIM_SPECIAL : (_m.onGround ? ANIM_RUN : ANIM_ATTACK);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        default: break;
    }
}
