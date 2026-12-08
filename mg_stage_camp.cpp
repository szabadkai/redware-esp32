#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//   PACK 5: WOODCUTTER TOOLS & CAMP SPORTS (IDs 34..43 -> 10 Microgames)
// =========================================================================

bool RedWareGame::initStageCamp() {
    switch (_curMg) {
        case MG_K_NAIL_HAMMER: {
            _cmdText       = "HAMMER IN!";
            _hintText      = "TAP IN GOLD CENTER";
            _mgDuration    = ((_diffLevel == 1) ? 4.2f : 5.0f) / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0;
            _m.valueA      = 0.1f; // cursor 0..1
            _m.valueB      = randf(-1.2f, -0.4f); // sine phase
            _m.valueC      = (2.75f + (_diffLevel - 1) * 0.42f) * _speedMult; // sweep freq
            _m.valueD      = 0.19f - (_diffLevel - 1) * 0.02f; // half sweet-band width
            _m.py          = 0.0f; // smooth animated nail depth 0..24
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_K_LOG_SAW: {
            _cmdText       = "SAW LOG!";
            _hintText      = "MASH TO SAW!";
            _mgDuration    = 4.1f / (0.75f + 0.25f * _speedMult);
            _m.targetCount = (_diffLevel == 1) ? 7 : ((_diffLevel == 2) ? 10 : 12);
            _m.count       = 0;
            _m.valueA      = 0.0f; // saw stroke slide offset
            _m.flagA       = false; // alternate stroke direction
            return true;
        }
        case MG_K_AXE_THROW: {
            _cmdText       = "THROW AXE!";
            _hintText      = "TAP AT BULLSEYE!";
            _mgDuration    = 4.0f / _speedMult;
            _m.step        = 0; // 0=aiming, 1=axe flying, 2=stuck
            _m.valueA      = randf(0.0f, 6.283185f); // target bob phase
            _m.valueB      = (2.15f + (_diffLevel - 1) * 0.45f) * _speedMult; // bob freq
            _m.valueC      = 19.0f - (_diffLevel - 1) * 1.5f; // hit tolerance px
            _m.ex[0]       = 64.0f;  // axe X
            _m.ey[0]       = 54.0f;  // axe Y
            _m.ey[1]       = 54.0f + sinf(_m.valueA) * 28.0f; // target Y
            _m.valueD      = 0.0f;   // axe spin angle
            return true;
        }
        case MG_K_ANVIL_FORGE: {
            _cmdText       = "FORGE IT!";
            _hintText      = "TAP WHEN RINGS MEET";
            _mgDuration    = ((_diffLevel == 1) ? 4.3f : 5.2f) / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0;
            _m.valueA      = 44.0f; // shrinking ring radius
            _m.valueB      = (35.0f + (_diffLevel - 1) * 7.0f) * _speedMult; // shrink px/s
            _m.valueC      = 7.5f - (_diffLevel - 1) * 1.0f; // sweet ring tolerance px
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_K_BOWL_STRIKE: {
            _cmdText       = "STRIKE!!";
            _hintText      = "TAP IN CENTER LANE";
            _mgDuration    = 4.0f / _speedMult;
            _m.step        = 0; // 0=aim sweeping, 1=rolling, 2=impact
            _m.valueA      = randf(-1.2f, 1.2f); // sweep phase
            _m.valueB      = (2.85f + (_diffLevel - 1) * 0.52f) * _speedMult;
            _m.valueC      = 0.34f - (_diffLevel - 1) * 0.045f; // strike aimNorm half-width
            _m.valueD      = 0.0f; // locked aimNorm in [-1, 1]
            _m.ey[0]       = 88.0f; // ball Y
            for (int i = 0; i < 6; ++i) {
                _m.eAlive[i] = true; // standing pins
                _m.evx[i]    = 0.0f;
                _m.evy[i]    = 0.0f;
            }
            return true;
        }
        case MG_K_GOLF_PUTT: {
            _cmdText       = "SINK PUTT!";
            _hintText      = "HOLD POWER -> RELEASE";
            _mgDuration    = 4.4f / _speedMult;
            _m.step        = 0; // 0=charging, 1=rolling
            _m.px          = 46.0f;
            _m.py          = 78.0f;
            _m.pvx         = 0.0f;
            _m.ex[0]       = randf(156.0f, 224.0f); // cup X
            _m.valueA      = 0.05f; // charge power 0.05..1.0
            _m.valueB      = 1.0f;  // charge dir (+1/-1)
            _m.valueC      = (_m.ex[0] - 46.0f) / 220.0f; // ideal power
            _m.valueD      = 0.095f - (_diffLevel - 1) * 0.015f; // sweet half-width
            _m.flagA       = false; // started charging / will sink
            _m.flagB       = false; // safe input gate
            _m.actionTimer = 0.0f;
            return true;
        }
        case MG_K_JUMP_ROPE: {
            _cmdText       = "JUMP ROPE!";
            _hintText      = "TAP AS ROPE HITS!";
            _mgDuration    = ((_diffLevel == 1) ? 4.5f : 5.5f) / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0;
            _m.py          = 88.0f; // Red feet Y
            _m.pvy         = 0.0f;
            _m.onGround    = true;
            _m.valueA      = -1.2f; // rope angle radians (+pi/2 = bottom!)
            _m.valueB      = (3.35f + (_diffLevel - 1) * 0.45f) * _speedMult; // rad/s
            _m.flagA       = false; // evaluated current bottom sweep
            _m.cooldown    = 0.0f;  // jump input buffer
            return true;
        }
        case MG_K_ARM_WRESTLE: {
            _cmdText       = "SLAM PAW!";
            _hintText      = "MASH FURIOUSLY!";
            _mgDuration    = 4.2f / (0.78f + 0.22f * _speedMult);
            _m.valueA      = 0.0f; // arm tilt (-1=lose left, +1=win right)
            _m.valueB      = (0.48f + (_diffLevel - 1) * 0.14f) * (0.80f + 0.20f * _speedMult); // opponent push
            _m.eType[0]    = (esp_random() & 1) ? SPR_BEAR : SPR_WOLF;
            _m.actionTimer = 0.0f;
            return true;
        }
        case MG_K_MARSHMALLOW: {
            _cmdText       = "ROAST IT!";
            _hintText      = "HOLD -> STOP GOLDEN!";
            _mgDuration    = 4.3f / _speedMult;
            _m.py          = 34.0f; // marshmallow Y (34=high, 58=over fire)
            _m.valueA      = 0.0f;  // roast level 0..1 (1=burnt!)
            _m.valueB      = 0.48f + (_diffLevel - 1) * 0.02f; // golden min
            _m.valueC      = 0.80f - (_diffLevel - 1) * 0.035f; // golden max
            _m.valueD      = (0.52f + (_diffLevel - 1) * 0.08f) * _speedMult;
            _m.flagA       = false; // started roasting
            _m.flagB       = false; // safe input gate
            return true;
        }
        case MG_K_HIGH_STRIKER: {
            _cmdText       = "RING BELL!";
            _hintText      = "TAP AT TOP PEAK!";
            _mgDuration    = 3.9f / _speedMult;
            _m.step        = 0; // 0=timing meter, 1=puck rising
            _m.valueA      = 0.0f; // power 0..1
            _m.valueB      = 86.0f; // puck Y (86=bottom, 20=bell!)
            _m.valueC      = 86.0f; // puck target Y
            _m.valueD      = 0.80f + (_diffLevel - 1) * 0.04f; // required peak power
            _m.timerA      = 0.0f; // cosine phase
            _m.flagA       = false; // strong enough to ring bell
            _m.actionTimer = 0.0f;
            return true;
        }
        default: return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCH
// =========================================================================

void RedWareGame::updateStageCamp(float dt, const InputState& in) {
    switch (_curMg) {
        // ---- 34. MG_K_NAIL_HAMMER ----
        case MG_K_NAIL_HAMMER: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueB += _m.valueC * dt;
            _m.valueA  = 0.5f + 0.5f * sinf(_m.valueB);

            float targetDepth = ((float)_m.count * 24.0f) / (float)_m.targetCount;
            _m.py += (targetDepth - _m.py) * clampf(18.0f * dt, 0.0f, 1.0f);

            float z0 = 0.5f - _m.valueD;
            float z1 = 0.5f + _m.valueD;

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.18f;
                if (_m.valueA >= z0 && _m.valueA <= z1) {
                    _m.count++;
                    _m.py = ((float)_m.count * 24.0f) / (float)_m.targetCount;
                    addShake(3.8f);
                    spawnBurst((float)CANVAS_CX, 48.0f + _m.py, 18, C_GOLD, C_WHITE, 45.0f, 140.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        resolveOutcome(true, "NAILED IT!");
                        return;
                    }
                    addHitstop(0.04f);
                } else {
                    _m.cooldown = 0.30f / _speedMult;
                    addShake(2.2f);
                    spawnBurst((float)CANVAS_CX + ((_m.valueA < 0.5f) ? -14.0f : 14.0f), 66.0f, 8, C_WOOD, C_AMBER, 25.0f, 75.0f, true, 1);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "LOOSE NAIL!");
            break;
        }

        // ---- 35. MG_K_LOG_SAW ----
        case MG_K_LOG_SAW: {
            float targetSlide = _m.flagA ? 14.0f : -14.0f;
            _m.valueA += (targetSlide - _m.valueA) * clampf(22.0f * dt, 0.0f, 1.0f);

            if (in.justPressed && _mgTime > 0.06f) {
                _m.count++;
                _m.flagA = !_m.flagA;
                addShake(2.2f);
                float cutY = 58.0f + ((float)_m.count / (float)_m.targetCount) * 20.0f;
                spawnBurst((float)CANVAS_CX, cutY, 10, C_AMBER, C_CREAM, 35.0f, 110.0f, true, 2);
                if (_m.count >= _m.targetCount) {
                    addHitstop(0.07f);
                    addShake(4.8f);
                    spawnBurst((float)CANVAS_CX, 72.0f, 28, C_GOLD, C_AMBER, 50.0f, 155.0f, true, 2);
                    resolveOutcome(true, "TIMBER!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "STUCK SAW!");
            break;
        }

        // ---- 36. MG_K_AXE_THROW ----
        case MG_K_AXE_THROW: {
            _m.valueA += _m.valueB * dt;
            if (_m.step < 2) {
                _m.ey[1] = 54.0f + sinf(_m.valueA) * 28.0f;
            }

            if (_m.step == 0) {
                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step  = 1;
                    _m.ex[0] = 64.0f;
                    _m.ey[0] = 54.0f;
                    addShake(2.2f);
                    spawnBurst(64.0f, 54.0f, 8, C_GOLD, C_WHITE, 25.0f, 75.0f, false, 1);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO THROW!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.ex[0]  += 820.0f * _speedMult * dt;
                _m.valueD += 28.0f * _speedMult * dt;
                if (_m.ex[0] >= 208.0f) {
                    _m.ex[0] = 208.0f;
                    _m.step  = 2;
                    if (fabsf(_m.ey[1] - 54.0f) <= _m.valueC) {
                        addHitstop(0.07f);
                        addShake(4.2f);
                        spawnBurst(214.0f, 54.0f, 26, C_GOLD, C_RED_BRIGHT, 45.0f, 150.0f, true, 2);
                        resolveOutcome(true, "BULLSEYE!!");
                    } else {
                        addShake(2.5f);
                        spawnBurst(222.0f, 54.0f, 14, C_WOOD, C_STONE, 30.0f, 95.0f, true, 2);
                        resolveOutcome(false, "MISSED!!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 37. MG_K_ANVIL_FORGE ----
        case MG_K_ANVIL_FORGE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueA -= _m.valueB * dt;
            if (_m.valueA <= 5.0f) {
                _m.valueA = 44.0f;
                spawnBurst((float)CANVAS_CX, 58.0f, 5, C_STONE, C_ORANGE, 12.0f, 40.0f, false, 1);
            }

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.16f;
                if (fabsf(_m.valueA - 14.0f) <= _m.valueC) {
                    _m.count++;
                    addShake(4.2f);
                    addFlash(C_GOLD, 0.04f);
                    spawnBurst((float)CANVAS_CX, 58.0f, 22, C_GOLD, C_ORANGE, 55.0f, 160.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        resolveOutcome(true, "MASTERWORK!");
                        return;
                    }
                    addHitstop(0.05f);
                    _m.valueA = 43.0f;
                } else {
                    _m.cooldown = 0.28f / _speedMult;
                    _m.valueA   = 43.0f;
                    addShake(1.8f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "COLD IRON!");
            break;
        }

        // ---- 38. MG_K_BOWL_STRIKE ----
        case MG_K_BOWL_STRIKE: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.valueD  = sinf(_m.valueA);
                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step  = 1;
                    _m.ey[0] = 88.0f;
                    _m.flagA = (fabsf(_m.valueD) <= _m.valueC);
                    addShake(2.0f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "FOUL LINE!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.ey[0] -= 138.0f * _speedMult * dt;
                if (_m.ey[0] <= 44.0f) {
                    _m.ey[0] = 44.0f;
                    _m.step  = 2;
                    if (_m.flagA) {
                        for (int i = 0; i < 6; ++i) _m.eAlive[i] = false;
                        addHitstop(0.07f);
                        addShake(5.0f);
                        addFlash(C_GOLD, 0.06f);
                        spawnBurst((float)CANVAS_CX, 40.0f, 30, C_WHITE, C_GOLD, 50.0f, 160.0f, true, 2);
                        resolveOutcome(true, "STRIKE!!");
                    } else {
                        // Knock over only one side pin if near the cluster, else gutter!
                        if (fabsf(_m.valueD) < 0.65f) {
                            _m.eAlive[(_m.valueD < 0.0f) ? 0 : 2] = false;
                        }
                        addShake(2.2f);
                        resolveOutcome(false, (fabsf(_m.valueD) > 0.65f) ? "GUTTER!!" : "SPLIT!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 39. MG_K_GOLF_PUTT ----
        case MG_K_GOLF_PUTT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (_m.step == 0) {
                if (!in.down || _mgTime > 0.18f) _m.flagB = true;

                if (in.down && (_m.flagB || in.justPressed)) {
                    _m.flagA   = true;
                    float rate = (0.94f + (_diffLevel - 1) * 0.14f) * _speedMult;
                    _m.valueA += _m.valueB * rate * dt;
                    if (_m.valueA >= 1.0f)  { _m.valueA = 1.0f;  _m.valueB = -1.0f; }
                    if (_m.valueA <= 0.05f) { _m.valueA = 0.05f; _m.valueB =  1.0f; }
                } else if (_m.flagA && !in.down) {
                    _m.step        = 1;
                    _m.actionTimer = 0.22f;
                    float rollDist = _m.valueA * 220.0f;
                    float decel    = 280.0f * _speedMult * _speedMult;
                    _m.pvx         = sqrtf(2.0f * decel * rollDist);
                    _m.flagA       = (fabsf(_m.valueA - _m.valueC) <= _m.valueD); // will sink!
                    addShake(1.6f);
                    spawnBurst(_m.px, _m.py, 8, C_GRASS_HI, C_WHITE, 20.0f, 60.0f, true, 1);
                }

                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO PUTT!");
                    return;
                }
            } else if (_m.step == 1) {
                float decel = 280.0f * _speedMult * _speedMult;
                _m.px  += _m.pvx * dt;
                _m.pvx -= decel * dt;

                if (_m.flagA && _m.px >= _m.ex[0] - 4.0f) {
                    _m.px = _m.ex[0];
                    _m.py = 82.0f;
                    addHitstop(0.06f);
                    addShake(2.8f);
                    spawnBurst(_m.ex[0], 76.0f, 24, C_GOLD, C_EMERALD, 40.0f, 130.0f, true, 2);
                    resolveOutcome(true, "HOLE IN ONE!");
                    return;
                }
                if (_m.px > 264.0f) {
                    resolveOutcome(false, "WAY TOO FAR!");
                    return;
                }
                if (_m.pvx <= 0.0f) {
                    _m.pvx = 0.0f;
                    resolveOutcome(false, (_m.px < _m.ex[0]) ? "TOO SHORT!" : "TOO STRONG!");
                    return;
                }
            }
            break;
        }

        // ---- 40. MG_K_JUMP_ROPE ----
        case MG_K_JUMP_ROPE: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            if (in.justPressed)     _m.cooldown  = 0.11f; // crisp jump buffer

            if (_m.onGround && _m.cooldown > 0.0f) {
                _m.onGround = false;
                _m.cooldown = 0.0f;
                _m.pvy      = -180.0f * _speedMult;
                spawnBurst((float)CANVAS_CX, 88.0f, 6, C_GOLD, C_CREAM, 20.0f, 60.0f, true, 1);
            }

            if (!_m.onGround) {
                float grav = 760.0f * _speedMult * _speedMult;
                _m.pvy += grav * dt;
                _m.py  += _m.pvy * dt;
                if (_m.py >= 88.0f) {
                    _m.py       = 88.0f;
                    _m.pvy      = 0.0f;
                    _m.onGround = true;
                }
            }

            _m.valueA += _m.valueB * dt;
            float s = sinf(_m.valueA);
            if (s < 0.0f) {
                _m.flagA = false;
            } else if (s >= 0.94f && !_m.flagA) {
                _m.flagA = true;
                if (_m.py < 82.0f) {
                    _m.count++;
                    addShake(2.2f);
                    spawnBurst((float)CANVAS_CX, 88.0f, 12, C_GOLD, C_EMERALD, 30.0f, 85.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.06f);
                        resolveOutcome(true, "HOP SCOTCH!");
                        return;
                    }
                } else {
                    addShake(4.2f);
                    spawnBurst((float)CANVAS_CX, 84.0f, 18, C_CRIMSON, C_GOLD, 35.0f, 110.0f, true, 2);
                    resolveOutcome(false, "TRIPPED!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TANGLED!");
            break;
        }

        // ---- 41. MG_K_ARM_WRESTLE ----
        case MG_K_ARM_WRESTLE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            _m.valueA -= _m.valueB * dt;
            if (in.justPressed && _mgTime > 0.06f) {
                _m.valueA     += 0.24f;
                _m.actionTimer = 0.14f;
                addShake(1.8f);
                float ang = _m.valueA * 1.28f;
                float hx  = (float)CANVAS_CX + sinf(ang) * 28.0f;
                float hy  = 74.0f - cosf(ang) * 28.0f;
                spawnBurst(hx, hy, 5, C_GOLD, C_WHITE, 30.0f, 95.0f, false, 1);
            }

            if (_m.valueA >= 1.0f) {
                _m.valueA = 1.0f;
                addHitstop(0.08f);
                addShake(6.0f);
                spawnBurst(166.0f, 74.0f, 30, C_GOLD, C_ORANGE, 55.0f, 160.0f, true, 2);
                resolveOutcome(true, "KO SLAM!!");
                return;
            }
            if (_m.valueA <= -1.0f) {
                _m.valueA = -1.0f;
                addShake(5.0f);
                resolveOutcome(false, "CRUSHED!!");
                return;
            }
            if (_mgTime >= _mgDuration) {
                if (_m.valueA > 0.15f) resolveOutcome(true, "OUTMUSCLED!");
                else                   resolveOutcome(false, "OVERPOWERED!");
                return;
            }
            break;
        }

        // ---- 42. MG_K_MARSHMALLOW ----
        case MG_K_MARSHMALLOW: {
            if (!in.down || _mgTime > 0.18f) _m.flagB = true;

            if (in.down && (_m.flagB || in.justPressed)) {
                _m.flagA = true;
                _m.py += (58.0f - _m.py) * clampf(14.0f * dt, 0.0f, 1.0f);
                if (_m.py > 48.0f) {
                    _m.valueA += _m.valueD * dt;
                    if ((esp_random() % 3) == 0) {
                        spawnBurst((float)CANVAS_CX + randf(-12.0f, 12.0f), 74.0f, 1, C_ORANGE, C_GOLD, 14.0f, 45.0f, false, 1);
                    }
                }
                if (_m.valueA >= 1.0f) {
                    spawnBurst((float)CANVAS_CX, 58.0f, 26, C_ORANGE, C_BLACK, 45.0f, 140.0f, true, 2);
                    resolveOutcome(false, "BURNT BLACK!");
                    return;
                }
            } else if (_m.flagA && !in.down) {
                _m.py = 34.0f;
                if (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC) {
                    addHitstop(0.06f);
                    spawnBurst((float)CANVAS_CX, 34.0f, 26, C_GOLD, C_CREAM, 40.0f, 130.0f, true, 2);
                    resolveOutcome(true, "GOLDEN S'MORE!");
                } else if (_m.valueA < _m.valueB) {
                    resolveOutcome(false, "STILL RAW!");
                } else {
                    resolveOutcome(false, "TOO CHARRED!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "COLD CAMP!");
            break;
        }

        // ---- 43. MG_K_HIGH_STRIKER ----
        case MG_K_HIGH_STRIKER: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (_m.step == 0) {
                float freq = (3.55f + (_diffLevel - 1) * 0.55f) * _speedMult;
                _m.timerA += freq * dt;
                _m.valueA  = 0.5f - 0.5f * cosf(_m.timerA);

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step        = 1;
                    _m.actionTimer = 0.24f;
                    _m.flagA       = (_m.valueA >= _m.valueD);
                    _m.valueB      = 86.0f;
                    _m.valueC      = _m.flagA ? 20.0f : (86.0f - _m.valueA * 56.0f);
                    addShake(4.2f);
                    spawnBurst(114.0f, 88.0f, 14, C_GOLD, C_ORANGE, 35.0f, 110.0f, true, 2);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "TOO SLOW!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.valueB -= 260.0f * _speedMult * dt;
                if ((esp_random() % 2) == 0) {
                    spawnBurst((float)CANVAS_CX, _m.valueB + 4.0f, 1, C_GOLD, C_RED_BRIGHT, 12.0f, 45.0f, false, 1);
                }
                if (_m.valueB <= _m.valueC) {
                    _m.valueB = _m.valueC;
                    if (_m.flagA) {
                        addHitstop(0.08f);
                        addShake(5.5f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst((float)CANVAS_CX, 20.0f, 32, C_GOLD, C_WHITE, 55.0f, 165.0f, true, 2);
                        resolveOutcome(true, "DING!! STRONG!");
                    } else {
                        addShake(2.0f);
                        resolveOutcome(false, "WEAK HIT!");
                    }
                    return;
                }
            }
            break;
        }

        default: break;
    }
}

// =========================================================================
//                             RENDER DISPATCH
// =========================================================================

void RedWareGame::renderStageCamp(GfxCanvas& gfx) {
    switch (_curMg) {
        // ---- 34. MG_K_NAIL_HAMMER ----
        case MG_K_NAIL_HAMMER: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Woodcutter working the bench on left!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 52, 92, 2, false);

            // Heavy timber beam!
            gfx.fillRoundedRect(76, 74, 152, 18, C_WOOD);
            gfx.drawRect(76, 74, 152, 18, C_WOOD_DARK);
            gfx.drawHLine(80, 78, 144, C_AMBER);
            gfx.drawHLine(84, 84, 136, C_WOOD_DARK);

            // Giant iron nail via MgScenes::drawNail!
            int depth = (int)clampf(_m.py, 0.0f, 24.0f);
            MgScenes::drawNail(gfx, CANVAS_CX, 48, depth);

            // Hammer swinging down onto nail head via MgScenes::drawHammer!
            bool swung = (_m.actionTimer > 0.0f);
            int hx = swung ? CANVAS_CX : (CANVAS_CX + (int)((_m.valueA - 0.5f) * 34.0f));
            int hy = swung ? (48 + depth - 4) : 44;
            MgScenes::drawHammer(gfx, hx, hy, swung);

            // Sweet-spot alignment meter across top!
            float z0 = 0.5f - _m.valueD;
            float z1 = 0.5f + _m.valueD;
            MgScenes::drawSweetMeter(gfx, 64, 12, 140, 10, _m.valueA, z0, z1);

            // Strike counter pips top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/%d", _m.count, _m.targetCount);
            gfx.drawTextOutlined(232, 6, buf, C_GOLD, C_OUTLINE, 1);
            break;
        }

        // ---- 35. MG_K_LOG_SAW ----
        case MG_K_LOG_SAW: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Sawhorses supporting the pine log
            gfx.drawLine(94, 78, 86, 98, C_WOOD_DARK, 3);
            gfx.drawLine(100, 78, 108, 98, C_WOOD_DARK, 3);
            gfx.drawLine(168, 78, 160, 98, C_WOOD_DARK, 3);
            gfx.drawLine(174, 78, 182, 98, C_WOOD_DARK, 3);

            float prog = clampf((float)_m.count / (float)_m.targetCount, 0.0f, 1.0f);

            // Woodcutter (left) & Red (right) pulling crosscut saw!
            int lean = (int)(_m.valueA * 0.25f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_ATTACK, _mgTime * 2.2f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,        (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_ATTACK, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 44 + lean,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,        rFr, 224 + lean, 94, 2, true);

            // Thick pine log (splits in two halves on WIN!)
            int split = (_outcome == Outcome::WON) ? 10 : 0;
            // Left half
            gfx.fillRoundedRect(82 - split, 58, 52, 24, C_WOOD);
            gfx.drawRect(82 - split, 58, 52, 24, C_WOOD_DARK);
            gfx.fillCircle(82 - split, 70, 10, C_CREAM);
            gfx.drawCircle(82 - split, 70, 10, C_WOOD_DARK);
            gfx.drawCircle(82 - split, 70, 5, C_AMBER);
            // Right half
            gfx.fillRoundedRect(134 + split, 58, 52, 24, C_WOOD);
            gfx.drawRect(134 + split, 58, 52, 24, C_WOOD_DARK);
            gfx.fillCircle(186 + split, 70, 10, C_CREAM);
            gfx.drawCircle(186 + split, 70, 10, C_WOOD_DARK);
            gfx.drawCircle(186 + split, 70, 5, C_AMBER);

            // Cut kerf notch deepening down center!
            if (_outcome != Outcome::WON) {
                int cutH = (int)(prog * 22.0f);
                if (cutH > 1) {
                    gfx.fillTriangle(CANVAS_CX - 4, 58, CANVAS_CX + 4, 58, CANVAS_CX, 58 + cutH, C_OUTLINE);
                }
                // Crosscut lumberjack saw sliding horizontally!
                int sx = CANVAS_CX + (int)_m.valueA;
                int sy = 56 + cutH;
                gfx.fillRect(sx - 56, sy - 6, 112, 6, C_STONE);
                gfx.drawHLine(sx - 56, sy - 5, 112, C_WHITE);
                for (int tx = sx - 52; tx <= sx + 50; tx += 6) {
                    gfx.fillTriangle(tx, sy, tx + 3, sy + 3, tx + 6, sy, C_STONE);
                }
                // Wooden handles at both ends
                gfx.fillRoundedRect(sx - 62, sy - 10, 8, 12, C_CRIMSON);
                gfx.fillRoundedRect(sx + 54, sy - 10, 8, 12, C_CRIMSON);
            }

            // Progress meter top-center
            MgScenes::drawMeterBar(gfx, 74, 12, 120, 9, prog, (prog > 0.7f) ? C_EMERALD : C_GOLD);
            break;
        }

        // ---- 36. MG_K_AXE_THROW ----
        case MG_K_AXE_THROW: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            // Wooden vertical target post on right
            gfx.fillRect(210, 14, 8, 82, C_WOOD_DARK);
            gfx.drawVLine(212, 14, 82, C_WOOD);

            // Dotted throw sightline at y = 54!
            bool aligned = (fabsf(_m.ey[1] - 54.0f) <= _m.valueC);
            if (_m.step == 0) {
                gfx.drawDottedLine(68, 54, 194, 54, aligned ? C_EMERALD : C_GOLD, 6);
                if (aligned) {
                    gfx.drawTextOutlinedCentered(134, 34, "NOW!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Bobbing Target Bullseye via MgScenes::drawTargetBullseye!
            MgScenes::drawTargetBullseye(gfx, 214, (int)_m.ey[1], 18);

            // Woodcutter throwing on left!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.step >= 1) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 44, 94, 2, false);

            // Spinning throwing camp axe!
            int ax = (int)_m.ex[0], ay = (int)_m.ey[0];
            if (_m.step == 0) {
                // Held cocked back ready to throw
                gfx.drawLine(58, 60, 66, 44, C_WOOD, 3);
                gfx.fillRoundedRect(60, 40, 12, 8, C_WHITE);
                gfx.drawRect(60, 40, 12, 8, C_STONE_DK);
            } else if (_m.step == 1) {
                // Fast spinning blade in mid-air!
                float ca = cosf(_m.valueD);
                float sa = sinf(_m.valueD);
                gfx.drawLine(ax - (int)(ca * 10.0f), ay - (int)(sa * 10.0f),
                             ax + (int)(ca * 10.0f), ay + (int)(sa * 10.0f), C_WOOD, 3);
                gfx.fillCircle(ax + (int)(ca * 8.0f), ay + (int)(sa * 8.0f), 6, C_WHITE);
                gfx.drawRingThick(ax, ay, 11, 1, C_GOLD);
            } else if (_outcome == Outcome::WON) {
                // Stuck firmly into bullseye!
                gfx.fillRoundedRect(202, 48, 12, 10, C_WHITE);
                gfx.drawRect(202, 48, 12, 10, C_OUTLINE);
                gfx.drawLine(202, 53, 184, 62, C_WOOD, 3);
            }
            break;
        }

        // ---- 37. MG_K_ANVIL_FORGE ----
        case MG_K_ANVIL_FORGE: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Glowing blacksmith furnace ember backdrop on right!
            gfx.fillCircleBlend50(228, 72, 30, C_ORANGE);
            gfx.fillRoundedRect(212, 58, 32, 30, C_STONE_DK);
            gfx.fillCircle(228, 76, 10, C_ORANGE);
            gfx.fillCircle(228, 78, 6, C_GOLD);

            // Woodcutter at the anvil on left!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 56, 94, 2, false);

            // Anvil via MgScenes::drawAnvil!
            MgScenes::drawAnvil(gfx, CANVAS_CX, 74);

            // Glowing red-hot / gold-forged horseshoe on top of anvil!
            uint16_t shoeCol = (_m.count >= _m.targetCount) ? C_GOLD :
                               ((_m.count >= 1) ? C_ORANGE : C_RED_BRIGHT);
            gfx.fillCircleBlend50(CANVAS_CX, 58, 14, shoeCol);
            gfx.drawRingThick(CANVAS_CX, 58, 8, 3, shoeCol);
            gfx.fillRect(CANVAS_CX - 9, 60, 18, 5, C_STONE); // open U bottom resting on anvil

            // Sweet ring (R=14) & Shrinking forge ring!
            bool inSweet = (fabsf(_m.valueA - 14.0f) <= _m.valueC);
            if (_outcome == Outcome::PENDING) {
                gfx.drawRingThick(CANVAS_CX, 58, 14, 2, inSweet ? C_EMERALD : C_GOLD);
                gfx.drawRingThick(CANVAS_CX, 58, (int)_m.valueA, 2, inSweet ? C_WHITE : C_RED_BRIGHT);
                if (inSweet) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "STRIKE!", C_WHITE, C_OUTLINE, 1);
                }
            }

            // Hammer via MgScenes::drawHammer!
            MgScenes::drawHammer(gfx, CANVAS_CX + 6, 56, _m.actionTimer > 0.0f);

            // Forge hits counter
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/%d", _m.count, _m.targetCount);
            gfx.drawTextOutlined(232, 6, buf, C_GOLD, C_OUTLINE, 1);
            break;
        }

        // ---- 38. MG_K_BOWL_STRIKE ----
        case MG_K_BOWL_STRIKE: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Perspective bowling lane trapezoid (top y=30 x=96..172, bottom y=104 x=64..204)
            for (int y = 30; y < 104; ++y) {
                float u = (float)(y - 30) / 74.0f;
                int halfW = (int)(38.0f + u * 32.0f);
                // Dark side gutters
                gfx.drawHLine(CANVAS_CX - halfW - 9, y, 9, C_STONE_DK);
                gfx.drawHLine(CANVAS_CX + halfW,     y, 9, C_STONE_DK);
                // Polished lane boards
                uint16_t boardCol = ((y & 3) == 0) ? C_GOLD : C_AMBER;
                gfx.drawHLine(CANVAS_CX - halfW, y, halfW * 2, boardCol);
            }
            // Perspective lane center & guide lines
            gfx.drawLine(96, 30, 64, 104, C_WOOD_DARK, 2);
            gfx.drawLine(172, 30, 204, 104, C_WOOD_DARK, 2);
            gfx.drawDottedLine(CANVAS_CX, 32, CANVAS_CX, 102, C_WOOD, 6);

            // Glowing center strike target zone at bottom-mid!
            bool inCenter = (fabsf(_m.valueD) <= _m.valueC);
            int zoneHW = (int)(_m.valueC * 54.0f);
            gfx.fillRectBlend50(CANVAS_CX - zoneHW, 60, zoneHW * 2, 14, inCenter ? C_EMERALD : C_GOLD);

            // Sideline spectators: Woodcutter & Red!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,        (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 30,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,        rFr, 238, 94, 2, true);

            // 6 Bowling Pins in painter's order (back row -> front head pin) via MgScenes::drawBowlingPin!
            static const int PIN_X[6] = { 114, 134, 154, 124, 144, 134 };
            static const int PIN_Y[6] = {  34,  34,  34,  41,  41,  48 };
            for (int i = 0; i < 6; ++i) {
                MgScenes::drawBowlingPin(gfx, PIN_X[i], PIN_Y[i], !_m.eAlive[i]);
            }

            // Perspective bowling ball + aiming arrow!
            float ballU = clampf((_m.ey[0] - 30.0f) / 74.0f, 0.0f, 1.0f);
            float laneHW = 34.0f + ballU * 24.0f;
            int bx = CANVAS_CX + (int)(_m.valueD * laneHW);
            int by = (int)_m.ey[0];
            int br = 6 + (int)(ballU * 4.0f);

            if (_m.step == 0) {
                // Aim arrow straight up perspective lane!
                int topX = CANVAS_CX + (int)(_m.valueD * 38.0f);
                uint16_t aimCol = inCenter ? C_EMERALD : C_RED_BRIGHT;
                gfx.drawLine(bx, by - br - 2, topX, 54, aimCol, 2);
                gfx.fillTriangle(topX, 49, topX - 5, 57, topX + 5, 57, aimCol);
            }

            // Glossy bowling ball!
            gfx.fillEllipseShadow(bx, by + br, br, 3);
            gfx.fillCircle(bx, by, br, C_VIOLET);
            gfx.drawCircle(bx, by, br, C_OUTLINE);
            gfx.fillCircle(bx - 2, by - 2, 2, C_PINK);
            gfx.putPixel(bx + 1, by - 2, C_BLACK);
            gfx.putPixel(bx + 3, by,     C_BLACK);
            gfx.putPixel(bx + 1, by + 1, C_BLACK);
            break;
        }

        // ---- 39. MG_K_GOLF_PUTT ----
        case MG_K_GOLF_PUTT: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Lush mowed putting green strip!
            gfx.fillRect(0, 74, CANVAS_W, 24, C_GRASS);
            for (int x = 0; x < CANVAS_W; x += 24) {
                gfx.fillRect(x, 74, 12, 24, rgb565BE(56, 174, 78));
            }
            gfx.drawHLine(0, 74, CANVAS_W, C_GRASS_HI);

            // Cup hole & fluttering crimson flag!
            int hx = (int)_m.ex[0];
            gfx.fillRoundedRect(hx - 7, 77, 14, 5, C_BLACK);
            gfx.drawHLine(hx - 6, 77, 12, C_WHITE); // white cup lip
            int flagLift = (_outcome == Outcome::WON) ? 8 : 0;
            gfx.drawVLine(hx + 3, 44 - flagLift, 36, C_WHITE);
            int wave = ((int)(_mgTime * 10.0f) & 1) ? 2 : 0;
            gfx.fillTriangle(hx + 4, 44 - flagLift, hx + 19, 48 - flagLift + wave, hx + 4, 54 - flagLift, C_CRIMSON);

            // Woodcutter golfer on left!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 26, 86, 2, false);
            // Pixel golf putter club!
            int swingOff = (_m.actionTimer > 0.0f) ? 8 : ((_m.step == 0 && _m.flagA) ? -(int)(_m.valueA * 8.0f) : 0);
            gfx.drawLine(34, 62, 42 + swingOff, 78, C_STONE, 2);
            gfx.fillRect(40 + swingOff, 76, 7, 4, C_WHITE);

            // Dotted aim preview marker along green while charging!
            if (_m.step == 0 && _m.flagA) {
                int predX = 46 + (int)(_m.valueA * 220.0f);
                bool inZone = (fabsf(_m.valueA - _m.valueC) <= _m.valueD);
                gfx.drawDottedLine(50, 78, predX, 78, inZone ? C_EMERALD : C_WHITE, 6);
                gfx.fillTriangle(predX, 74, predX - 4, 68, predX + 4, 68, inZone ? C_EMERALD : C_GOLD);
            }

            // Crisp white golf ball!
            if (_outcome != Outcome::WON) {
                gfx.fillEllipseShadow((int)_m.px, 81, 4, 2);
                gfx.fillCircle((int)_m.px, (int)_m.py, 3, C_WHITE);
                gfx.drawCircle((int)_m.px, (int)_m.py, 3, C_OUTLINE);
            }

            // Putt Strength Bar across top!
            float z0 = clampf(_m.valueC - _m.valueD, 0.0f, 1.0f);
            float z1 = clampf(_m.valueC + _m.valueD, 0.0f, 1.0f);
            MgScenes::drawSweetMeter(gfx, 54, 12, 160, 10, _m.valueA, z0, z1);
            break;
        }

        // ---- 40. MG_K_JUMP_ROPE ----
        case MG_K_JUMP_ROPE: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            float s = sinf(_m.valueA);
            float c = cosf(_m.valueA);
            float ropeMidY = 58.0f + s * 32.0f;
            int handY = 66 + (int)(s * 5.0f);

            auto drawRopeArc = [&](uint16_t col, int thick) {
                int prevX = 58, prevY = handY;
                for (int i = 1; i <= 12; ++i) {
                    float t = (float)i / 12.0f;
                    int x = 58 + (int)(t * 152.0f);
                    float sag = 4.0f * t * (1.0f - t);
                    int y = handY + (int)((ropeMidY - (float)handY) * sag);
                    gfx.drawLine(prevX, prevY, x, y, col, thick);
                    prevX = x; prevY = y;
                }
            };

            // Woodcutter (left) & Grandma (right) turning the rope!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, ANIM_IDLE, _mgTime * 1.6f);
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA,    ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 42,  90, 2, false);
            gfx.drawSpriteFeet(SPR_GRANDMA,    gFr, 226, 90, 2, true);

            // If rope is BEHIND Red (cos < 0), draw rope BEFORE Red!
            if (c < 0.0f) {
                drawRopeArc(C_AMBER, 2);
            }

            // Ground shadow & jump cue ring under Red!
            bool nearBottom = (c > 0.0f && s > 0.35f);
            gfx.fillEllipseShadow(CANVAS_CX, 90, _m.onGround ? 15 : 10, 4);
            if (nearBottom && _outcome == Outcome::PENDING) {
                gfx.drawRingThick(CANVAS_CX, 88, 18, 2, C_EMERALD);
            }

            // Red jumping in the center!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((!_m.onGround || _outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, (int)_m.py, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // If rope is IN FRONT of Red (cos >= 0), draw rope AFTER Red!
            if (c >= 0.0f) {
                drawRopeArc(nearBottom ? C_WHITE : C_GOLD, 3);
                drawRopeArc(nearBottom ? C_EMERALD : C_WHITE, 1);
            }

            // Jump counter pips top-right
            for (int i = 0; i < _m.targetCount; ++i) {
                int px = 216 + i * 16;
                gfx.fillCircle(px, 12, 5, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(px, 12, 5, C_WHITE);
            }
            break;
        }

        // ---- 41. MG_K_ARM_WRESTLE ----
        case MG_K_ARM_WRESTLE: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            // Woodcutter (left) vs Bear/Wolf (right) facing off!
            int strain = (_m.actionTimer > 0.0f) ? 2 : 0;
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_ATTACK, _mgTime * 2.0f);
            SpriteId opp = (SpriteId)_m.eType[0];
            uint8_t oFr = GfxCanvas::animFrame(opp, (_outcome == Outcome::LOST) ? ANIM_ATTACK : ANIM_HIT, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 64 + strain,  96, 2, false);
            gfx.drawSpriteFeet(opp,            oFr, 204 - strain, 96, 2, true);

            // Big forest tree stump arena table!
            gfx.fillRoundedRect(92, 74, 84, 30, C_WOOD);
            gfx.fillRect(96, 74, 76, 6, C_CREAM); // flat wood top
            gfx.drawRect(92, 74, 84, 30, C_WOOD_DARK);
            gfx.drawVLine(112, 82, 20, C_WOOD_DARK);
            gfx.drawVLine(154, 82, 20, C_WOOD_DARK);

            // Interlocked wrestling forearms pivoting around (134, 74)!
            float ang = _m.valueA * 1.28f;
            int hx = CANVAS_CX + (int)(sinf(ang) * 30.0f);
            int hy = 74 - (int)(cosf(ang) * 30.0f);
            // Woodcutter's forearm (from left-elbow 126,74)
            gfx.drawLine(126, 74, hx, hy, rgb565BE(255, 198, 152), 7);
            gfx.drawLine(126, 74, hx, hy, C_WOOD_DARK, 1);
            // Opponent's furry paw forearm (from right-elbow 142,74)
            uint16_t furCol = (opp == SPR_BEAR) ? C_WOOD_DARK : C_STONE;
            gfx.drawLine(142, 74, hx, hy, furCol, 7);
            // Clasped hands & clash glow!
            gfx.fillCircleBlend50(hx, hy, 11, (_m.valueA > 0.0f) ? C_GOLD : C_RED_BRIGHT);
            gfx.fillCircle(hx, hy, 6, C_GOLD);
            gfx.drawCircle(hx, hy, 6, C_OUTLINE);

            // Top Tug-of-Strength Meter (x=58..210, y=12..22)
            float t01 = clampf((_m.valueA + 1.0f) * 0.5f, 0.0f, 1.0f);
            gfx.fillRect(58, 12, 152, 10, C_CRIMSON);
            int wFill = (int)(t01 * 148.0f);
            if (wFill > 0) gfx.fillRect(60, 14, wFill, 6, C_EMERALD);
            gfx.drawRect(58, 12, 152, 10, C_WHITE);
            int cx = 60 + wFill;
            gfx.fillRect(cx - 2, 10, 5, 14, C_GOLD);
            break;
        }

        // ---- 42. MG_K_MARSHMALLOW ----
        case MG_K_MARSHMALLOW: {
            drawNightForestBg(gfx, 12.0f, C_CREAM);

            // Red & Woodcutter cozy around the campfire!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,        (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            gfx.drawSpriteFeet(SPR_RED,        rFr, 52,  96, 2, false);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 218, 96, 2, true);

            // Crackling Campfire at (134, 88)!
            int fl = (int)(sinf(_mgTime * 22.0f) * 3.0f);
            gfx.fillCircleBlend50(CANVAS_CX, 80, 28 + fl, C_ORANGE);
            gfx.fillRect(116, 86, 36, 7, C_WOOD_DARK);
            gfx.fillRect(120, 88, 28, 5, C_WOOD);
            gfx.fillTriangle(118, 86, CANVAS_CX, 62 - fl, 150, 86, C_RED_BRIGHT);
            gfx.fillTriangle(123, 86, CANVAS_CX, 68 - fl, 145, 86, C_ORANGE);
            gfx.fillTriangle(128, 86, CANVAS_CX, 74 - fl, 140, 86, C_GOLD);

            // Long wooden roasting skewer from Red to marshmallow!
            int my = (int)_m.py;
            gfx.drawLine(68, 66, CANVAS_CX + 12, my, C_WOOD, 2);
            gfx.drawLine(68, 65, CANVAS_CX + 12, my - 1, C_AMBER, 1);

            // Smooth color interpolation: Raw White -> Golden-Brown -> Burnt Black!
            float v = clampf(_m.valueA, 0.0f, 1.0f);
            uint8_t mr, mg, mb;
            if (v < 0.65f) {
                float u = v / 0.65f;
                mr = (uint8_t)(255.0f - u * 30.0f);
                mg = (uint8_t)(250.0f - u * 96.0f);
                mb = (uint8_t)(244.0f - u * 190.0f);
            } else {
                float u = (v - 0.65f) / 0.35f;
                mr = (uint8_t)(225.0f - u * 200.0f);
                mg = (uint8_t)(154.0f - u * 136.0f);
                mb = (uint8_t)(54.0f  - u * 38.0f);
            }
            uint16_t mCol = rgb565BE(mr, mg, mb);

            // Plump cylinder marshmallow!
            gfx.fillRoundedRect(CANVAS_CX - 10, my - 7, 20, 14, mCol);
            gfx.drawRect(CANVAS_CX - 10, my - 7, 20, 14, C_OUTLINE);
            if (v < 0.85f) {
                gfx.fillRect(CANVAS_CX - 6, my - 5, 12, 3, (v >= _m.valueB) ? C_GOLD : C_WHITE);
            } else {
                // On fire / smoking!
                gfx.fillTriangle(CANVAS_CX - 5, my - 7, CANVAS_CX, my - 18, CANVAS_CX + 5, my - 7, C_ORANGE);
            }

            // Golden gleam cue!
            bool inGold = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
            if (inGold && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 26, "GOLDEN!", C_GOLD, C_OUTLINE, 1);
            }

            // Roast Doneness Bar across top!
            MgScenes::drawSweetMeter(gfx, 64, 10, 140, 10, _m.valueA, _m.valueB, _m.valueC);
            break;
        }

        // ---- 43. MG_K_HIGH_STRIKER ----
        case MG_K_HIGH_STRIKER: {
            MgScenes::drawBg(gfx, BG_CARNIVAL_TENT, _mgTime);

            // Woodcutter swinging giant mallet left, Red cheering right!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.step >= 1) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,        (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 76,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,        rFr, 202, 94, 2, true);

            // High-Striker Strength Tower (x=124..144, y=22..92)
            gfx.fillRect(122, 22, 24, 70, C_CRIMSON);
            gfx.drawRect(122, 22, 24, 70, C_GOLD);
            gfx.fillRect(131, 24, 6, 66, C_STONE_DK); // vertical steel rail
            // Peak red/gold highlight ticks on tower
            for (int y = 28; y <= 84; y += 8) {
                gfx.drawHLine(124, y, 5, (y <= 36) ? C_GOLD : C_CREAM);
                gfx.drawHLine(139, y, 5, (y <= 36) ? C_GOLD : C_CREAM);
            }

            // Shiny Brass Bell at the top (134, 18)!
            int bellShake = (_outcome == Outcome::WON) ? ((((int)(_mgTime * 40.0f)) & 1) ? 2 : -2) : 0;
            gfx.fillCircle(CANVAS_CX + bellShake, 18, 9, C_GOLD);
            gfx.drawCircle(CANVAS_CX + bellShake, 18, 9, C_OUTLINE);
            gfx.fillCircle(CANVAS_CX + bellShake - 2, 15, 2, C_WHITE);
            if (_outcome == Outcome::WON) {
                int rWave = 12 + (((int)(_mgTime * 50.0f)) % 14);
                gfx.drawRingThick(CANVAS_CX, 18, rWave, 2, C_GOLD);
            }

            // Lever pad + Woodcutter mallet!
            gfx.fillRoundedRect(102, 86, 46, 6, C_WOOD);
            gfx.fillRoundedRect(102, (_m.step >= 1) ? 84 : 80, 16, 6, C_RED_BRIGHT);
            MgScenes::drawHammer(gfx, 108, (_m.step >= 1) ? 82 : 66, _m.step >= 1);

            // Iron striker puck sliding up the rail!
            int puckY = (int)_m.valueB;
            gfx.fillRoundedRect(CANVAS_CX - 6, puckY - 3, 12, 6, C_WHITE);
            gfx.drawRect(CANVAS_CX - 6, puckY - 3, 12, 6, C_OUTLINE);

            // Vertical Fast Power Meter right next to tower (x=156..174, y=18..90)!
            int mx = 156, my = 18, mh = 72;
            gfx.fillRect(mx, my, 18, mh, C_OUTLINE);
            int peakH = (int)((1.0f - _m.valueD) * (float)(mh - 4));
            if (peakH < 8) peakH = 8;
            bool atPeak = (_m.valueA >= _m.valueD);
            gfx.fillRect(mx + 2, my + 2, 14, peakH, atPeak ? C_EMERALD : C_GOLD);
            int barH = (int)(clampf(_m.valueA, 0.0f, 1.0f) * (float)(mh - 4));
            if (barH > 0) {
                gfx.fillRect(mx + 5, my + mh - 2 - barH, 8, barH, atPeak ? C_WHITE : C_RED_BRIGHT);
            }
            gfx.drawRect(mx, my, 18, mh, C_WHITE);
            if (atPeak && _m.step == 0 && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlined(150, 6, "SMASH!", C_GOLD, C_OUTLINE, 1);
            }
            break;
        }

        default: break;
    }
}
