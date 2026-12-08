#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>

// =========================================================================
//   STAGE 5: HUNTER, RIVER & SUMMIT PACK (IDs 54..63, 10 Microgames)
// =========================================================================

bool RedWareGame::initStageHunter() {
    switch (_curMg) {
        case MG_H_APPLE_SHOT: {
            _cmdText    = "SHOOT APPLE!";
            _hintText   = "TAP WHEN AIM HITS APPLE";
            _mgDuration = 3.9f / _speedMult;
            _m.step     = 0; // 0=aiming, 1=arrow flying
            _m.ex[0]    = 216.0f; // target X
            _m.ey[0]    = 36.0f;  // apple center Y atop head
            _m.eType[0] = (uint8_t)(esp_random() & 1u); // 0=Woodcutter, 1=Wolf!
            // Start aim line away from apple so player must time it
            _m.valueA   = 82.0f;
            _m.valueB   = -(92.0f + (_diffLevel - 1) * 24.0f) * (0.78f + 0.22f * _speedMult);
            _m.ex[1]    = 62.0f;
            _m.ey[1]    = 82.0f;
            return true;
        }
        case MG_H_TRAP_DISARM: {
            _cmdText    = "JAM TRAP!";
            _hintText   = "TAP WHILE JAWS OPEN";
            _mgDuration = 4.1f / _speedMult;
            // Start jaws SHUT briefly so player watches them spring open!
            _m.step     = 1; // 0=OPEN (safe to jam!), 1=SHUT (clang!)
            _m.timerA   = randf(0.45f, 0.90f) / _speedMult;
            _m.actionDone = false;
            return true;
        }
        case MG_H_FISHING_BOB: {
            _cmdText    = "REEL IT IN!";
            _hintText   = "WAIT FOR ! SPLASH -> TAP";
            _mgDuration = 4.0f / _speedMult;
            _m.step     = 0; // 0=calm wait, 1=BITE!
            _m.timerA   = randf(0.85f, 1.75f) / _speedMult;
            _m.timerB   = (0.74f - (_diffLevel - 1) * 0.11f) / (0.85f + 0.15f * _speedMult);
            return true;
        }
        case MG_H_ICE_BRAKE: {
            _cmdText    = "ICE BRAKE!";
            _hintText   = "HOLD TO STOP ON SNOW";
            _mgDuration = 3.9f / _speedMult;
            _m.px       = 22.0f;
            _m.pvx      = (128.0f + _diffLevel * 12.0f) * _speedMult;
            _m.ex[0]    = 136.0f + (_diffLevel - 1) * 12.0f; // safe snow bank start
            _m.ex[1]    = 208.0f;                            // safe snow bank end (ice hole > 214!)
            _m.flagA    = false;
            return true;
        }
        case MG_H_AVALANCHE: {
            _cmdText       = "RUN!! MASH!";
            _hintText      = "MASH TO REACH CABIN!";
            _mgDuration    = 3.8f / _speedMult;
            _m.px          = 78.0f;
            _m.pvx         = 0.0f;
            _m.ex[0]       = -10.0f; // giant snowball X
            _m.targetCount = 7 + (_diffLevel - 1) * 2; // taps needed (~7, 9, 11)
            _m.count       = 0;
            _m.valueA      = 0.0f; // snowball roll angle
            return true;
        }
        case MG_H_SPEAR_FISH: {
            _cmdText       = "SPEAR FISH!";
            _hintText      = "TAP FISH IN RETICLE";
            _mgDuration    = 4.3f / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 1 : 2;
            _m.count       = 0;
            _m.valueA      = 17.0f - (_diffLevel - 1) * 2.0f; // reticle radius
            bool fromLeft  = (esp_random() & 1u) == 0u;
            _m.ex[0]       = fromLeft ? 14.0f : 254.0f;
            _m.ey[0]       = 76.0f;
            float spd      = (132.0f + _diffLevel * 22.0f) * (0.78f + 0.22f * _speedMult);
            _m.evx[0]      = fromLeft ? spd : -spd;
            _m.eType[0]    = 0; // fish color cycle
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_H_SLINGSHOT: {
            _cmdText    = "SLINGSHOT!";
            _hintText   = "TAP WHEN LOCKED ON!";
            _mgDuration = 3.9f / _speedMult;
            _m.step     = 0; // 0=aiming, 1=pebble in flight
            bool fromLeft = (esp_random() & 1u) == 0u;
            _m.ex[0]    = fromLeft ? 24.0f : 244.0f; // crow X
            _m.ey[0]    = 38.0f;                     // crow Y
            float spd   = (124.0f + _diffLevel * 20.0f) * (0.78f + 0.22f * _speedMult);
            _m.evx[0]   = fromLeft ? spd : -spd;
            _m.valueA   = (float)CANVAS_CX; // sight X
            _m.valueB   = 22.0f - (_diffLevel - 1) * 2.5f; // lock tolerance
            _m.flagA    = false; // hit result snapshot on fire
            _m.timerA   = 0.0f;  // pebble flight progress 0..1
            return true;
        }
        case MG_H_SNARE_CUT: {
            _cmdText    = "FREE STAG!";
            _hintText   = "TAP IN GOLD SWEET SPOT";
            _mgDuration = 3.8f / _speedMult;
            _m.valueA   = ((esp_random() & 1u) ? 0.05f : 0.95f); // cursor 0..1
            float spd   = (1.00f + (_diffLevel - 1) * 0.20f) * (0.78f + 0.22f * _speedMult);
            _m.valueB   = (_m.valueA < 0.5f) ? spd : -spd;
            float zW    = 0.28f - (_diffLevel - 1) * 0.035f;
            _m.valueC   = randf(0.24f, 0.76f - zW);
            _m.valueD   = _m.valueC + zW;
            _m.actionDone = false;
            return true;
        }
        case MG_H_ROCK_CLIMB: {
            _cmdText       = "CLIMB UP!";
            _hintText      = "TAP ON GREEN HOLD!";
            _mgDuration    = 4.6f / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0;
            _m.px          = (float)CANVAS_CX;
            _m.py          = 88.0f;
            _m.ex[0]       = randf(88.0f, 180.0f); // first green rock ledge X
            _m.valueA      = 62.0f;                // sweeping handhold marker X
            _m.valueB      = (146.0f + (_diffLevel - 1) * 26.0f) * (0.78f + 0.22f * _speedMult);
            _m.valueC      = 22.0f - (_diffLevel - 1) * 2.5f; // hold half-width
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_H_RAIN_CATCH: {
            _cmdText    = "GOLDEN DROP!";
            _hintText   = "HOLD=UMBRELLA  LET GO=CUP";
            _mgDuration = 4.6f / _speedMult;
            _m.count    = 3;
            _m.step     = 0; // drops handled (0..3)
            _m.valueA   = 0.0f; // teacup fill level 0..1
            // Balanced 3-drop storm patterns (0 = Golden Raindrop, 1 = Dark Storm Bolt)
            static const uint8_t PATTERNS[4][3] = {
                { 1, 0, 1 },
                { 0, 1, 0 },
                { 1, 1, 0 },
                { 0, 1, 1 }
            };
            int pat = (int)(esp_random() % 4u);
            float fallSpd = (64.0f + _diffLevel * 8.0f) * _speedMult;
            float spacing = 60.0f;
            for (int i = 0; i < 3; ++i) {
                _m.ex[i]     = (float)CANVAS_CX;
                _m.ey[i]     = -24.0f - (float)i * spacing;
                _m.evy[i]    = fallSpd;
                _m.eAlive[i] = true;
                _m.eType[i]  = PATTERNS[pat][i];
            }
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateStageHunter(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 54. MG_H_APPLE_SHOT
        // -----------------------------------------------------------------
        case MG_H_APPLE_SHOT: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA < 14.0f) { _m.valueA = 14.0f; _m.valueB =  fabsf(_m.valueB); }
                if (_m.valueA > 86.0f) { _m.valueA = 86.0f; _m.valueB = -fabsf(_m.valueB); }

                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step   = 1;
                    _m.ex[1]  = 62.0f;
                    _m.ey[1]  = _m.valueA;
                    _m.evx[1] = 460.0f * _speedMult;
                    addShake(2.2f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "DIDN'T SHOOT!");
                }
            } else {
                _m.ex[1] += _m.evx[1] * dt;
                if (_m.ex[1] >= 210.0f) {
                    float tol = 11.5f - (_diffLevel - 1) * 1.5f;
                    if (fabsf(_m.ey[1] - _m.ey[0]) <= tol) {
                        addHitstop(0.08f);
                        addShake(3.8f);
                        spawnBurst(_m.ex[0], _m.ey[0], 30, C_RED_BRIGHT, C_GOLD, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "BULLSEYE!!");
                    } else if (_m.ey[1] > _m.ey[0] + tol && _m.ey[1] < 92.0f) {
                        addShake(5.0f);
                        spawnBurst(_m.ex[0], _m.ey[1], 20, C_CRIMSON, C_WHITE, 40.0f, 120.0f, true, 2);
                        resolveOutcome(false, "OUCH! MY HEAD!");
                    } else {
                        resolveOutcome(false, "TOO HIGH!");
                    }
                    return;
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 55. MG_H_TRAP_DISARM
        // -----------------------------------------------------------------
        case MG_H_TRAP_DISARM: {
            _m.timerA -= dt;
            if (_m.timerA <= 0.0f) {
                if (_m.step == 1) {
                    // Springs OPEN!
                    _m.step   = 0;
                    _m.timerA = (0.88f - (_diffLevel - 1) * 0.14f) / (0.80f + 0.20f * _speedMult);
                    addShake(1.6f);
                } else {
                    // SNAPS SHUT!
                    _m.step   = 1;
                    _m.timerA = randf(0.45f, 0.72f) / _speedMult;
                    addShake(3.0f);
                    spawnBurst((float)CANVAS_CX, 68.0f, 10, C_STONE, C_WHITE, 25.0f, 80.0f, true, 1);
                }
            }

            if (_mgTime > 0.22f && in.justPressed) {
                _m.actionDone = true;
                if (_m.step == 0) {
                    addHitstop(0.08f);
                    addShake(4.2f);
                    spawnBurst((float)CANVAS_CX, 70.0f, 28, C_GOLD, C_AMBER, 45.0f, 145.0f, true, 2);
                    resolveOutcome(true, "DISARMED!!");
                } else {
                    addShake(3.5f);
                    spawnBurst((float)CANVAS_CX, 64.0f, 18, C_STONE, C_WHITE, 35.0f, 105.0f, true, 1);
                    resolveOutcome(false, "CLANG! SHUT!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO SLOW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 56. MG_H_FISHING_BOB
        // -----------------------------------------------------------------
        case MG_H_FISHING_BOB: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                if (_mgTime > 0.24f && in.justPressed) {
                    resolveOutcome(false, "TOO EARLY!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step = 1; // BITE!!
                    addShake(3.2f);
                    addFlash(C_CYAN, 0.06f);
                    spawnBurst(168.0f, 76.0f, 26, C_CYAN, C_WHITE, 45.0f, 140.0f, true, 2);
                }
            } else {
                _m.timerB -= dt;
                if ((esp_random() % 2u) == 0u) {
                    spawnBurst(168.0f, 76.0f, 2, C_WHITE, C_CYAN, 25.0f, 85.0f, true, 1);
                }
                if (in.justPressed) {
                    addHitstop(0.085f);
                    addShake(4.2f);
                    spawnBurst(168.0f, 68.0f, 36, C_GOLD, C_CYAN, 55.0f, 165.0f, true, 2);
                    resolveOutcome(true, "WHOPPER!!");
                    return;
                }
                if (_m.timerB <= 0.0f || _mgTime >= _mgDuration) {
                    resolveOutcome(false, "GOT AWAY!");
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 57. MG_H_ICE_BRAKE
        // -----------------------------------------------------------------
        case MG_H_ICE_BRAKE: {
            bool braking = (in.down && _mgTime > 0.12f);
            if (braking) {
                _m.flagA = true;
                float decel = (210.0f + _diffLevel * 18.0f) * _speedMult * _speedMult;
                _m.pvx -= decel * dt;
                if (_m.pvx < 0.0f) _m.pvx = 0.0f;
                if (_m.pvx > 12.0f) {
                    addShake(1.4f);
                    spawnBurst(_m.px + 6.0f, 88.0f, 2, C_WHITE, C_CYAN, 20.0f, 70.0f, true, 1);
                }
            } else if (_m.flagA && _m.pvx < 76.0f * _speedMult) {
                // Releasing on the icy slope lets Red slide gently forward if she braked early!
                _m.pvx += 95.0f * _speedMult * _speedMult * dt;
            }

            _m.px += _m.pvx * dt;

            if (_m.px > 214.0f) {
                addShake(5.0f);
                spawnBurst(226.0f, 88.0f, 30, C_CYAN, C_WHITE, 45.0f, 150.0f, true, 2);
                resolveOutcome(false, "BRRR! SPLASH!");
                return;
            }

            if (braking && _m.pvx <= 2.0f && _m.px >= _m.ex[0] && _m.px <= _m.ex[1]) {
                addHitstop(0.06f);
                spawnBurst(_m.px, 84.0f, 28, C_EMERALD, C_GOLD, 45.0f, 135.0f, true, 2);
                resolveOutcome(true, "ICY STOP!!");
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO SLOW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 58. MG_H_AVALANCHE
        // -----------------------------------------------------------------
        case MG_H_AVALANCHE: {
            // Giant rolling snowball barrels relentlessly rightward!
            float ballSpd = 192.0f / _mgDuration;
            _m.ex[0] += ballSpd * dt;
            _m.valueA += 5.5f * _speedMult * dt;
            float prog = clampf(_mgTime / _mgDuration, 0.0f, 1.0f);
            float ballR = 22.0f + prog * 8.0f;

            if ((esp_random() % 3u) == 0u) {
                spawnBurst(_m.ex[0] - ballR * 0.4f, 88.0f, 1, C_WHITE, C_CYAN, 15.0f, 55.0f, true, 2);
            }

            if (in.justPressed) {
                _m.count++;
                float stepPx = 140.0f / (float)_m.targetCount;
                _m.px += stepPx * 0.90f;
                _m.pvx = clampf(_m.pvx + stepPx * 1.4f, 0.0f, 130.0f);
                addShake(2.0f);
                spawnBurst(_m.px - 8.0f, 90.0f, 5, C_WHITE, C_SKY, 20.0f, 65.0f, true, 1);
            }
            if (_m.pvx > 0.0f) {
                _m.px  += _m.pvx * dt;
                _m.pvx -= 480.0f * dt;
                if (_m.pvx < 0.0f) _m.pvx = 0.0f;
            }

            if (_m.px >= 218.0f) {
                _m.px = 224.0f;
                addHitstop(0.07f);
                addShake(4.0f);
                spawnBurst(222.0f, 74.0f, 30, C_GOLD, C_EMERALD, 45.0f, 145.0f, true, 2);
                resolveOutcome(true, "SAFE INSIDE!");
                return;
            }

            if (_m.px <= _m.ex[0] + ballR - 4.0f) {
                addShake(6.0f);
                spawnBurst(_m.px, 80.0f, 30, C_WHITE, C_CYAN, 50.0f, 160.0f, true, 2);
                resolveOutcome(false, "SNOWBALLED!");
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "BURIED!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 59. MG_H_SPEAR_FISH
        // -----------------------------------------------------------------
        case MG_H_SPEAR_FISH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.ex[0] += _m.evx[0] * dt;
            if (_m.ex[0] < 12.0f)  { _m.ex[0] = 12.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }
            if (_m.ex[0] > 256.0f) { _m.ex[0] = 256.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
            _m.ey[0] = 76.0f + sinf(_mgTime * 6.5f) * 5.0f;

            if (_mgTime > 0.18f && _m.cooldown <= 0.0f && in.justPressed) {
                _m.actionTimer = 0.20f;
                if (fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueA + 7.0f) {
                    _m.count++;
                    addShake(3.2f);
                    spawnBurst((float)CANVAS_CX, 76.0f, 24, C_CYAN, C_GOLD, 45.0f, 140.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        resolveOutcome(true, "FRESH CATCH!");
                        return;
                    }
                    // Spawn second fish from opposite bank!
                    bool fromLeft = (_m.evx[0] < 0.0f);
                    _m.ex[0]  = fromLeft ? 12.0f : 256.0f;
                    _m.evx[0] = fromLeft ? fabsf(_m.evx[0]) : -fabsf(_m.evx[0]);
                    _m.eType[0]++;
                    _m.cooldown = 0.16f;
                } else {
                    _m.cooldown = 0.24f;
                    addShake(1.6f);
                    spawnBurst((float)CANVAS_CX, 76.0f, 10, C_WHITE, C_CYAN, 20.0f, 75.0f, true, 1);
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "SLIPPERY!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 60. MG_H_SLINGSHOT
        // -----------------------------------------------------------------
        case MG_H_SLINGSHOT: {
            if (_m.step == 0) {
                _m.ex[0] += _m.evx[0] * dt;
                if (_m.ex[0] < 22.0f)  { _m.ex[0] = 22.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }
                if (_m.ex[0] > 246.0f) { _m.ex[0] = 246.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
                _m.ey[0] = 38.0f + sinf(_mgTime * 4.6f) * 6.0f;
                _m.valueA = (float)CANVAS_CX + sinf(_mgTime * 2.1f) * 18.0f;

                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                    _m.ex[1]  = _m.valueA; // aimed target X
                    _m.ey[1]  = 38.0f;     // aimed target Y
                    _m.flagA  = (fabsf(_m.ex[0] - _m.valueA) <= _m.valueB);
                    addShake(2.2f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "FLEW AWAY!");
                }
            } else {
                // Crisp 0.13s 3D pebble flight into canyon!
                _m.timerA += dt / 0.13f;
                if (_m.timerA >= 1.0f) {
                    _m.timerA = 1.0f;
                    if (_m.flagA) {
                        addHitstop(0.08f);
                        addShake(3.8f);
                        spawnBurst(_m.ex[0], _m.ey[0], 32, C_GOLD, C_NIGHT, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "BULLSEYE!!");
                    } else {
                        spawnBurst(_m.ex[1], _m.ey[1], 12, C_STONE, C_CREAM, 25.0f, 80.0f, false, 1);
                        resolveOutcome(false, "WHOOSH! MISS!");
                    }
                    return;
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 61. MG_H_SNARE_CUT
        // -----------------------------------------------------------------
        case MG_H_SNARE_CUT: {
            if (!_m.actionDone) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA >= 1.0f) { _m.valueA = 1.0f; _m.valueB = -fabsf(_m.valueB); }
                if (_m.valueA <= 0.0f) { _m.valueA = 0.0f; _m.valueB =  fabsf(_m.valueB); }

                if (_mgTime > 0.20f && in.justPressed) {
                    _m.actionDone = true;
                    if (_m.valueA >= _m.valueC - 0.025f && _m.valueA <= _m.valueD + 0.025f) {
                        addHitstop(0.08f);
                        addShake(3.8f);
                        spawnBurst(194.0f, 76.0f, 32, C_GOLD, C_EMERALD, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "STAG FREED!");
                    } else {
                        addShake(3.0f);
                        resolveOutcome(false, "SNAGGED!!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO SLOW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 62. MG_H_ROCK_CLIMB
        // -----------------------------------------------------------------
        case MG_H_ROCK_CLIMB: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            // Smooth vertical climb interpolation
            float goalY = 88.0f - ((float)_m.count / (float)_m.targetCount) * 62.0f;
            _m.py += (goalY - _m.py) * clampf(12.0f * dt, 0.0f, 1.0f);

            if (_m.cooldown <= 0.0f) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA >= 208.0f) { _m.valueA = 208.0f; _m.valueB = -fabsf(_m.valueB); }
                if (_m.valueA <= 60.0f)  { _m.valueA = 60.0f;  _m.valueB =  fabsf(_m.valueB); }
            }

            if (_mgTime > 0.18f && _m.cooldown <= 0.0f && in.justPressed) {
                if (fabsf(_m.valueA - _m.ex[0]) <= _m.valueC) {
                    _m.count++;
                    _m.px = _m.ex[0];
                    _m.actionTimer = 0.22f;
                    addShake(2.6f);
                    float nextShelfY = 88.0f - ((float)_m.count / (float)_m.targetCount) * 62.0f;
                    spawnBurst(_m.px, nextShelfY, 18, C_EMERALD, C_GOLD, 35.0f, 115.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        _m.py = 26.0f;
                        addHitstop(0.08f);
                        spawnBurst((float)CANVAS_CX, 24.0f, 34, C_GOLD, C_EMERALD, 50.0f, 160.0f, true, 2);
                        resolveOutcome(true, "SUMMIT!!");
                        return;
                    }
                    // Pick next green handhold away from current cursor!
                    float nx = randf(84.0f, 184.0f);
                    if (fabsf(nx - _m.valueA) < 30.0f) {
                        nx = (_m.valueA < 134.0f) ? 174.0f : 92.0f;
                    }
                    _m.ex[0]    = nx;
                    _m.cooldown = 0.14f;
                } else {
                    _m.cooldown = 0.26f;
                    addShake(3.2f);
                    spawnBurst(_m.valueA, _m.py - 18.0f, 12, C_STONE, C_CRIMSON, 25.0f, 85.0f, true, 1);
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "SLIPPED!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 63. MG_H_RAIN_CATCH
        // -----------------------------------------------------------------
        case MG_H_RAIN_CATCH: {
            for (int i = 0; i < _m.count; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ey[i] += _m.evy[i] * dt;

                if (_m.ey[i] >= 60.0f) {
                    _m.eAlive[i] = false;
                    bool isBolt = (_m.eType[i] == 1);
                    if (isBolt) {
                        if (in.down) {
                            // Blocked storm bolt cleanly with umbrella!
                            _m.step++;
                            addShake(2.6f);
                            spawnBurst((float)CANVAS_CX, 54.0f, 18, C_CYAN, C_GOLD, 40.0f, 125.0f, true, 2);
                        } else {
                            // Zapped with teacup exposed!
                            addFlash(C_CYAN, 0.12f);
                            addShake(5.5f);
                            spawnBurst((float)CANVAS_CX, 68.0f, 30, C_CYAN, C_VIOLET, 50.0f, 160.0f, false, 2);
                            resolveOutcome(false, "ZAPPED!!");
                            return;
                        }
                    } else {
                        // Golden Raindrop!
                        if (!in.down) {
                            // Caught golden raindrop in teacup!
                            _m.step++;
                            _m.valueA = clampf(_m.valueA + 0.48f, 0.0f, 1.0f);
                            addShake(2.0f);
                            spawnBurst((float)CANVAS_CX, 68.0f, 22, C_GOLD, C_WHITE, 35.0f, 120.0f, false, 2);
                        } else {
                            // Deflected golden raindrop with umbrella!
                            addShake(3.0f);
                            spawnBurst((float)CANVAS_CX, 52.0f, 16, C_GOLD, C_AMBER, 30.0f, 95.0f, true, 1);
                            resolveOutcome(false, "BLOCKED GOLD!");
                            return;
                        }
                    }

                    if (_m.step >= _m.count) {
                        addHitstop(0.075f);
                        spawnBurst((float)CANVAS_CX, 64.0f, 34, C_GOLD, C_EMERALD, 45.0f, 150.0f, false, 2);
                        resolveOutcome(true, "GOLDEN TEA!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "DRENCHED!");
            }
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageHunter(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 54. MG_H_APPLE_SHOT
        // -----------------------------------------------------------------
        case MG_H_APPLE_SHOT: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            float tol = 11.5f - (_diffLevel - 1) * 1.5f;
            bool aligned = (_m.step == 0 && fabsf(_m.valueA - _m.ey[0]) <= tol);

            // Sweeping aim sightline & target ring!
            if (_m.step == 0) {
                int ay = (int)_m.valueA;
                uint16_t aCol = aligned ? C_EMERALD : C_GOLD;
                gfx.drawDottedLine(62, ay, 216, ay, aCol, 5);
                gfx.drawRingThick(216, ay, 9, aligned ? 2 : 1, aCol);
                gfx.drawHLine(204, ay, 5, aCol);
                gfx.drawHLine(224, ay, 5, aCol);
            }

            // Hunter on left aiming!
            AnimId hAnim = (_m.step == 1) ? ANIM_ATTACK : ANIM_SPECIAL;
            uint8_t hFr  = GfxCanvas::animFrame(SPR_HUNTER, hAnim, _mgTime * 1.6f);
            gfx.fillEllipseShadow(44, 94, 16, 4);
            gfx.drawSpriteFeet(SPR_HUNTER, hFr, 44, 94, 2, false);

            // Brave Volunteer (Woodcutter or Wolf!) on right!
            SpriteId vol = (_m.eType[0] == 0) ? SPR_WOODCUTTER : SPR_WOLF;
            AnimId vAnim = (_outcome == Outcome::LOST) ? ANIM_HIT
                         : (_outcome == Outcome::WON ? ANIM_SPECIAL : ANIM_IDLE);
            uint8_t vFr  = GfxCanvas::animFrame(vol, vAnim, _mgTime * 1.5f);
            gfx.fillEllipseShadow(216, 94, 18, 4);
            gfx.drawSpriteFeet(vol, vFr, 216, 94, 2, true,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // Nervous sweat drop on volunteer while aiming
            if (_outcome == Outcome::PENDING) {
                int swY = 50 + ((int)(_mgTime * 18.0f) % 10);
                gfx.fillCircle(238, swY, 2, C_CYAN);
            }

            // Shiny Red Apple perched atop head!
            if (_outcome != Outcome::WON) {
                MgScenes::drawApple(gfx, (int)_m.ex[0], (int)_m.ey[0], 6);
            } else {
                // Split apple halves flying off right during win hold!
                int fly = (int)(_outcomeTime * 95.0f);
                gfx.fillCircle(216 + fly, 32 - fly / 3, 4, C_RED_BRIGHT);
                gfx.fillCircle(216 + fly + 4, 42 + fly / 4, 4, C_CREAM);
            }

            // Blazing feathered Arrow!
            if (_m.step == 1) {
                int ax = (int)_m.ex[1], ay = (int)_m.ey[1];
                gfx.drawLine(ax - 18, ay, ax + 6, ay, C_GOLD, 2);
                gfx.fillTriangle(ax + 10, ay, ax + 3, ay - 4, ax + 3, ay + 4, C_WHITE);
                gfx.fillRect(ax - 20, ay - 3, 5, 7, C_CRIMSON);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 55. MG_H_TRAP_DISARM
        // -----------------------------------------------------------------
        case MG_H_TRAP_DISARM: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            // Red on left holding stout jamming stick!
            AnimId rAnim = _m.actionDone ? ANIM_ATTACK : ANIM_IDLE;
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
            gfx.fillEllipseShadow(46, 94, 14, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, 46, 94, 2, false);
            if (!_m.actionDone) {
                gfx.drawLine(58, 72, 74, 58, C_WOOD, 3);
                gfx.drawLine(58, 71, 74, 57, C_AMBER, 1);
            }

            // Bear watching safely on far right
            uint8_t bFr = GfxCanvas::animFrame(SPR_BEAR, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.2f);
            gfx.drawSpriteFeet(SPR_BEAR, bFr, 232, 92, 1, true);

            // Anchor chain & stake
            gfx.drawLine(166, 82, 198, 90, C_STONE_DK, 2);
            gfx.fillRect(196, 82, 6, 12, C_WOOD_DARK);

            int cx = CANVAS_CX, cy = 80;
            // Heavy steel base bar
            gfx.fillRoundedRect(cx - 38, cy, 76, 8, C_STONE_DK);
            gfx.drawRect(cx - 38, cy, 76, 8, C_STONE);

            if (_outcome == Outcome::WON) {
                // Jaws wedged half-open onto the thick wooden stick!
                gfx.drawLine(cx - 26, cy, cx - 10, cy - 22, C_STONE, 4);
                gfx.drawLine(cx + 26, cy, cx + 10, cy - 22, C_STONE, 4);
                gfx.drawLine(cx - 18, cy - 16, cx + 18, cy - 12, C_WOOD, 5);
                gfx.drawLine(cx - 18, cy - 17, cx + 18, cy - 13, C_AMBER, 2);
                gfx.drawTextOutlinedCentered(cx, 32, "JAMMED!", C_EMERALD, C_OUTLINE, 1);
            } else if (_m.step == 0) {
                // JAWS WIDE OPEN!
                int twitch = (_m.timerA < 0.20f && (((int)(_mgTime * 40.0f)) & 1) == 0) ? -2 : 0;
                // Flat open steel jaws left & right with jagged teeth pointing up
                gfx.fillRect(cx - 42, cy - 4 + twitch, 30, 5, C_STONE);
                gfx.fillRect(cx + 12, cy - 4 + twitch, 30, 5, C_STONE);
                for (int i = 0; i < 4; ++i) {
                    int lx = cx - 40 + i * 7;
                    int rx = cx + 14 + i * 7;
                    gfx.fillTriangle(lx, cy - 4 + twitch, lx + 3, cy - 11 + twitch, lx + 6, cy - 4 + twitch, C_WHITE);
                    gfx.fillTriangle(rx, cy - 4 + twitch, rx + 3, cy - 11 + twitch, rx + 6, cy - 4 + twitch, C_WHITE);
                }
                // Glowing emerald-gold central trigger plate!
                gfx.fillRoundedRect(cx - 12, cy - 6, 24, 7, C_EMERALD);
                gfx.drawRect(cx - 12, cy - 6, 24, 7, C_GOLD);
                gfx.drawTextOutlinedCentered(cx, 44, "OPEN! TAP!", C_EMERALD, C_OUTLINE, 1);
            } else {
                // JAWS SNAPPED SHUT!
                gfx.fillRoundedRect(cx - 18, cy - 28, 36, 28, C_STONE);
                gfx.drawRect(cx - 18, cy - 28, 36, 28, C_WHITE);
                // Interlocking menacing steel teeth seam down the middle
                for (int ty = cy - 24; ty < cy - 4; ty += 6) {
                    gfx.fillTriangle(cx - 4, ty, cx + 4, ty + 3, cx - 4, ty + 6, C_OUTLINE);
                    gfx.fillTriangle(cx + 4, ty + 3, cx - 4, ty + 6, cx + 4, ty + 9, C_WHITE);
                }
                gfx.drawTextOutlinedCentered(cx, 34, "SHUT!", C_RED_BRIGHT, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 56. MG_H_FISHING_BOB
        // -----------------------------------------------------------------
        case MG_H_FISHING_BOB: {
            MgScenes::drawBg(gfx, BG_RIVER_BROOK, _mgTime);

            // Wooden lakeside dock on left (x = 0..76, y = 64..72)
            gfx.fillRect(0, 64, 76, 7, C_WOOD);
            gfx.drawHLine(0, 64, 76, C_AMBER);
            gfx.fillRect(14, 71, 6, 35, C_WOOD_DARK);
            gfx.fillRect(60, 71, 6, 35, C_WOOD_DARK);

            // Red on dock holding bamboo fishing rod!
            AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE;
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 46, 66, 2, false);

            int rodTipX = (_outcome == Outcome::WON) ? 94 : 112;
            int rodTipY = (_outcome == Outcome::WON) ? 16 : 28;
            gfx.drawLine(56, 52, rodTipX, rodTipY, C_AMBER, 2);

            if (_outcome == Outcome::WON) {
                // Giant sparkling golden trophy fish leaping high on taut line!
                float p = clampf(_outcomeTime * 2.4f, 0.0f, 1.0f);
                int fx = 168 - (int)(p * 34.0f);
                int fy = 76 - (int)(sinf(p * 2.4f) * 44.0f);
                gfx.drawLine(rodTipX, rodTipY, fx, fy, C_WHITE, 1);
                gfx.fillCircleBlend50(fx, fy, 16, C_GOLD);
                MgScenes::drawFish(gfx, fx, fy, true, C_GOLD);
                // Extra golden crown fin shimmer
                gfx.fillTriangle(fx - 2, fy - 6, fx + 2, fy - 12, fx + 5, fy - 6, C_WHITE);
            } else if (_m.step == 0) {
                // Calm floating red-white bobber!
                int bobY = 76 + (int)(sinf(_mgTime * 5.0f) * 2.0f);
                gfx.drawLine(rodTipX, rodTipY, 168, bobY - 4, C_CREAM, 1);
                // Gentle water ripple
                int rr = 8 + (((int)(_mgTime * 16.0f)) % 10);
                gfx.drawHLine(168 - rr, 79, rr * 2, C_CYAN);
                // Red-and-white bobber sphere!
                gfx.fillCircle(168, bobY, 5, C_WHITE);
                gfx.fillRect(163, bobY - 5, 11, 5, C_RED_BRIGHT);
                gfx.drawCircle(168, bobY, 5, C_OUTLINE);
                gfx.drawVLine(168, bobY - 8, 4, C_GOLD);
            } else {
                // HUGE SPLASH + "!" BITE!!
                int j = (((int)(_mgTime * 40.0f)) & 1) ? 2 : -2;
                gfx.drawLine(rodTipX, rodTipY, 168 + j, 82, C_WHITE, 1);
                // Foaming white splash crown!
                gfx.fillTriangle(150, 78, 158, 58, 166, 78, C_WHITE);
                gfx.fillTriangle(160, 78, 168, 52, 176, 78, C_CYAN);
                gfx.fillTriangle(170, 78, 178, 58, 186, 78, C_WHITE);
                // Giant flashing "!" alert emblem!
                gfx.fillCircle(168, 30, 14, C_CRIMSON);
                gfx.drawRingThick(168, 30, 15, 2, C_GOLD);
                gfx.drawTextOutlinedCentered(168, 22, "!", C_GOLD, C_OUTLINE, 2);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 57. MG_H_ICE_BRAKE
        // -----------------------------------------------------------------
        case MG_H_ICE_BRAKE: {
            MgScenes::drawBg(gfx, BG_SNOWY_PEAK, _mgTime);

            // Gleaming translucent ice track (0..214)
            gfx.fillRect(0, 86, 214, 20, rgb565BE(126, 210, 248));
            gfx.drawHLine(0, 86, 214, C_WHITE);
            for (int x = 12; x < 204; x += 28) {
                gfx.drawLine(x, 90, x + 8, 98, C_CYAN, 1);
            }

            // Fluffy SAFE SNOW BANK [ex[0]..ex[1]]!
            int s0 = (int)_m.ex[0], s1 = (int)_m.ex[1];
            gfx.fillRoundedRect(s0, 82, s1 - s0, 10, C_WHITE);
            gfx.fillRect(s0 + 2, 82, s1 - s0 - 4, 4, C_EMERALD);
            gfx.drawRect(s0, 82, s1 - s0, 10, C_GOLD);
            // Bright SAFE flag at bank center
            int fcx = (s0 + s1) / 2;
            gfx.drawVLine(fcx, 62, 20, C_WOOD_DARK);
            gfx.fillTriangle(fcx + 1, 62, fcx + 15, 67, fcx + 1, 72, C_EMERALD);
            gfx.drawTextOutlinedCentered(fcx, 48, "SAFE", C_EMERALD, C_OUTLINE, 1);

            // Deadly Dark Thin Ice Hole (214..268)!
            gfx.fillRect(214, 86, CANVAS_W - 214, 20, rgb565BE(14, 46, 98));
            gfx.drawLine(214, 86, 204, 94, C_WHITE, 1); // jagged crack!
            gfx.drawLine(214, 92, 208, 100, C_WHITE, 1);
            gfx.drawHLine(220, 94, 18, C_CYAN);
            gfx.drawTextOutlined(220, 72, "ICE!", C_RED_BRIGHT, C_OUTLINE, 1);

            // Red sliding & digging heels into the snow!
            int rx = (int)_m.px;
            bool inHole = (_m.px > 214.0f);
            if (inHole) {
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_HIT, _mgTime * 2.0f);
                gfx.drawSpriteFeet(SPR_RED, rFr, 232, 102, 1, false, TINT_CYAN);
            } else {
                bool braking = (_btnDownVisual && _mgTime > 0.12f);
                AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : (braking ? ANIM_HIT : ANIM_RUN);
                uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
                gfx.fillEllipseShadow(rx, 89, 14, 3);
                gfx.drawSpriteFeet(SPR_RED, rFr, rx, 89, 2, false);
                if (braking && _m.pvx <= 3.0f && _m.px < _m.ex[0] && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(rx, 36, "LET GO!", C_GOLD, C_OUTLINE, 1);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 58. MG_H_AVALANCHE
        // -----------------------------------------------------------------
        case MG_H_AVALANCHE: {
            MgScenes::drawBg(gfx, BG_SNOWY_PEAK, _mgTime);

            // Cozy snow-topped Mountain Cabin on right (x = 216..268)!
            gfx.fillRect(218, 52, 50, 42, C_WOOD);
            gfx.drawRect(218, 52, 50, 42, C_WOOD_DARK);
            for (int y = 60; y < 92; y += 8) gfx.drawHLine(219, y, 48, C_WOOD_DARK);
            gfx.fillTriangle(212, 54, 244, 30, 272, 54, C_WHITE);
            gfx.drawLine(212, 54, 244, 30, C_CYAN, 2);
            // Warm glowing open doorway!
            gfx.fillRect(224, 68, 16, 26, (_outcome == Outcome::WON) ? C_WOOD_DARK : C_GOLD);
            gfx.drawRect(224, 68, 16, 26, C_OUTLINE);
            // Cozy window
            gfx.fillRect(246, 64, 12, 12, C_GOLD);
            gfx.drawRect(246, 64, 12, 12, C_WOOD_DARK);

            // Giant Rolling Snowball!
            float prog = clampf(_mgTime / _mgDuration, 0.0f, 1.0f);
            int br = 22 + (int)(prog * 8.0f);
            int bx = (int)_m.ex[0];
            int by = 92 - br;
            gfx.fillCircle(bx, by, br, C_WHITE);
            gfx.fillCircle(bx - 3, by + 3, br - 3, rgb565BE(204, 232, 252));
            gfx.fillCircle(bx + 3, by - 4, br - 6, C_WHITE);
            gfx.drawCircle(bx, by, br, C_SKY);
            // Rotating snow-swirl & pine-twig markers so rotation pops!
            for (int i = 0; i < 3; ++i) {
                float a = _m.valueA + (float)i * 2.0944f;
                int tx = bx + (int)(cosf(a) * (float)(br - 8));
                int ty = by + (int)(sinf(a) * (float)(br - 8));
                gfx.fillCircle(tx, ty, 3, (i == 0) ? C_WOOD : C_SKY);
            }

            // Red sprinting madly rightward!
            if (_outcome != Outcome::WON) {
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _mgTime * 3.0f);
                gfx.fillEllipseShadow((int)_m.px, 94, 14, 4);
                gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 94, 2, false,
                                   (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            }

            if (_outcome == Outcome::PENDING) {
                bool pop = (((int)(_mgTime * 12.0f)) & 1) == 0;
                gfx.drawTextOutlinedCentered(CANVAS_CX, 14 + (pop ? -2 : 0), "MASH!!",
                                             pop ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 2);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 59. MG_H_SPEAR_FISH
        // -----------------------------------------------------------------
        case MG_H_SPEAR_FISH: {
            MgScenes::drawBg(gfx, BG_RIVER_BROOK, _mgTime);

            // Rocky upper riverbank ledge (y = 52..62)
            gfx.fillRect(0, 52, CANVAS_W, 12, C_GRASS);
            gfx.drawHLine(0, 52, CANVAS_W, C_GRASS_HI);
            for (int x = 10; x < CANVAS_W; x += 34) {
                gfx.fillCircle(x, 62, 7, C_STONE);
            }

            // Swimming bright Trout & underwater shadow!
            static const uint16_t FISH_COLS[3] = { C_GOLD, C_ORANGE, C_PINK };
            uint16_t fCol = FISH_COLS[_m.eType[0] % 3u];
            if (_outcome != Outcome::WON) {
                int fx = (int)_m.ex[0], fy = (int)_m.ey[0];
                gfx.fillEllipseShadow(fx, fy + 8, 9, 3);
                MgScenes::drawFish(gfx, fx, fy, _m.evx[0] < 0.0f, fCol);
            }

            // Circular Spear Aim Reticle at (134, 76)!
            int r = (int)_m.valueA;
            bool inRing = (fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueA + 7.0f);
            uint16_t rCol = (_m.cooldown > 0.0f) ? C_CRIMSON : (inRing ? C_EMERALD : C_GOLD);
            gfx.drawRingThick(CANVAS_CX, 76, r, 2, rCol);
            gfx.drawHLine(CANVAS_CX - r - 5, 76, 7, rCol);
            gfx.drawHLine(CANVAS_CX + r - 1, 76, 7, rCol);
            gfx.drawVLine(CANVAS_CX, 76 - r - 5, 7, rCol);
            gfx.drawVLine(CANVAS_CX, 76 + r - 1, 7, rCol);

            // Red on stone bank thrusting fishing spear!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 114, 58, 1, false);
            int jab = (_m.actionTimer > 0.0f || _outcome == Outcome::WON) ? 26 : 0;
            int spX0 = 122 + jab / 3;
            int spY0 = 36 + jab;
            int spX1 = CANVAS_CX;
            int spY1 = 52 + jab;
            gfx.drawLine(spX0, spY0, spX1, spY1, C_WOOD, 2);
            gfx.fillTriangle(spX1, spY1 + 5, spX1 - 3, spY1 - 1, spX1 + 3, spY1 - 1, C_WHITE);

            // Caught-fish pips top-right
            if (_m.targetCount > 1) {
                for (int i = 0; i < _m.targetCount; ++i) {
                    gfx.fillCircle(222 + i * 16, 10, 5, (i < _m.count) ? C_GOLD : C_STONE_DK);
                    gfx.drawCircle(222 + i * 16, 10, 5, C_WHITE);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 60. MG_H_SLINGSHOT
        // -----------------------------------------------------------------
        case MG_H_SLINGSHOT: {
            MgScenes::drawBg(gfx, BG_DAWN_CANYON, _mgTime);

            // Swooping Crow carrying shiny pinecone across canyon!
            if (_outcome != Outcome::WON) {
                int cx = (int)_m.ex[0], cy = (int)_m.ey[0];
                uint8_t cFr = GfxCanvas::animFrame(SPR_CROW, ANIM_RUN, _mgTime * 2.6f);
                gfx.drawSprite(SPR_CROW, cFr, cx, cy, 2, _m.evx[0] < 0.0f);
                MgScenes::drawAcorn(gfx, cx, cy + 16);
            }

            // Glowing Aim Reticle!
            int sx = (int)_m.valueA, sy = 38;
            bool locked = (fabsf(_m.ex[0] - _m.valueA) <= _m.valueB);
            uint16_t retCol = locked ? C_EMERALD : C_GOLD;
            gfx.drawRingThick(sx, sy, 14, locked ? 2 : 1, retCol);
            gfx.drawHLine(sx - 18, sy, 8, retCol);
            gfx.drawHLine(sx + 11, sy, 8, retCol);
            gfx.drawVLine(sx, sy - 18, 8, retCol);
            gfx.drawVLine(sx, sy + 11, 8, retCol);
            if (locked && _m.step == 0) {
                gfx.drawTextOutlinedCentered(sx, 14, "LOCK!", C_EMERALD, C_OUTLINE, 1);
            }

            // Foreground Wooden Y-Slingshot Fork + Stretched Rubber Bands!
            int fx = CANVAS_CX;
            int forkLx = fx - 28, forkRx = fx + 28, forkY = 76;
            // Handle & Y arms
            gfx.fillRect(fx - 5, 92, 10, 16, C_WOOD_DARK);
            gfx.drawLine(fx, 94, forkLx, forkY, C_WOOD, 5);
            gfx.drawLine(fx, 94, forkRx, forkY, C_WOOD, 5);
            gfx.drawLine(fx - 1, 93, forkLx, forkY, C_AMBER, 1);
            gfx.drawLine(fx + 1, 93, forkRx, forkY, C_AMBER, 1);

            if (_m.step == 0) {
                // Pulled-back crimson elastic bands + pouch holding stone!
                int px = fx + (int)((_m.valueA - (float)CANVAS_CX) * 0.25f);
                int py = 92;
                gfx.drawLine(forkLx, forkY, px, py, C_CRIMSON, 2);
                gfx.drawLine(forkRx, forkY, px, py, C_CRIMSON, 2);
                gfx.fillCircle(px, py, 5, C_STONE);
                gfx.fillCircle(px - 1, py - 1, 2, C_WHITE);
            } else {
                // Snapped bands + shrinking 3D pebble rocketing into the sky!
                gfx.drawLine(forkLx, forkY, forkRx, forkY, C_CRIMSON, 2);
                float p = clampf(_m.timerA, 0.0f, 1.0f);
                int px = fx + (int)((_m.ex[1] - (float)fx) * p);
                int py = 88 + (int)((_m.ey[1] - 88.0f) * p);
                int pr = 6 - (int)(p * 4.0f);
                if (pr < 2) pr = 2;
                gfx.fillCircle(px, py, pr, C_GOLD);
                gfx.drawCircle(px, py, pr, C_WHITE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 61. MG_H_SNARE_CUT
        // -----------------------------------------------------------------
        case MG_H_SNARE_CUT: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Wooden Snare Tree Stump on right (220..244, y=70..86)
            gfx.fillRoundedRect(220, 72, 24, 14, C_WOOD);
            gfx.fillRect(222, 70, 20, 4, C_AMBER);
            gfx.drawRect(220, 72, 24, 14, C_WOOD_DARK);

            // Forest Stag (trapped -> leaps majestically free on WIN!)
            int leapY = (_outcome == Outcome::WON) ? -(int)(_outcomeTime * 68.0f) : 0;
            int leapX = (_outcome == Outcome::WON) ?  (int)(_outcomeTime * 42.0f) : 0;
            AnimId sAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_HIT;
            uint8_t sFr  = GfxCanvas::animFrame(SPR_STAG, sAnim, _mgTime * 1.8f);
            gfx.fillEllipseShadow(168, 84, 20, 4);
            gfx.drawSpriteFeet(SPR_STAG, sFr, 168 + leapX, 84 + leapY, 2, false);

            // Braided Snare Rope (taut vs cleanly sliced!)
            if (_outcome == Outcome::WON) {
                gfx.drawLine(174, 78, 190, 84, C_CREAM, 2);
                gfx.drawLine(204, 83, 224, 78, C_CREAM, 2);
                // Crisp gleaming blade slash arc!
                gfx.drawLine(182, 54, 212, 84, C_WHITE, 3);
                gfx.drawLine(184, 54, 214, 84, C_GOLD, 1);
            } else {
                gfx.drawLine(174, 78, 224, 78, C_CREAM, 3);
                gfx.drawLine(174, 79, 224, 79, C_AMBER, 1);
            }

            // Red ready with hunting blade!
            AnimId rAnim = _m.actionDone ? ANIM_ATTACK : ANIM_IDLE;
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
            gfx.fillEllipseShadow(92, 84, 14, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, 92, 84, 2, false);

            // Crisp Sweet-Spot Timing Meter cleanly above bomb fuse!
            MgScenes::drawSweetMeter(gfx, 34, 88, 200, 12, _m.valueA, _m.valueC, _m.valueD);
            break;
        }

        // -----------------------------------------------------------------
        // 62. MG_H_ROCK_CLIMB
        // -----------------------------------------------------------------
        case MG_H_ROCK_CLIMB: {
            MgScenes::drawBg(gfx, BG_STORM_CLIFF, _mgTime);

            // Steep dramatic Alpine Rock Cliff Pillar (x = 50..218, y = 18..106)!
            gfx.fillRect(50, 18, 168, 88, C_STONE_DK);
            gfx.fillRect(54, 20, 160, 86, C_STONE);
            // Craggy horizontal strata lines
            for (int y = 30; y < 102; y += 14) {
                gfx.drawHLine(54, y, 160, rgb565BE(58, 62, 82));
            }
            // Snowy summit cap + fluttering golden Summit Flag!
            gfx.fillRect(48, 16, 172, 6, C_WHITE);
            gfx.drawVLine(CANVAS_CX + 26, 4, 14, C_GOLD);
            gfx.fillTriangle(CANVAS_CX + 27, 4, CANVAS_CX + 44, 8, CANVAS_CX + 27, 12, C_CRIMSON);

            // Draw the next Green Rock Handhold Shelf & Sweeping Marker!
            if (_outcome == Outcome::PENDING) {
                int shelfY = (int)(88.0f - ((float)(_m.count + 1) / (float)_m.targetCount) * 62.0f);
                int hx = (int)_m.ex[0];
                int hw = (int)_m.valueC;
                bool locked = (fabsf(_m.valueA - _m.ex[0]) <= _m.valueC);

                // Subtle shelf rail
                gfx.drawHLine(58, shelfY, 152, C_OUTLINE);
                // Glowing Green Rock Ledge!
                gfx.fillRoundedRect(hx - hw, shelfY - 4, hw * 2, 8, C_EMERALD);
                gfx.fillRect(hx - hw + 2, shelfY - 3, hw * 2 - 4, 2, C_WHITE);
                gfx.drawRect(hx - hw, shelfY - 4, hw * 2, 8, C_OUTLINE);

                // Sweeping Golden Handhold Ring!
                int cx = (int)_m.valueA;
                uint16_t mCol = (_m.cooldown > 0.0f) ? C_CRIMSON : (locked ? C_WHITE : C_GOLD);
                gfx.drawRingThick(cx, shelfY, 8, 2, mCol);
                gfx.fillCircle(cx, shelfY, 3, locked ? C_EMERALD : C_GOLD);
            }

            // Red climbing up the rock wall!
            AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL
                         : (_m.actionTimer > 0.0f ? ANIM_RUN : ANIM_IDLE);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py + 8, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // Climb progress pips top-right
            for (int i = 0; i < _m.targetCount; ++i) {
                gfx.fillCircle(222 + i * 14, 10, 4, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(222 + i * 14, 10, 4, C_WHITE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 63. MG_H_RAIN_CATCH
        // -----------------------------------------------------------------
        case MG_H_RAIN_CATCH: {
            MgScenes::drawBg(gfx, BG_STORM_CLIFF, _mgTime);

            // Looming dark storm cloud bank overhead (y = 0..20)
            for (int x = 36; x <= 232; x += 28) {
                gfx.fillCircle(x, 10, 16, rgb565BE(34, 36, 58));
                gfx.fillCircle(x + 12, 14, 13, rgb565BE(24, 26, 44));
            }

            // Subtle cloud glow telegraphing the very next emerging drop!
            for (int i = 0; i < _m.count; ++i) {
                if (_m.eAlive[i] && _m.ey[i] > -42.0f && _m.ey[i] < 24.0f) {
                    gfx.fillCircleBlend50(CANVAS_CX, 16, 14, (_m.eType[i] == 1) ? C_VIOLET : C_GOLD);
                    break;
                }
            }

            // Falling Golden Raindrops & Dark Storm Bolts!
            for (int i = 0; i < _m.count; ++i) {
                if (!_m.eAlive[i]) continue;
                int dy = (int)_m.ey[i];
                if (dy < 8 || dy > 72) continue;

                if (_m.eType[i] == 0) {
                    // Giant Sparkling GOLDEN RAINDROP!
                    gfx.fillCircleBlend50(CANVAS_CX, dy, 12, C_GOLD);
                    gfx.fillCircle(CANVAS_CX, dy + 2, 6, C_GOLD);
                    gfx.fillTriangle(CANVAS_CX - 6, dy + 1, CANVAS_CX, dy - 10, CANVAS_CX + 6, dy + 1, C_GOLD);
                    gfx.fillCircle(CANVAS_CX - 2, dy + 1, 2, C_WHITE);
                } else {
                    // Crackling DARK STORM BOLT!
                    gfx.fillCircleBlend50(CANVAS_CX, dy, 13, C_VIOLET);
                    gfx.drawLine(CANVAS_CX + 3, dy - 11, CANVAS_CX - 5, dy - 1, C_CYAN, 3);
                    gfx.drawLine(CANVAS_CX - 5, dy - 1,  CANVAS_CX + 4, dy + 1, C_WHITE, 3);
                    gfx.drawLine(CANVAS_CX + 4, dy + 1,  CANVAS_CX - 4, dy + 11, C_CYAN, 3);
                }
            }

            // Red centered below: HOLD = Crimson Umbrella UP, RELEASE = Golden Teacup OUT!
            bool umbrellaUp = _btnDownVisual;
            AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL
                         : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.6f);
            gfx.fillEllipseShadow(CANVAS_CX, 96, 15, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, 96, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            if (umbrellaUp) {
                // Raised curved Crimson & Gold Umbrella canopy overhead (clean dome spans!)
                gfx.drawVLine(CANVAS_CX, 44, 30, C_WOOD);
                gfx.drawHLine(CANVAS_CX, 73, 4, C_WOOD_DARK);
                const int domeR = 22;
                const int domeBaseY = 54;
                for (int dy = 0; dy <= 15; ++dy) {
                    float frac = (float)dy / 15.0f;
                    int halfW = (int)(sqrtf(1.0f - frac * frac) * (float)domeR);
                    if (halfW < 1) halfW = 1;
                    gfx.drawHLine(CANVAS_CX - halfW, domeBaseY - dy, halfW * 2 + 1, C_CRIMSON);
                    if (halfW > 4) {
                        gfx.drawHLine(CANVAS_CX - halfW / 2, domeBaseY - dy, halfW + 1, C_RED_BRIGHT);
                    }
                }
                gfx.drawHLine(CANVAS_CX - domeR, domeBaseY, domeR * 2 + 1, C_GOLD);
                gfx.drawVLine(CANVAS_CX, domeBaseY - 18, 4, C_GOLD);
            } else {
                // Waiting Porcelain Teacup held out in front!
                MgScenes::drawTeacup(gfx, CANVAS_CX, 70, _m.valueA);
                if (_m.valueA > 0.05f) {
                    int fillH = (int)(_m.valueA * 18.0f);
                    gfx.fillRect(CANVAS_CX - 11, 79 - fillH, 22, fillH, C_GOLD);
                }
            }

            // Upcoming drop queue indicator top-right (3 icons)
            for (int i = 0; i < _m.count; ++i) {
                int qx = 212 + i * 16;
                if (!_m.eAlive[i]) {
                    gfx.fillCircle(qx, 10, 4, C_EMERALD);
                } else if (_m.eType[i] == 0) {
                    gfx.fillCircle(qx, 10, 5, C_GOLD);
                    gfx.drawCircle(qx, 10, 5, C_WHITE);
                } else {
                    gfx.fillCircle(qx, 10, 5, C_VIOLET);
                    gfx.drawLine(qx - 2, 7, qx + 2, 13, C_CYAN, 2);
                }
            }
            break;
        }

        default: break;
    }
}
