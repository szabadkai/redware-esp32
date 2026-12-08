#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>

// =========================================================================
//   STAGE 4: WITCH'S CAULDRON & MAGIC PACK (IDs 44..53, 10 Microgames)
// =========================================================================

bool RedWareGame::initStageWitch() {
    switch (_curMg) {
        case MG_M_POTION_DROP: {
            _cmdText    = "DROP BREW!";
            _hintText   = "TAP OVER CAULDRON";
            _mgDuration = 4.0f / _speedMult;
            _m.step     = 0; // 0=swinging, 1=falling
            // Cauldron X centered on diff 1, slightly shifted on diff 2-3
            _m.ex[0]    = (_diffLevel == 1) ? (float)CANVAS_CX : randf(94.0f, 174.0f);
            _m.ey[0]    = 82.0f; // cauldron center Y (mouth at y~68)
            _m.valueA   = ((esp_random() & 1u) ? 1.25f : -1.25f); // swing phase
            _m.valueB   = (2.35f + (_diffLevel - 1) * 0.45f) * (0.78f + 0.22f * _speedMult);
            _m.eType[0] = (uint8_t)(esp_random() % 3u); // 0=eyeball, 1=shroom, 2=star crystal
            _m.px       = (float)CANVAS_CX + sinf(_m.valueA) * 78.0f;
            _m.py       = 24.0f;
            return true;
        }
        case MG_M_BROOM_RIDE: {
            _cmdText    = "BROOM FLY!";
            _hintText   = "HOLD OR TAP TO LIFT";
            _mgDuration = 4.1f / _speedMult;
            _m.px       = 54.0f;
            _m.py       = 44.0f;
            _m.pvy      = -10.0f;
            _m.count    = (_diffLevel == 1) ? 3 : 4;
            float spd   = (98.0f + _diffLevel * 12.0f) * _speedMult;
            float space = 104.0f - (_diffLevel - 1) * 6.0f;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i]     = 236.0f + i * space;
                _m.evx[i]    = -spd;
                _m.eAlive[i] = true;
                // Alternate tall bottom hex-pillars and glowing hex-gates!
                _m.eType[i]  = (uint8_t)((i + (_diffLevel == 3 ? 1 : 0)) & 1);
                if (_m.eType[i] == 0) {
                    // Bottom hex-pillar top Y (fly OVER!)
                    _m.ey[i] = randf(50.0f, 66.0f);
                } else {
                    // Hex-gate gap center Y
                    _m.ey[i] = randf(40.0f, 60.0f);
                }
            }
            return true;
        }
        case MG_M_TOAD_KISS: {
            _cmdText    = "KISS FROG!";
            _hintText   = "DON'T KISS MONSTER!";
            _mgDuration = 2.95f / _speedMult;
            _m.flagA    = ((esp_random() % 100u) < 55u); // true = cute Frog Prince, false = monster!
            _m.eType[0] = (uint8_t)(esp_random() & 1u);  // 0=Wolf disguise, 1=Mushroom monster
            _m.valueA   = 0.0f; // spotlight / reveal progress 0..1
            _m.actionDone = false;
            return true;
        }
        case MG_M_SPIDER_SNIP: {
            _cmdText    = "SNIP WEB!";
            _hintText   = "TAP WHEN SCISSORS ALIGN";
            _mgDuration = 3.9f / _speedMult;
            _m.ey[0]    = 32.0f; // spider Y descending toward Red at y=78
            _m.evy[0]   = 44.0f / _mgDuration; // reaches Red right as fuse ends!
            _m.valueA   = ((esp_random() & 1u) ? 1.2f : -1.2f); // scissor sweep phase
            _m.valueB   = (3.0f + (_diffLevel - 1) * 0.55f) * (0.78f + 0.22f * _speedMult);
            _m.px       = (float)CANVAS_CX + sinf(_m.valueA) * 74.0f;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_M_GARLIC_CHOP: {
            _cmdText       = "CHOP GARLIC!";
            _hintText      = "TAP CLOVES IN ZONE";
            _mgDuration    = 4.5f / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count       = 0;
            float fallSpd  = (68.0f + _diffLevel * 9.0f) * _speedMult;
            float spacing  = 76.0f;
            for (int i = 0; i < _m.targetCount; ++i) {
                _m.ex[i]     = (float)CANVAS_CX + randf(-8.0f, 8.0f);
                _m.ey[i]     = -24.0f - (float)i * spacing;
                _m.evy[i]    = fallSpd;
                _m.eAlive[i] = true;
            }
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_M_BOOK_CATCH: {
            _cmdText    = "CATCH BOOK!";
            _hintText   = "WAIT... TAP IN HANDS";
            _mgDuration = 3.9f / _speedMult;
            _m.step     = 0; // 0=wobbling on top shelf, 1=falling
            _m.ey[0]    = 18.0f;
            _m.evy[0]   = 0.0f;
            _m.timerA   = randf(0.80f, 1.65f) / _speedMult;
            _m.actionTimer = 0.0f;
            return true;
        }
        case MG_M_MOON_ECLIPSE: {
            _cmdText    = "ECLIPSE!";
            _hintText   = "TAP TOTAL ALIGNMENT";
            _mgDuration = 3.9f / _speedMult;
            bool fromLeft = (esp_random() & 1u) == 0u;
            _m.ex[0]    = fromLeft ? 26.0f : 242.0f;
            float spd   = (86.0f + (_diffLevel - 1) * 18.0f) * (0.72f + 0.28f * _speedMult);
            _m.evx[0]   = fromLeft ? spd : -spd;
            _m.valueA   = 15.0f - (_diffLevel - 1) * 1.5f; // hit tolerance px
            _m.actionDone = false;
            return true;
        }
        case MG_M_RUNE_STOP: {
            _cmdText    = "STAR RUNE!";
            _hintText   = "TAP GOLD STAR AT TOP";
            _mgDuration = 3.9f / _speedMult;
            // Start golden star rune in lower half so it doesn't spawn on top pointer (-PI/2)
            _m.valueA   = randf(0.55f, 2.60f);
            float dir   = (esp_random() & 1u) ? 1.0f : -1.0f;
            _m.valueB   = dir * (2.55f + (_diffLevel - 1) * 0.50f) * (0.76f + 0.24f * _speedMult);
            _m.valueC   = 0.50f - (_diffLevel - 1) * 0.05f; // angular tol rad
            _m.actionDone = false;
            return true;
        }
        case MG_M_MIRROR_SMASH: {
            _cmdText    = "SMASH WITCH!";
            _hintText   = "DON'T SMASH RED!";
            _mgDuration = 4.3f / _speedMult;
            _m.flagA    = false; // starts showing Red's safe reflection
            _m.flagB    = false; // previously Witch (for 60ms coyote grace)
            _m.timerA   = randf(0.55f, 1.15f) / _speedMult;
            _m.timerB   = 1.0f;
            _m.actionTimer = 0.0f;
            _m.actionDone  = false;
            return true;
        }
        case MG_M_CAULDRON_BOIL: {
            _cmdText    = "SIMMER!";
            _hintText   = "HOLD=HEAT  LET GO=COOL";
            _mgDuration = 3.8f / _speedMult;
            _m.valueA   = 0.50f; // temperature 0..1
            _m.valueC   = 0.25f + (_diffLevel - 1) * 0.03f; // green min
            _m.valueD   = 0.75f - (_diffLevel - 1) * 0.03f; // green max
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateStageWitch(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 44. MG_M_POTION_DROP
        // -----------------------------------------------------------------
        case MG_M_POTION_DROP: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                float swing = sinf(_m.valueA);
                _m.px = (float)CANVAS_CX + swing * 78.0f;
                _m.py = 22.0f + (1.0f - cosf(swing * 0.7f)) * 12.0f;

                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    _m.pvy  = 90.0f * _speedMult;
                    addShake(1.6f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO BREW!");
                }
            } else {
                _m.pvy += 760.0f * _speedMult * _speedMult * dt;
                _m.py  += _m.pvy * dt;
                if ((esp_random() & 1u) == 0u) {
                    spawnBurst(_m.px, _m.py, 1, C_EMERALD, C_GOLD, 6.0f, 22.0f, false, 1);
                }

                if (_m.py >= 68.0f) {
                    float tol = 20.0f - (_diffLevel - 1) * 2.5f;
                    if (fabsf(_m.px - _m.ex[0]) <= tol) {
                        _m.py = 68.0f;
                        addHitstop(0.07f);
                        addShake(3.8f);
                        spawnBurst(_m.ex[0], 66.0f, 34, C_EMERALD, C_GOLD, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "ELIXIR!!");
                    } else if (_m.py >= 90.0f) {
                        spawnBurst(_m.px, 90.0f, 22, C_VIOLET, C_CRIMSON, 40.0f, 120.0f, true, 2);
                        resolveOutcome(false, "SPLAT!!");
                    }
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 45. MG_M_BROOM_RIDE
        // -----------------------------------------------------------------
        case MG_M_BROOM_RIDE: {
            float vScale = 0.85f + 0.15f * _speedMult;
            if (in.justPressed && _m.pvy > 10.0f) {
                _m.pvy = _m.pvy * 0.35f - 40.0f * vScale;
            }
            if (in.down) {
                _m.pvy -= 340.0f * vScale * dt;
                if ((esp_random() % 2u) == 0u) {
                    spawnBurst(_m.px - 14.0f, _m.py + 5.0f, 1, C_GOLD, C_VIOLET, 12.0f, 45.0f, false, 1);
                }
            } else {
                _m.pvy += 280.0f * vScale * dt;
            }
            _m.pvy = clampf(_m.pvy, -122.0f * vScale, 124.0f * vScale);
            _m.py += _m.pvy * dt;
            if (_m.py < 14.0f) { _m.py = 14.0f; _m.pvy = 10.0f; }
            if (_m.py > 90.0f) { _m.py = 90.0f; _m.pvy = -12.0f; }

            float gapHalf = 22.0f - (_diffLevel - 1) * 2.0f;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i] += _m.evx[i] * dt;
                if (fabsf(_m.ex[i] - _m.px) < 12.0f) {
                    bool hit = false;
                    if (_m.eType[i] == 0) {
                        // Tall bottom hex-pillar
                        if (_m.py + 5.0f > _m.ey[i]) hit = true;
                    } else {
                        // Top + bottom hex-gate
                        if (_m.py - 5.0f < _m.ey[i] - gapHalf || _m.py + 5.0f > _m.ey[i] + gapHalf) {
                            hit = true;
                        }
                    }
                    if (hit) {
                        spawnBurst(_m.px, _m.py, 26, C_VIOLET, C_GOLD, 45.0f, 145.0f, true, 2);
                        resolveOutcome(false, "HEXED!!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration) {
                spawnBurst(_m.px, _m.py, 24, C_GOLD, C_CYAN, 40.0f, 120.0f, false, 2);
                resolveOutcome(true, "WICKED FLY!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 46. MG_M_TOAD_KISS
        // -----------------------------------------------------------------
        case MG_M_TOAD_KISS: {
            (void)dt;
            _m.valueA = clampf((_mgTime - 0.08f) * 3.8f, 0.0f, 1.0f);
            if (_mgTime > 0.28f && in.justPressed) {
                _m.actionDone = true;
                if (_m.flagA) {
                    addHitstop(0.08f);
                    addShake(3.2f);
                    spawnBurst(164.0f, 58.0f, 34, C_PINK, C_GOLD, 45.0f, 145.0f, false, 2);
                    resolveOutcome(true, "SMOOCH!!");
                } else {
                    addShake(5.0f);
                    spawnBurst(154.0f, 62.0f, 26, C_VIOLET, C_CRIMSON, 45.0f, 130.0f, true, 2);
                    resolveOutcome(false, "YUCK!! EWW!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) {
                resolveOutcome(!_m.flagA, _m.flagA ? "NO KISS?!" : "GOOD EYE!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 47. MG_M_SPIDER_SNIP
        // -----------------------------------------------------------------
        case MG_M_SPIDER_SNIP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.ey[0] += _m.evy[0] * dt;
            _m.valueA += _m.valueB * dt;
            _m.px = (float)CANVAS_CX + sinf(_m.valueA) * 74.0f;

            if (_mgTime > 0.18f && _m.cooldown <= 0.0f && in.justPressed) {
                _m.actionTimer = 0.20f;
                float tol = 18.0f - (_diffLevel - 1) * 2.5f;
                if (fabsf(_m.px - (float)CANVAS_CX) <= tol) {
                    addHitstop(0.07f);
                    addShake(3.4f);
                    spawnBurst((float)CANVAS_CX, 22.0f, 26, C_WHITE, C_CYAN, 40.0f, 130.0f, false, 2);
                    resolveOutcome(true, "SNIPPED!!");
                    return;
                } else {
                    _m.cooldown = 0.22f;
                    _m.ey[0]   += 5.0f;
                    addShake(1.8f);
                }
            }

            if (_m.ey[0] >= 75.0f || _mgTime >= _mgDuration) {
                resolveOutcome(false, "EEEEK!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 48. MG_M_GARLIC_CHOP
        // -----------------------------------------------------------------
        case MG_M_GARLIC_CHOP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            for (int i = 0; i < _m.targetCount; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ey[i] += _m.evy[i] * dt;
                if (_m.ey[i] > 86.0f) {
                    spawnBurst(_m.ex[i], 84.0f, 14, C_CREAM, C_WOOD, 25.0f, 80.0f, true, 1);
                    resolveOutcome(false, "DROPPED IT!");
                    return;
                }
            }

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                _m.actionTimer = 0.16f;
                int bestIdx = -1;
                float bestY = -100.0f;
                for (int i = 0; i < _m.targetCount; ++i) {
                    if (!_m.eAlive[i]) continue;
                    if (_m.ey[i] >= 42.0f && _m.ey[i] <= 84.0f && _m.ey[i] > bestY) {
                        bestY = _m.ey[i];
                        bestIdx = i;
                    }
                }
                if (bestIdx >= 0) {
                    _m.eAlive[bestIdx] = false;
                    _m.count++;
                    _m.px = _m.ex[bestIdx];
                    _m.py = _m.ey[bestIdx];
                    addHitstop(0.045f);
                    addShake(3.0f);
                    addFlash(C_WHITE, 0.04f);
                    spawnBurst(_m.px, _m.py, 20, C_CREAM, C_GOLD, 45.0f, 135.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        resolveOutcome(true, "MINCED!!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.16f;
                    addShake(1.6f);
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TIME UP!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 49. MG_M_BOOK_CATCH
        // -----------------------------------------------------------------
        case MG_M_BOOK_CATCH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if (_mgTime > 0.24f && in.justPressed) {
                    _m.actionTimer = 0.20f;
                    resolveOutcome(false, "TOO EARLY!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.evy[0] = 36.0f * (0.75f + 0.25f * _speedMult);
                    addShake(1.8f);
                    spawnBurst((float)CANVAS_CX, 20.0f, 10, C_VIOLET, C_GOLD, 20.0f, 65.0f, false, 1);
                }
            } else {
                float grav = (220.0f + _diffLevel * 25.0f) * (0.75f + 0.25f * _speedMult);
                _m.evy[0] += grav * dt;
                _m.ey[0]  += _m.evy[0] * dt;

                if (in.justPressed) {
                    _m.actionTimer = 0.24f;
                    if (_m.ey[0] >= 42.0f && _m.ey[0] <= 84.0f) {
                        addHitstop(0.08f);
                        addShake(3.2f);
                        spawnBurst((float)CANVAS_CX, _m.ey[0], 30, C_GOLD, C_VIOLET, 50.0f, 155.0f, false, 2);
                        resolveOutcome(true, "GRIMOIRE!!");
                    } else {
                        resolveOutcome(false, (_m.ey[0] < 42.0f) ? "TOO HIGH!" : "TOO LATE!");
                    }
                    return;
                }

                if (_m.ey[0] > 86.0f) {
                    addShake(4.0f);
                    spawnBurst((float)CANVAS_CX, 88.0f, 20, C_VIOLET, C_CREAM, 35.0f, 105.0f, true, 2);
                    resolveOutcome(false, "DROPPED!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO SLOW!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 50. MG_M_MOON_ECLIPSE
        // -----------------------------------------------------------------
        case MG_M_MOON_ECLIPSE: {
            if (!_m.actionDone) {
                _m.ex[0] += _m.evx[0] * dt;
                if (_m.ex[0] < 24.0f)  { _m.ex[0] = 24.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }
                if (_m.ex[0] > 244.0f) { _m.ex[0] = 244.0f; _m.evx[0] = -fabsf(_m.evx[0]); }

                if (_mgTime > 0.20f && in.justPressed) {
                    _m.actionDone = true;
                    float dx = fabsf(_m.ex[0] - (float)CANVAS_CX);
                    if (dx <= _m.valueA) {
                        _m.ex[0] = (float)CANVAS_CX;
                        addHitstop(0.085f);
                        addShake(4.2f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst((float)CANVAS_CX, 50.0f, 38, C_GOLD, C_VIOLET, 55.0f, 175.0f, false, 2);
                        resolveOutcome(true, "TOTALITY!!");
                    } else {
                        resolveOutcome(false, (dx < 28.0f) ? "SO CLOSE!" : "OFF CENTER!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "MISSED IT!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 51. MG_M_RUNE_STOP
        // -----------------------------------------------------------------
        case MG_M_RUNE_STOP: {
            if (!_m.actionDone) {
                _m.valueA += _m.valueB * dt;
                while (_m.valueA >= 6.283185f) _m.valueA -= 6.283185f;
                while (_m.valueA < 0.0f)       _m.valueA += 6.283185f;

                if (_mgTime > 0.20f && in.justPressed) {
                    _m.actionDone = true;
                    // Top pointer sits at 3*PI/2 = 4.712389 rad
                    float diff = _m.valueA - 4.712389f;
                    if (diff >  3.141593f) diff -= 6.283185f;
                    if (diff < -3.141593f) diff += 6.283185f;

                    if (fabsf(diff) <= _m.valueC) {
                        _m.valueA = 4.712389f;
                        addHitstop(0.08f);
                        addShake(3.8f);
                        spawnBurst((float)CANVAS_CX, 22.0f, 34, C_GOLD, C_EMERALD, 50.0f, 155.0f, false, 2);
                        resolveOutcome(true, "CAST SPELL!");
                    } else {
                        spawnBurst((float)CANVAS_CX, 56.0f, 24, C_VIOLET, C_CRIMSON, 45.0f, 130.0f, false, 2);
                        resolveOutcome(false, "BACKFIRED!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "FIZZLED!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 52. MG_M_MIRROR_SMASH
        // -----------------------------------------------------------------
        case MG_M_MIRROR_SMASH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            _m.timerB += dt;
            _m.timerA -= dt;

            if (_m.timerA <= 0.0f) {
                _m.flagB  = _m.flagA;
                _m.flagA  = !_m.flagA;
                _m.timerB = 0.0f;
                if (_m.flagA) {
                    // Witch appears!
                    _m.timerA = (0.82f - (_diffLevel - 1) * 0.12f) / (0.82f + 0.18f * _speedMult);
                    _m.actionTimer = 0.16f;
                    addShake(2.2f);
                } else {
                    // Red returns
                    _m.timerA = randf(0.45f, 0.78f) / _speedMult;
                }
            }

            if (_mgTime > 0.22f && in.justPressed) {
                _m.actionDone = true;
                bool hitWitch = _m.flagA || (_m.flagB && _m.timerB < 0.065f);
                if (hitWitch) {
                    _m.flagA = true;
                    addHitstop(0.08f);
                    addShake(5.0f);
                    addFlash(C_WHITE, 0.07f);
                    spawnBurst((float)CANVAS_CX, 52.0f, 38, C_CYAN, C_WHITE, 55.0f, 175.0f, true, 2);
                    resolveOutcome(true, "SHATTERED!");
                } else {
                    addShake(4.2f);
                    spawnBurst((float)CANVAS_CX, 52.0f, 22, C_CRIMSON, C_CYAN, 40.0f, 120.0f, true, 2);
                    resolveOutcome(false, "7 YRS CURSE!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "HAUNTED!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 53. MG_M_CAULDRON_BOIL
        // -----------------------------------------------------------------
        case MG_M_CAULDRON_BOIL: {
            float heatRate = (0.68f + _diffLevel * 0.08f) * _speedMult;
            float coolRate = (0.58f + _diffLevel * 0.08f) * _speedMult;
            float surge    = sinf(_mgTime * 4.2f) * (0.12f + _diffLevel * 0.05f);

            if (in.down) {
                _m.valueA += (heatRate + surge) * dt;
                if ((esp_random() % 2u) == 0u) {
                    spawnBurst((float)CANVAS_CX, 88.0f, 1, C_ORANGE, C_GOLD, 16.0f, 52.0f, false, 2);
                }
            } else {
                _m.valueA += (-coolRate + surge) * dt;
            }

            if (_m.valueA <= 0.03f) {
                _m.valueA = 0.0f;
                spawnBurst((float)CANVAS_CX, 68.0f, 26, C_CYAN, C_WHITE, 35.0f, 110.0f, true, 2);
                resolveOutcome(false, "FROZEN!!");
                return;
            }
            if (_m.valueA >= 0.97f) {
                _m.valueA = 1.0f;
                addShake(6.0f);
                spawnBurst((float)CANVAS_CX, 66.0f, 38, C_ORANGE, C_VIOLET, 60.0f, 175.0f, true, 2);
                resolveOutcome(false, "KA-BOOM!!");
                return;
            }

            if (_mgTime >= _mgDuration) {
                bool inGreen = (_m.valueA >= _m.valueC - 0.04f && _m.valueA <= _m.valueD + 0.04f);
                if (inGreen) {
                    addHitstop(0.06f);
                    spawnBurst((float)CANVAS_CX, 64.0f, 32, C_EMERALD, C_GOLD, 45.0f, 145.0f, false, 2);
                    resolveOutcome(true, "GOOD BREW!");
                } else {
                    resolveOutcome(false, (_m.valueA < _m.valueC) ? "TOO COLD!" : "OVERBOILED!");
                }
            }
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageWitch(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 44. MG_M_POTION_DROP
        // -----------------------------------------------------------------
        case MG_M_POTION_DROP: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            int cx = (int)_m.ex[0], cy = (int)_m.ey[0];
            float tol = 20.0f - (_diffLevel - 1) * 2.5f;
            bool aligned = (_m.step == 0 && fabsf(_m.px - _m.ex[0]) <= tol);

            // Vertical dotted drop-alignment guide when lined up!
            if (_outcome == Outcome::PENDING) {
                gfx.drawDottedLine((int)_m.px, (int)_m.py + 8, (int)_m.px, 68,
                                   aligned ? C_EMERALD : rgb565BE(96, 72, 128), 4);
            }

            // Witch (left) & Red (right) cheering/watching!
            AnimId wAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, wAnim, _mgTime * 1.6f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
            gfx.fillEllipseShadow(38, 94, 16, 4);
            gfx.fillEllipseShadow(232, 94, 14, 4);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, 38,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,   rFr, 232, 94, 2, true);

            // Bubbling Cauldron!
            uint16_t brewCol = (_outcome == Outcome::WON) ? C_GOLD
                             : (_outcome == Outcome::LOST ? C_CRIMSON
                             : (aligned ? C_EMERALD : C_VIOLET));
            MgScenes::drawCauldron(gfx, cx, cy, _mgTime, brewCol);
            if (aligned && _outcome == Outcome::PENDING) {
                gfx.drawHLine(cx - 18, cy - 16, 36, C_GOLD);
            }

            // Swinging/falling magical ingredient!
            if (_outcome != Outcome::WON) {
                int ix = (int)_m.px, iy = (int)_m.py;
                if (_m.step == 0) {
                    gfx.drawLine(CANVAS_CX, 0, ix, iy - 6, C_GOLD, 1);
                    gfx.fillCircle(CANVAS_CX, 2, 3, C_AMBER);
                }
                gfx.fillCircleBlend50(ix, iy, 11, aligned ? C_EMERALD : C_VIOLET);
                if (_m.eType[0] == 0) {
                    // Glowing Witch Eyeball!
                    gfx.fillCircle(ix, iy, 7, C_WHITE);
                    gfx.drawCircle(ix, iy, 7, C_OUTLINE);
                    gfx.fillCircle(ix, iy + 1, 4, C_EMERALD);
                    gfx.fillCircle(ix, iy + 1, 2, C_BLACK);
                    gfx.putPixel(ix - 2, iy - 2, C_WHITE);
                } else if (_m.eType[0] == 1) {
                    // Magic Violet Toadstool!
                    gfx.fillRect(ix - 2, iy + 1, 5, 6, C_CREAM);
                    gfx.fillCircle(ix, iy - 1, 7, C_PINK);
                    gfx.fillRect(ix - 7, iy + 1, 15, 2, C_VIOLET);
                    gfx.putPixel(ix - 3, iy - 3, C_WHITE);
                    gfx.putPixel(ix + 2, iy - 4, C_WHITE);
                    gfx.putPixel(ix + 3, iy - 1, C_WHITE);
                } else {
                    // Golden Star Crystal!
                    gfx.fillTriangle(ix, iy - 8, ix - 6, iy, ix + 6, iy, C_GOLD);
                    gfx.fillTriangle(ix, iy + 8, ix - 6, iy, ix + 6, iy, C_AMBER);
                    gfx.fillCircle(ix, iy, 3, C_WHITE);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 45. MG_M_BROOM_RIDE
        // -----------------------------------------------------------------
        case MG_M_BROOM_RIDE: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            // Scrolling starry clouds & distant haunted silhouettes
            int off = ((int)(_mgTime * 68.0f * _speedMult)) % 64;
            for (int x = -64; x < CANVAS_W + 64; x += 64) {
                int cx = x - off;
                gfx.fillCircleBlend50(cx + 22, 18, 12, rgb565BE(44, 24, 72));
                gfx.fillCircleBlend50(cx + 36, 20, 10, rgb565BE(44, 24, 72));
            }

            // Glowing Obsidian Hex-Pillars!
            int gapHalf = (int)(22.0f - (_diffLevel - 1) * 2.0f);
            for (int i = 0; i < _m.count; ++i) {
                int px = (int)_m.ex[i];
                if (px < -24 || px > CANVAS_W + 24) continue;

                auto drawHexPillar = [&](int x, int y0, int y1, bool capBottom) {
                    int h = y1 - y0;
                    if (h <= 0) return;
                    gfx.fillRect(x - 10, y0, 20, h, rgb565BE(34, 16, 56));
                    gfx.drawRect(x - 10, y0, 20, h, C_VIOLET);
                    gfx.drawVLine(x - 6, y0 + 2, h - 4, rgb565BE(74, 34, 112));
                    // Glowing horizontal hex rune rings
                    for (int ry = y0 + 8; ry < y1 - 6; ry += 12) {
                        gfx.drawHLine(x - 7, ry, 14, C_PINK);
                    }
                    // Crystal rim cap
                    int capY = capBottom ? (y1 - 6) : y0;
                    gfx.fillRoundedRect(x - 12, capY, 24, 6, C_VIOLET);
                    gfx.drawHLine(x - 10, capY + 2, 20, C_CYAN);
                };

                if (_m.eType[i] == 0) {
                    int topY = (int)_m.ey[i];
                    drawHexPillar(px, topY, 106, false);
                } else {
                    int gy = (int)_m.ey[i];
                    drawHexPillar(px, 0, gy - gapHalf, true);
                    drawHexPillar(px, gy + gapHalf, 106, false);
                }
            }

            // Broomstick + Red Riding Hood!
            int bx = (int)_m.px, by = (int)_m.py;
            int tilt = (int)clampf(_m.pvy * 0.05f, -5.0f, 5.0f);
            // Golden straw tail
            gfx.fillTriangle(bx - 12, by + 5 - tilt, bx - 25, by + 1 - tilt, bx - 25, by + 10 - tilt, C_AMBER);
            gfx.drawLine(bx - 14, by + 5 - tilt, bx - 24, by + 5 - tilt, C_GOLD, 2);
            // Wooden broom handle
            gfx.drawLine(bx - 14, by + 5 - tilt, bx + 18, by + 4 + tilt, C_WOOD, 3);
            gfx.drawLine(bx - 14, by + 4 - tilt, bx + 18, by + 3 + tilt, C_AMBER, 1);

            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _btnDownVisual ? ANIM_SPECIAL : ANIM_RUN, _mgTime * 2.0f);
            gfx.drawSprite(SPR_RED, rFr, bx + 1, by - 4, 1, false,
                           (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 46. MG_M_TOAD_KISS
        // -----------------------------------------------------------------
        case MG_M_TOAD_KISS: {
            MgScenes::drawBg(gfx, BG_CHAPEL_GLASS, _mgTime);

            // Dramatic golden spotlight cone onto pedestal!
            gfx.fillTriangle(164, 0, 118, 92, 210, 92, _m.flagA ? C_GOLD : C_VIOLET, true);

            // Carved stone pedestal (cx = 164, topY = 72)
            gfx.fillRoundedRect(136, 72, 56, 8, C_STONE);
            gfx.fillRect(144, 80, 40, 26, C_STONE_DK);
            gfx.drawRect(136, 72, 56, 8, C_WHITE);
            gfx.drawHLine(146, 86, 36, C_STONE);

            // Subject on pedestal!
            if (_m.valueA > 0.35f) {
                if (_m.flagA) {
                    if (_outcome == Outcome::WON) {
                        // Transformed sparkling Golden Crown Prince silhouette + hearts!
                        int lift = (int)(sinf(_outcomeTime * 12.0f) * 3.0f);
                        gfx.fillCircleBlend50(164, 48 + lift, 22, C_GOLD);
                        gfx.fillRoundedRect(154, 46 + lift, 20, 26, C_SKY);
                        gfx.fillCircle(164, 40 + lift, 9, C_CREAM);
                        gfx.fillCircle(161, 39 + lift, 1, C_BLACK);
                        gfx.fillCircle(167, 39 + lift, 1, C_BLACK);
                        // Shining golden crown
                        gfx.fillRect(157, 29 + lift, 14, 4, C_GOLD);
                        gfx.fillTriangle(157, 29 + lift, 159, 23 + lift, 162, 29 + lift, C_GOLD);
                        gfx.fillTriangle(162, 29 + lift, 164, 21 + lift, 166, 29 + lift, C_WHITE);
                        gfx.fillTriangle(166, 29 + lift, 169, 23 + lift, 171, 29 + lift, C_GOLD);
                        gfx.drawHeart(140, 32 - (int)(_outcomeTime * 22.0f), true);
                        gfx.drawHeart(188, 36 - (int)(_outcomeTime * 18.0f), true);
                    } else {
                        // Cute emerald Frog Prince!
                        int hop = (int)(fabsf(sinf(_mgTime * 5.0f)) * 3.0f);
                        int fx = 164, fy = 58 - hop;
                        // Plump green frog body & belly
                        gfx.fillCircle(fx - 12, fy + 8, 6, C_GRASS);
                        gfx.fillCircle(fx + 12, fy + 8, 6, C_GRASS);
                        gfx.fillCircle(fx, fy + 3, 14, C_EMERALD);
                        gfx.drawCircle(fx, fy + 3, 14, C_OUTLINE);
                        gfx.fillCircle(fx, fy + 8, 9, C_CREAM);
                        // Big cute frog eyes!
                        gfx.fillCircle(fx - 7, fy - 9, 6, C_EMERALD);
                        gfx.fillCircle(fx + 7, fy - 9, 6, C_EMERALD);
                        gfx.fillCircle(fx - 7, fy - 9, 4, C_WHITE);
                        gfx.fillCircle(fx + 7, fy - 9, 4, C_WHITE);
                        gfx.fillCircle(fx - 7, fy - 9, 2, C_BLACK);
                        gfx.fillCircle(fx + 7, fy - 9, 2, C_BLACK);
                        // Rosy cheeks + cute smile
                        gfx.fillCircle(fx - 9, fy + 2, 2, C_PINK);
                        gfx.fillCircle(fx + 9, fy + 2, 2, C_PINK);
                        gfx.drawHLine(fx - 5, fy + 3, 10, C_OUTLINE);
                        // Tiny shiny golden crown!
                        gfx.fillRect(fx - 5, fy - 17, 10, 3, C_GOLD);
                        gfx.fillTriangle(fx - 5, fy - 17, fx - 4, fy - 22, fx - 2, fy - 17, C_GOLD);
                        gfx.fillTriangle(fx - 2, fy - 17, fx,     fy - 23, fx + 2, fy - 17, C_WHITE);
                        gfx.fillTriangle(fx + 2, fy - 17, fx + 4, fy - 22, fx + 5, fy - 17, C_GOLD);
                        gfx.drawHeart(fx + 22, fy - 12 - ((int)(_mgTime * 14.0f) % 8), true);
                    }
                } else {
                    // Disguised Wolf or Mushroom Monster!
                    SpriteId mon = (_m.eType[0] == 0) ? SPR_WOLF_DISGUISE : SPR_MUSHROOM;
                    AnimId mAnim = (_outcome == Outcome::LOST) ? ANIM_ATTACK : ANIM_IDLE;
                    uint8_t mFr  = GfxCanvas::animFrame(mon, mAnim, _mgTime * 1.8f);
                    gfx.drawSpriteFeet(mon, mFr, 164, 74, 2, true,
                                       (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
                    // Crooked fake paper frog crown slipping off!
                    gfx.fillRect(156, 22, 12, 4, C_GRASS);
                    gfx.drawLine(156, 22, 168, 25, C_CRIMSON, 1);
                    if (_outcome == Outcome::PENDING && (((int)(_mgTime * 10.0f)) & 1) == 0) {
                        gfx.drawTextOutlined(186, 28, _m.eType[0] == 0 ? "GRR!" : "HISS!",
                                             C_RED_BRIGHT, C_OUTLINE, 1);
                    }
                }
            }

            // Velvet reveal curtain parting horizontally at very start
            if (_m.valueA < 0.98f) {
                int cw = (int)((1.0f - _m.valueA) * 52.0f);
                gfx.fillRect(114, 12, cw, 62, C_CRIMSON);
                gfx.fillRect(214 - cw, 12, cw, 62, C_CRIMSON);
            }

            // Red leaning in to kiss!
            int redX = _m.actionDone ? 118 : 74;
            AnimId rAnim = _m.actionDone ? (_m.flagA ? ANIM_SPECIAL : ANIM_HIT) : ANIM_IDLE;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.6f);
            gfx.fillEllipseShadow(redX, 96, 14, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, redX, 96, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            if (_m.actionDone && _m.flagA) {
                gfx.drawHeart(138, 56, true);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 47. MG_M_SPIDER_SNIP
        // -----------------------------------------------------------------
        case MG_M_SPIDER_SNIP: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            // Corner cobweb lines!
            for (int i = 0; i < 4; ++i) {
                gfx.drawLine(0, 0, 44 - i * 8, 8 + i * 10, rgb565BE(96, 92, 126), 1);
                gfx.drawLine(CANVAS_W - 1, 0, CANVAS_W - 45 + i * 8, 8 + i * 10, rgb565BE(96, 92, 126), 1);
            }

            float tol = 18.0f - (_diffLevel - 1) * 2.5f;
            bool aligned = (fabsf(_m.px - (float)CANVAS_CX) <= tol);

            // Snip alignment target brackets on the silk thread at y = 22!
            if (_outcome == Outcome::PENDING) {
                uint16_t zCol = aligned ? C_EMERALD : C_GOLD;
                gfx.drawHLine(CANVAS_CX - 12, 22, 7, zCol);
                gfx.drawHLine(CANVAS_CX + 6,  22, 7, zCol);
                gfx.fillCircleBlend50(CANVAS_CX, 22, aligned ? 9 : 6, zCol);
            }

            // Creepy Spider & Silk Thread!
            if (_outcome == Outcome::WON) {
                // Cut thread stub dangling from top, spider plummeting down-right!
                gfx.drawVLine(CANVAS_CX, 0, 22, C_WHITE);
                int fallX = CANVAS_CX + (int)(_outcomeTime * 110.0f);
                int fallY = (int)_m.ey[0] + (int)(_outcomeTime * _outcomeTime * 260.0f);
                gfx.fillCircle(fallX, fallY, 7, C_NIGHT);
                gfx.drawCircle(fallX, fallY, 7, C_VIOLET);
            } else {
                int sy = (int)_m.ey[0];
                if (sy < 12) sy = 12;
                MgScenes::drawSpider(gfx, CANVAS_CX, sy, 0);
                // Highlight the snip-section of thread!
                if (aligned) gfx.drawVLine(CANVAS_CX, 16, 12, C_EMERALD);
            }

            // Red terrified underneath (shivers as spider gets close!)
            int shiver = (_outcome == Outcome::PENDING && _m.ey[0] > 50.0f)
                       ? (((int)(_mgTime * 36.0f) & 1) ? 2 : -2) : 0;
            AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL
                         : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
            gfx.fillEllipseShadow(CANVAS_CX, 100, 14, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX + shiver, 100, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // Gleaming Swinging Scissors at (_m.px, 22)!
            int sx = (int)_m.px, sy = 22;
            bool closed = (_m.actionTimer > 0.0f || _outcome == Outcome::WON);
            int spread = closed ? 1 : 8;
            uint16_t bladeCol = (_m.cooldown > 0.0f) ? C_STONE : (aligned ? C_WHITE : C_CREAM);
            // Silver V-blades pointing left-to-center (pivoting at sx, sy)
            gfx.drawLine(sx, sy, sx - 12, sy - spread, bladeCol, 2);
            gfx.drawLine(sx, sy, sx - 12, sy + spread, bladeCol, 2);
            gfx.drawLine(sx, sy, sx + 12, sy - spread, bladeCol, 2);
            gfx.drawLine(sx, sy, sx + 12, sy + spread, bladeCol, 2);
            gfx.fillCircle(sx, sy, 2, C_GOLD);
            // Golden scissor finger rings
            gfx.drawCircle(sx + 15, sy - (closed ? 4 : 9), 4, C_GOLD);
            gfx.drawCircle(sx + 15, sy + (closed ? 4 : 9), 4, C_GOLD);
            break;
        }

        // -----------------------------------------------------------------
        // 48. MG_M_GARLIC_CHOP
        // -----------------------------------------------------------------
        case MG_M_GARLIC_CHOP: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            // Thick wooden chopping block center-bottom!
            gfx.fillRoundedRect(90, 82, 88, 18, C_WOOD);
            gfx.fillRect(92, 82, 84, 5, C_AMBER);
            gfx.drawRect(90, 82, 88, 18, C_WOOD_DARK);

            // Glowing horizontal SLICE ZONE!
            bool anyInZone = false;
            for (int i = 0; i < _m.targetCount; ++i) {
                if (_m.eAlive[i] && _m.ey[i] >= 42.0f && _m.ey[i] <= 84.0f) anyInZone = true;
            }
            uint16_t zCol = anyInZone ? C_EMERALD : C_GOLD;
            gfx.fillRectBlend50(92, 46, 84, 32, anyInZone ? rgb565BE(24, 96, 56) : rgb565BE(46, 30, 72));
            gfx.drawDottedLine(92, 62, 176, 62, zCol, 4);
            gfx.drawHLine(92, 46, 84, zCol);
            gfx.drawHLine(92, 78, 84, zCol);

            // Red (left) with cleaver + bubbling Cauldron (right)!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 56, 94, 2, false);
            MgScenes::drawCauldron(gfx, 224, 82, _mgTime, C_EMERALD);

            // Falling Garlic Cloves!
            for (int i = 0; i < _m.targetCount; ++i) {
                if (!_m.eAlive[i]) continue;
                int gx = (int)_m.ex[i], gy = (int)_m.ey[i];
                if (gy < -12 || gy > 102) continue;
                bool inZ = (gy >= 42 && gy <= 84);
                if (inZ) gfx.fillCircleBlend50(gx, gy, 11, C_EMERALD);
                // Plump pixel garlic bulb!
                gfx.fillCircle(gx - 3, gy + 2, 5, C_CREAM);
                gfx.fillCircle(gx + 3, gy + 2, 5, C_CREAM);
                gfx.fillCircle(gx,     gy + 1, 6, C_WHITE);
                gfx.fillTriangle(gx - 4, gy - 2, gx, gy - 10, gx + 4, gy - 2, C_CREAM);
                gfx.drawVLine(gx, gy - 11, 4, C_GRASS_HI); // green garlic sprout!
                gfx.drawVLine(gx - 2, gy - 2, 7, rgb565BE(190, 170, 210));
                gfx.drawVLine(gx + 2, gy - 2, 7, rgb565BE(190, 170, 210));
            }

            // Blazing horizontal cleaver slice flash!
            if (_m.actionTimer > 0.04f) {
                int sy = (_m.py > 30.0f && _m.py < 86.0f) ? (int)_m.py : 62;
                gfx.drawLine(76, sy + 2, 192, sy - 4, C_CYAN, 3);
                gfx.drawLine(76, sy + 1, 192, sy - 5, C_WHITE, 1);
            }

            // Clove progress pips top-right
            for (int i = 0; i < _m.targetCount; ++i) {
                int px = 210 + i * 15;
                gfx.fillCircle(px, 10, 5, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(px, 10, 5, C_WHITE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 49. MG_M_BOOK_CATCH
        // -----------------------------------------------------------------
        case MG_M_BOOK_CATCH: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            // Tall wooden upper spellbook shelf spanning across top (y = 22)
            gfx.fillRect(62, 22, 144, 5, C_WOOD);
            gfx.drawRect(62, 22, 144, 5, C_WOOD_DARK);
            // Decorative potion jars flanking the spellbook on shelf
            gfx.fillRect(74, 12, 7, 10, C_CYAN);
            gfx.fillRect(86, 14, 6, 8,  C_PINK);
            gfx.fillRect(178, 12, 7, 10, C_EMERALD);
            gfx.fillRect(190, 14, 6, 8,  C_AMBER);

            // Catch Zone brackets around Red's waiting hands (y = 44..82)!
            bool inHands = (_m.step == 1 && _m.ey[0] >= 42.0f && _m.ey[0] <= 84.0f);
            if (_outcome == Outcome::PENDING) {
                uint16_t cCol = inHands ? C_EMERALD : C_GOLD;
                gfx.drawVLine(108, 46, 34, cCol);
                gfx.drawVLine(160, 46, 34, cCol);
                gfx.drawHLine(108, 46, 8, cCol);  gfx.drawHLine(152, 46, 8, cCol);
                gfx.drawHLine(108, 80, 8, cCol);  gfx.drawHLine(152, 80, 8, cCol);
                if (inHands) {
                    gfx.fillRectBlend50(110, 48, 48, 30, C_EMERALD);
                    gfx.drawTextOutlined(168, 56, "NOW!", C_EMERALD, C_OUTLINE, 1);
                } else if (_m.step == 0 && _bannerTimer <= 0.0f) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 34, "WAIT...", C_CREAM, C_OUTLINE, 1);
                }
            }

            // Red waiting directly below!
            AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL
                         : (_outcome == Outcome::LOST ? ANIM_HIT
                         : (_m.actionTimer > 0.0f ? ANIM_ATTACK : ANIM_IDLE));
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
            gfx.fillEllipseShadow(CANVAS_CX, 100, 14, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, 100, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // Ornate Floating / Falling Witch Spellbook!
            int wob = (_m.step == 0 && _m.timerA < 0.45f)
                    ? (((int)(_mgTime * 48.0f) & 1) ? 2 : -2) : 0;
            int bx = CANVAS_CX + wob;
            int by = (int)_m.ey[0];
            if (_outcome == Outcome::WON) by = 58 - (int)(fabsf(sinf(_outcomeTime * 10.0f)) * 4.0f);
            gfx.fillCircleBlend50(bx, by, 14, (_outcome == Outcome::WON) ? C_GOLD : C_VIOLET);
            // Purple-crimson leather grimoire cover + golden trim + cream pages!
            gfx.fillRoundedRect(bx - 12, by - 8, 24, 16, rgb565BE(118, 24, 148));
            gfx.fillRect(bx - 10, by + 5, 20, 3, C_CREAM); // fluttering pages
            gfx.drawRect(bx - 12, by - 8, 24, 16, C_GOLD);
            // Glowing golden rune star on book cover
            gfx.drawHLine(bx - 4, by - 1, 9, C_GOLD);
            gfx.drawVLine(bx,     by - 5, 9, C_GOLD);
            gfx.putPixel(bx, by - 1, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 50. MG_M_MOON_ECLIPSE
        // -----------------------------------------------------------------
        case MG_M_MOON_ECLIPSE: {
            float dx = fabsf(_m.ex[0] - (float)CANVAS_CX);
            float dark01 = clampf(1.0f - dx / 92.0f, 0.0f, 1.0f);
            if (_outcome == Outcome::WON) dark01 = 1.0f;

            // Sky dramatically darkens from golden dusk -> cosmic midnight as eclipse aligns!
            uint8_t r0 = (uint8_t)(46.0f * (1.0f - dark01) + 4.0f * dark01);
            uint8_t g0 = (uint8_t)(24.0f * (1.0f - dark01) + 4.0f * dark01);
            uint8_t b0 = (uint8_t)(78.0f * (1.0f - dark01) + 18.0f * dark01);
            uint8_t r1 = (uint8_t)(176.0f * (1.0f - dark01) + 16.0f * dark01);
            uint8_t g1 = (uint8_t)(82.0f * (1.0f - dark01) + 10.0f * dark01);
            uint8_t b1 = (uint8_t)(64.0f * (1.0f - dark01) + 34.0f * dark01);
            gfx.fillGradientV(0, 106, r0, g0, b0, r1, g1, b1);

            // Stars emerge as the moon approaches totality!
            if (dark01 > 0.25f) {
                for (int i = 0; i < 24; ++i) {
                    int sx = (i * 47 + 13) % CANVAS_W;
                    int sy = 6 + ((i * 23) % 72);
                    gfx.putPixel(sx, sy, (dark01 > 0.75f && ((i + (int)(_mgTime * 6.0f)) & 1) == 0) ? C_WHITE : C_GOLD);
                }
            }

            // Radiant Sun at center (134, 48)!
            bool aligned = (dx <= _m.valueA);
            int sunR = 20;
            gfx.fillCircleBlend50(CANVAS_CX, 48, aligned ? 34 : 28, aligned ? C_WHITE : C_AMBER);
            // Animated solar corona rays
            for (int i = 0; i < 12; ++i) {
                float a = (float)i * 0.5236f + _mgTime * 0.8f;
                int len = aligned ? 35 : 26;
                gfx.drawLine(CANVAS_CX, 48,
                             CANVAS_CX + (int)(cosf(a) * len),
                             48 + (int)(sinf(a) * len),
                             aligned ? C_WHITE : C_GOLD, aligned ? 2 : 1);
            }
            gfx.fillCircle(CANVAS_CX, 48, sunR, C_GOLD);
            gfx.fillCircle(CANVAS_CX, 48, sunR - 4, C_CREAM);

            // Gliding Dark Moon!
            int mx = (int)_m.ex[0];
            gfx.fillCircle(mx, 48, 19, rgb565BE(14, 10, 30));
            gfx.drawCircle(mx, 48, 19, aligned ? C_WHITE : rgb565BE(52, 42, 86));
            // Subtle moon craters
            gfx.fillCircle(mx - 6, 44, 3, rgb565BE(24, 20, 48));
            gfx.fillCircle(mx + 5, 52, 4, rgb565BE(24, 20, 48));

            // Glowing Diamond-Ring flash when aligned!
            if (aligned) {
                gfx.drawRingThick(CANVAS_CX, 48, 21, 2, C_GOLD);
                gfx.fillCircle(CANVAS_CX + 14, 34, 4, C_WHITE);
            }

            // Witch hilltop silhouettes below
            gfx.fillTriangle(0, 106, 0, 78, 92, 106, C_NIGHT);
            gfx.fillTriangle(176, 106, 268, 78, 268, 106, C_NIGHT);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,   (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.4f);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, 34,  96, 1, false);
            gfx.drawSpriteFeet(SPR_RED,   rFr, 234, 96, 1, true);
            break;
        }

        // -----------------------------------------------------------------
        // 51. MG_M_RUNE_STOP
        // -----------------------------------------------------------------
        case MG_M_RUNE_STOP: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            int cx = CANVAS_CX, cy = 58, rad = 32;
            float diff = _m.valueA - 4.712389f;
            if (diff >  3.141593f) diff -= 6.283185f;
            if (diff < -3.141593f) diff += 6.283185f;
            bool inZone = (fabsf(diff) <= _m.valueC);

            // Arcane Summoning Circle!
            gfx.fillCircleBlend50(cx, cy, rad + 4, (_outcome == Outcome::WON) ? C_GOLD : rgb565BE(46, 16, 82));
            gfx.drawRingThick(cx, cy, rad, 2, inZone ? C_EMERALD : C_VIOLET);
            gfx.drawCircle(cx, cy, rad - 8, rgb565BE(110, 62, 168));

            // Compute 3 evenly-spaced rune positions + connecting arcane triangle!
            int rx[3], ry[3];
            for (int i = 0; i < 3; ++i) {
                float a = _m.valueA + (float)i * 2.094395f;
                rx[i] = cx + (int)(cosf(a) * (float)rad);
                ry[i] = cy + (int)(sinf(a) * (float)rad);
            }
            gfx.drawLine(rx[0], ry[0], rx[1], ry[1], rgb565BE(96, 52, 148), 1);
            gfx.drawLine(rx[1], ry[1], rx[2], ry[2], rgb565BE(96, 52, 148), 1);
            gfx.drawLine(rx[2], ry[2], rx[0], ry[0], rgb565BE(96, 52, 148), 1);

            // Top Golden Pointer Arrow at (134, 10..20)!
            uint16_t ptrCol = inZone ? C_EMERALD : C_GOLD;
            gfx.fillTriangle(cx, 22, cx - 8, 10, cx + 8, 10, ptrCol);
            gfx.drawLine(cx - 8, 10, cx, 22, C_WHITE, 1);
            gfx.drawLine(cx + 8, 10, cx, 22, C_WHITE, 1);

            // Draw the 3 Magic Rune Medallions!
            for (int i = 0; i < 3; ++i) {
                if (i == 0) {
                    // GOLDEN STAR RUNE (TARGET!)
                    gfx.fillCircleBlend50(rx[0], ry[0], 14, inZone ? C_EMERALD : C_GOLD);
                    gfx.fillCircle(rx[0], ry[0], 10, C_GOLD);
                    gfx.drawCircle(rx[0], ry[0], 10, C_WHITE);
                    // Bright 8-point magic star inside
                    gfx.drawHLine(rx[0] - 6, ry[0], 13, C_WHITE);
                    gfx.drawVLine(rx[0], ry[0] - 6, 13, C_WHITE);
                    gfx.drawLine(rx[0] - 4, ry[0] - 4, rx[0] + 4, ry[0] + 4, C_CREAM, 1);
                    gfx.drawLine(rx[0] - 4, ry[0] + 4, rx[0] + 4, ry[0] - 4, C_CREAM, 1);
                } else if (i == 1) {
                    // CRIMSON X-HEX RUNE (DECOY)
                    gfx.fillCircle(rx[1], ry[1], 9, rgb565BE(118, 22, 52));
                    gfx.drawCircle(rx[1], ry[1], 9, C_CRIMSON);
                    gfx.drawLine(rx[1] - 4, ry[1] - 4, rx[1] + 4, ry[1] + 4, C_PINK, 2);
                    gfx.drawLine(rx[1] - 4, ry[1] + 4, rx[1] + 4, ry[1] - 4, C_PINK, 2);
                } else {
                    // CYAN MOON RUNE (DECOY)
                    gfx.fillCircle(rx[2], ry[2], 9, rgb565BE(18, 54, 96));
                    gfx.drawCircle(rx[2], ry[2], 9, C_CYAN);
                    gfx.fillCircle(rx[2] - 1, ry[2], 5, C_CYAN);
                    gfx.fillCircle(rx[2] + 2, ry[2] - 1, 4, rgb565BE(18, 54, 96));
                }
            }

            // Witch (left) & Red (right) channeling the rune ring
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,   (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, 36,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,   rFr, 232, 94, 2, true);
            break;
        }

        // -----------------------------------------------------------------
        // 52. MG_M_MIRROR_SMASH
        // -----------------------------------------------------------------
        case MG_M_MIRROR_SMASH: {
            MgScenes::drawBg(gfx, BG_CHAPEL_GLASS, _mgTime);

            // Flickering candles flanking the haunted mirror!
            MgScenes::drawCandle(gfx, 46,  66, true, _mgTime);
            MgScenes::drawCandle(gfx, 222, 66, true, _mgTime + 0.5f);

            // Ornate Gold Haunted Mirror Frame centered at (134, 52)
            int mx = 94, my = 12, mw = 80, mh = 80;
            gfx.fillRoundedRect(mx - 5, my - 4, mw + 10, mh + 8, C_AMBER);
            gfx.drawRect(mx - 5, my - 4, mw + 10, mh + 8, C_GOLD);
            gfx.fillCircle(CANVAS_CX, my - 4, 5, C_CRIMSON);
            gfx.drawCircle(CANVAS_CX, my - 4, 5, C_GOLD);

            // Mirror Glass Interior!
            uint16_t glassBg = _m.flagA ? rgb565BE(56, 12, 68) : rgb565BE(30, 56, 86);
            gfx.fillRoundedRect(mx, my, mw, mh, glassBg);
            // Diagonal reflective sheen streaks
            gfx.drawLine(mx + 8,  my + 22, mx + 26, my + 4,  rgb565BE(96, 134, 174), 2);
            gfx.drawLine(mx + 50, my + 74, mx + 74, my + 50, rgb565BE(96, 134, 174), 1);

            // Reflection Subject: Red (SAFE) vs Evil Witch (SMASH!)
            if (_m.flagA) {
                int jit = (_outcome == Outcome::PENDING) ? (((int)(_mgTime * 36.0f) & 1) ? 2 : -2) : 0;
                uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, ANIM_ATTACK, _mgTime * 2.2f);
                gfx.drawSpriteFeet(SPR_WITCH, wFr, CANVAS_CX + jit, my + mh - 6, 2, false,
                                   (_m.actionTimer > 0.0f) ? TINT_WHITE : TINT_NONE);
                if (_outcome == Outcome::PENDING) {
                    gfx.drawRect(mx, my, mw, mh, C_RED_BRIGHT);
                    gfx.drawTextOutlined(mx + mw + 8, 42, "SMASH!", C_RED_BRIGHT, C_OUTLINE, 1);
                }
            } else {
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::LOST) ? ANIM_HIT : ANIM_IDLE, _mgTime * 1.4f);
                gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, my + mh - 6, 2, false,
                                   (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            }

            // Jagged Glass Shatter Cracks once tapped!
            if (_m.actionDone) {
                gfx.drawLine(CANVAS_CX, 52, mx + 4,      my + 6,      C_WHITE, 2);
                gfx.drawLine(CANVAS_CX, 52, mx + mw - 4, my + 12,     C_WHITE, 2);
                gfx.drawLine(CANVAS_CX, 52, mx + 8,      my + mh - 6, C_CYAN,  2);
                gfx.drawLine(CANVAS_CX, 52, mx + mw - 6, my + mh - 4, C_WHITE, 2);
                gfx.drawLine(CANVAS_CX, 52, CANVAS_CX,   my + 2,      C_CYAN,  1);
                gfx.drawLine(CANVAS_CX, 52, mx + 2,      54,          C_CYAN,  1);
                gfx.fillCircle(CANVAS_CX, 52, 4, C_WHITE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 53. MG_M_CAULDRON_BOIL
        // -----------------------------------------------------------------
        case MG_M_CAULDRON_BOIL: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            bool cold  = (_m.valueA < _m.valueC);
            bool hot   = (_m.valueA > _m.valueD);
            bool green = (!cold && !hot);

            // Variable Magical Fire underneath cauldron!
            int flameH = 4 + (int)(_m.valueA * 28.0f);
            gfx.fillRect(114, 88, 40, 6, C_WOOD_DARK);
            if (_m.valueA > 0.08f) {
                uint16_t fOuter = hot ? C_RED_BRIGHT : (green ? C_ORANGE : C_SKY);
                uint16_t fInner = hot ? C_WHITE      : (green ? C_GOLD   : C_CYAN);
                gfx.fillCircleBlend50(CANVAS_CX, 84, 10 + flameH / 2, fOuter);
                gfx.fillTriangle(116, 88, CANVAS_CX, 88 - flameH, 152, 88, fOuter);
                gfx.fillTriangle(123, 88, CANVAS_CX, 88 - flameH * 2 / 3, 145, 88, fInner);
            }

            // Bubbling Cauldron (shakes when overheating, frosts when cold!)
            int jit = hot ? (((int)(_mgTime * 40.0f) & 1) ? 2 : -2) : 0;
            uint16_t brewCol = hot ? C_RED_BRIGHT : (cold ? C_CYAN : C_EMERALD);
            MgScenes::drawCauldron(gfx, CANVAS_CX + jit, 70, _mgTime * (0.5f + _m.valueA * 2.0f), brewCol);

            if (cold) {
                // Icy frost spikes on cauldron rim!
                gfx.fillTriangle(116, 56, 120, 48, 124, 56, C_CYAN);
                gfx.fillTriangle(144, 56, 148, 47, 152, 56, C_WHITE);
            }

            // Witch (left) & Red (right)
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, green ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,   _btnDownVisual ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, 56,  94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,   rFr, 212, 94, 2, true);

            // Crisp Horizontal Magic Temperature Bar across top (x = 46..222, y = 10..22)!
            int bx = 46, by = 10, bw = 176, bh = 12;
            gfx.fillRect(bx, by, bw, bh, C_OUTLINE);
            int gx0 = bx + 2 + (int)(_m.valueC * (bw - 4));
            int gx1 = bx + 2 + (int)(_m.valueD * (bw - 4));
            // Cold blue left, magic emerald green center, danger red right!
            gfx.fillRect(bx + 2, by + 2, gx0 - (bx + 2), bh - 4, rgb565BE(32, 96, 178));
            gfx.fillRect(gx0,    by + 2, gx1 - gx0,      bh - 4, C_EMERALD);
            gfx.fillRect(gx1,    by + 2, (bx + bw - 2) - gx1, bh - 4, rgb565BE(186, 32, 48));
            gfx.drawRect(bx, by, bw, bh, C_WHITE);

            // Sliding Temperature Needle!
            int nx = bx + 2 + (int)(clampf(_m.valueA, 0.0f, 1.0f) * (bw - 4));
            gfx.fillRect(nx - 2, by - 3, 5, bh + 6, C_GOLD);
            gfx.drawVLine(nx, by - 3, bh + 6, C_WHITE);

            // End icons: ICE on left, FIRE on right
            gfx.drawTextOutlined(16,  12, "ICE",  C_CYAN,       C_OUTLINE, 1);
            gfx.drawTextOutlined(226, 12, "BOOM", C_RED_BRIGHT, C_OUTLINE, 1);
            if (_outcome == Outcome::PENDING) {
                if (cold)      gfx.drawTextOutlinedCentered(CANVAS_CX, 28, "HOLD! WARM UP!", C_CYAN, C_OUTLINE, 1);
                else if (hot)  gfx.drawTextOutlinedCentered(CANVAS_CX, 28, "LET GO! HOT!!",  C_RED_BRIGHT, C_OUTLINE, 1);
            }
            break;
        }

        default: break;
    }
}
