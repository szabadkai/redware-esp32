#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>

namespace {

// Crisp 4-point pop-art sparkle star for comic highlights
void drawComicStar(GfxCanvas& gfx, int cx, int cy, int r, uint16_t col) {
    gfx.drawHLine(cx - r, cy, r * 2 + 1, col);
    gfx.drawVLine(cx, cy - r, r * 2 + 1, col);
    if (r >= 4) {
        int d = r / 2;
        gfx.fillRect(cx - d + 1, cy - d + 1, d * 2 - 1, d * 2 - 1, C_WHITE);
    }
}

// Expressive anime/WarioWare nervous sweat drop
void drawSweatDrop(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillCircle(cx, cy + 3, 3, C_CYAN);
    gfx.fillTriangle(cx, cy - 4, cx - 3, cy + 2, cx + 3, cy + 2, C_CYAN);
    gfx.drawCircle(cx, cy + 3, 3, C_OUTLINE);
    gfx.putPixel(cx - 1, cy + 2, C_WHITE);
}

// Jagged comic-book impact starburst
void drawComicBurst(GfxCanvas& gfx, int cx, int cy, int rOuter, int rInner,
                    uint16_t colOuter, uint16_t colInner, float rot = 0.0f) {
    static constexpr int SPOKES = 10;
    for (int i = 0; i < SPOKES; ++i) {
        float a0 = rot + (float)i * (6.283185f / (float)SPOKES);
        float a1 = a0 + (3.141593f / (float)SPOKES);
        float a2 = a0 - (3.141593f / (float)SPOKES);
        int tx = cx + (int)(cosf(a0) * (float)rOuter);
        int ty = cy + (int)(sinf(a0) * (float)rOuter);
        int lx = cx + (int)(cosf(a2) * (float)rInner);
        int ly = cy + (int)(sinf(a2) * (float)rInner);
        int rx = cx + (int)(cosf(a1) * (float)rInner);
        int ry = cy + (int)(sinf(a1) * (float)rInner);
        gfx.fillTriangle(cx, cy, lx, ly, tx, ty, colOuter);
        gfx.fillTriangle(cx, cy, tx, ty, rx, ry, colOuter);
    }
    gfx.fillCircle(cx, cy, rInner, colInner);
}

// Cartoon open slapping hand (used in MG_A_MOSQUITO_SLAP)
void drawSlapHand(GfxCanvas& gfx, int cx, int cy, uint16_t skinCol) {
    // 4 splayed fingers + thumb
    gfx.fillRoundedRect(cx - 15, cy - 18, 6, 16, skinCol);
    gfx.drawRect(cx - 15, cy - 18, 6, 16, C_OUTLINE);
    gfx.fillRoundedRect(cx - 8,  cy - 22, 6, 19, skinCol);
    gfx.drawRect(cx - 8,  cy - 22, 6, 19, C_OUTLINE);
    gfx.fillRoundedRect(cx - 1,  cy - 21, 6, 18, skinCol);
    gfx.drawRect(cx - 1,  cy - 21, 6, 18, C_OUTLINE);
    gfx.fillRoundedRect(cx + 6,  cy - 16, 6, 15, skinCol);
    gfx.drawRect(cx + 6,  cy - 16, 6, 15, C_OUTLINE);
    // Thumb
    gfx.fillRoundedRect(cx - 21, cy - 5, 9, 6, skinCol);
    gfx.drawRect(cx - 21, cy - 5, 9, 6, C_OUTLINE);
    // Palm
    gfx.fillRoundedRect(cx - 14, cy - 6, 26, 16, skinCol);
    gfx.drawRect(cx - 14, cy - 6, 26, 16, C_OUTLINE);
}

} // namespace

// =========================================================================
//       STAGE 8: WARIOWARE ABSURD CLOSE-UP COMEDY PACK (IDs 83..91)
// =========================================================================

bool RedWareGame::initStageAbsurd() {
    switch (_curMg) {
        case MG_A_NOSE_PICK: {
            _cmdText    = "PICK IT!";
            _hintText   = "TAP UNDER NOSTRIL!";
            _mgDuration = 3.8f / _speedMult;
            bool startLeft = (esp_random() & 1) == 0;
            _m.px       = startLeft ? 70.0f : 198.0f;
            _m.py       = 75.0f;
            float spd   = (145.0f + _diffLevel * 30.0f) * _speedMult;
            _m.pvx      = startLeft ? spd : -spd;
            _m.valueA   = (float)CANVAS_CX; // Wolf snout center X
            _m.valueB   = randf(0.0f, 6.283f);
            _m.valueC   = 11.5f - (_diffLevel - 1) * 1.2f; // nostril hit tolerance
            _m.step     = 0; // 0 = sweeping left-right, 1 = poking straight up!
            _m.flagA    = false;
            _m.flagB    = false;
            return true;
        }
        case MG_A_TOOTH_PULL: {
            _cmdText    = "YANK IT!";
            _hintText   = "MASH TO PULL TOOTH!";
            _mgDuration = 3.9f / _speedMult;
            _m.valueA   = 0.0f; // pull progress 0..1
            float taps  = 6.0f + (float)_diffLevel * 2.0f;
            _m.valueB   = 1.0f / taps;
            _m.valueC   = (0.14f + 0.04f * _diffLevel) * _speedMult; // gum pull-back
            _m.actionTimer = 0.0f;
            _m.count    = 0;
            return true;
        }
        case MG_A_STOP_SNEEZE: {
            _cmdText    = "HOLD SNEEZE!";
            _hintText   = "HOLD ON CHOO! SURGE!";
            _mgDuration = 4.4f / _speedMult;
            _m.step     = 0; // 0 = inhaling ("AHH... AHH..."), 1 = CHOO!! surge
            _m.valueD   = randf(1.05f, 1.55f) / _speedMult;
            _m.timerA   = _m.valueD;
            _m.timerB   = (0.62f - (_diffLevel - 1) * 0.08f) / _speedMult;
            _m.valueA   = 0.0f; // contained meter 0..1
            _m.valueB   = 0.0f; // early-pinch tickle buildup
            _m.valueC   = 0.92f / _speedMult; // pinch hold duration to win
            _m.flagA    = false;
            _m.flagB    = false;
            return true;
        }
        case MG_A_SHAVE_WOLF: {
            _cmdText       = "SHAVE WOLF!";
            _hintText      = "TAP OVER FUR PATCHES!";
            _mgDuration    = 4.5f / _speedMult;
            bool startLeft = (esp_random() & 1) == 0;
            _m.px          = startLeft ? 58.0f : 210.0f;
            float spd      = (145.0f + _diffLevel * 28.0f) * _speedMult;
            _m.pvx         = startLeft ? spd : -spd;
            _m.count       = 0;
            _m.targetCount = 3;
            _m.valueA      = 22.0f - (_diffLevel - 1) * 2.5f; // shave tolerance
            float jit      = (_diffLevel >= 2) ? 7.0f : 0.0f;
            _m.ex[0] = 80.0f  + randf(-jit, jit); _m.ey[0] = 61.0f; _m.eAlive[0] = true;
            _m.ex[1] = 134.0f + randf(-jit, jit); _m.ey[1] = 70.0f; _m.eAlive[1] = true;
            _m.ex[2] = 188.0f + randf(-jit, jit); _m.ey[2] = 61.0f; _m.eAlive[2] = true;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            _m.flagA       = false;
            return true;
        }
        case MG_A_MOSQUITO_SLAP: {
            _cmdText    = "SLAP IT!";
            _hintText   = "WAIT UNTIL IT LANDS!";
            _mgDuration = 4.4f / _speedMult;
            _m.step     = 0; // 0 = buzzing above arm, 1 = landed & glowing "!"
            _m.timerA   = randf(0.95f, 1.75f) / _speedMult;
            _m.valueD   = (0.95f - (_diffLevel - 1) * 0.14f) / _speedMult;
            _m.timerB   = _m.valueD;
            _m.valueA   = randf(0.0f, 6.283f);
            _m.valueB   = (3.8f + _diffLevel * 0.7f) * _speedMult;
            _m.ex[1]    = randf(78.0f, 190.0f); // landing X on Red's forearm
            _m.ex[0]    = 134.0f;
            _m.ey[0]    = 28.0f;
            _m.flagA    = false; // true if slapped too early
            return true;
        }
        case MG_A_THREAD_NEEDLE: {
            _cmdText    = "THREAD IT!";
            _hintText   = "TAP WHEN EYE ALIGNS!";
            _mgDuration = 4.2f / _speedMult;
            _m.step     = 0; // 0 = needle bobbing, 1 = thread zipping right!
            _m.ex[0]    = 186.0f; // silver needle X
            _m.valueA   = randf(0.0f, 6.283f);
            _m.valueB   = (2.35f + _diffLevel * 0.65f) * _speedMult;
            _m.ey[0]    = 54.0f + sinf(_m.valueA) * 28.0f;
            _m.px       = 148.0f; // crimson thread tip X
            _m.py       = 52.0f;  // thread horizontal Y
            _m.valueC   = 10.5f - (_diffLevel - 1) * 1.4f; // eye half-window
            _m.flagA    = false;
            return true;
        }
        case MG_A_KEY_UNLOCK: {
            _cmdText       = "UNLOCK IT!";
            _hintText      = "TAP OVER KEYHOLE!";
            _mgDuration    = 4.0f / _speedMult;
            _m.step        = 0; // 0 = sweeping left-right, 1 = jamming up into keyhole
            _m.ex[0]       = (_diffLevel >= 3) ? ((esp_random() & 1) ? 114.0f : 154.0f) : (float)CANVAS_CX;
            _m.ey[0]       = 46.0f;
            bool startLeft = (esp_random() & 1) == 0;
            _m.px          = startLeft ? 54.0f : 214.0f;
            _m.py          = 76.0f;
            float spd      = (152.0f + _diffLevel * 32.0f) * _speedMult;
            _m.pvx         = startLeft ? spd : -spd;
            _m.valueC      = 15.0f - (_diffLevel - 1) * 2.2f;
            _m.flagA       = false;
            return true;
        }
        case MG_A_DONT_PRESS: {
            _cmdText    = "DON'T PRESS!";
            _hintText   = "HANDS OFF THE BUTTON!!";
            _mgDuration = 3.35f / _speedMult;
            _m.flagA    = false; // true if player caved and pressed!
            _m.count    = (int)(esp_random() % 4);
            return true;
        }
        case MG_A_RADISH_YANK: {
            _cmdText    = "PULL RADISH!";
            _hintText   = "MASH RAPIDLY!!";
            _mgDuration = 4.0f / _speedMult;
            _m.valueA   = 0.0f; // lift progress 0..1
            float taps  = 7.0f + (float)_diffLevel * 2.0f;
            _m.valueB   = 1.0f / taps;
            _m.valueC   = (0.13f + 0.04f * _diffLevel) * _speedMult; // dirt suction
            _m.actionTimer = 0.0f;
            _m.count    = 0;
            return true;
        }
        default:
            return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCHER
// =========================================================================

void RedWareGame::updateStageAbsurd(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 83. MG_A_NOSE_PICK — THE ICONIC WARIOWARE NOSTRIL POKE!
        // -----------------------------------------------------------------
        case MG_A_NOSE_PICK: {
            if (_m.step == 0) {
                // Gentle snout twitch/sway on Level 3!
                if (_diffLevel >= 3) {
                    _m.valueB += 2.6f * _speedMult * dt;
                    _m.valueA = (float)CANVAS_CX + sinf(_m.valueB) * 12.0f;
                }
                _m.px += _m.pvx * dt;
                if (_m.px > 202.0f) { _m.px = 202.0f; _m.pvx = -fabsf(_m.pvx); }
                if (_m.px < 66.0f)  { _m.px = 66.0f;  _m.pvx =  fabsf(_m.pvx); }

                if (_mgTime > 0.14f && in.justPressed) {
                    _m.step = 1; // POKE STRAIGHT UP!
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "TOO SHY!");
                }
            } else if (_m.step == 1) {
                _m.py -= 470.0f * dt;
                if (_m.py <= 50.0f) {
                    float leftX  = _m.valueA - 14.0f;
                    float rightX = _m.valueA + 14.0f;
                    float dLeft  = fabsf(_m.px - leftX);
                    float dRight = fabsf(_m.px - rightX);
                    float bestD  = (dLeft < dRight) ? dLeft : dRight;

                    if (bestD <= _m.valueC) {
                        bool hitLeft = (dLeft < dRight);
                        _m.flagA = hitLeft;
                        _m.px    = hitLeft ? leftX : rightX;
                        _m.py    = 47.0f; // Wedged right inside nostril!
                        addHitstop(0.08f);
                        addShake(4.2f);
                        addFlash(C_WHITE, 0.07f);
                        spawnBurst(_m.px, 50.0f, 26, C_EMERALD, C_GOLD, 45.0f, 135.0f, true, 2);
                        resolveOutcome(true, (esp_random() & 1) ? "BULLSEYE!!" : "EWW! NICE!");
                    } else {
                        bool hitSnout = (fabsf(_m.px - _m.valueA) <= 56.0f);
                        _m.flagB = hitSnout;
                        _m.py    = hitSnout ? 54.0f : 38.0f;
                        addShake(4.5f);
                        spawnBurst(_m.px, _m.py, 16, C_CRIMSON, C_WHITE, 35.0f, 100.0f, true, 2);
                        resolveOutcome(false, hitSnout ? "BONK! MISSED!" : "AIR POKE!");
                    }
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 84. MG_A_TOOTH_PULL — MASH TO YANK WOLF'S LOOSE TOOTH!
        // -----------------------------------------------------------------
        case MG_A_TOOTH_PULL: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.valueA += _m.valueB;
                _m.actionTimer = 0.12f;
                _m.count++;
                addShake(2.3f);
                float ty = 70.0f - _m.valueA * 38.0f;
                spawnBurst(CANVAS_CX, ty, 7, C_WHITE, C_PINK, 35.0f, 105.0f, true, 2);
                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.09f);
                    addShake(5.5f);
                    addFlash(C_WHITE, 0.08f);
                    spawnBurst(CANVAS_CX, 34.0f, 34, C_WHITE, C_GOLD, 55.0f, 165.0f, true, 2);
                    resolveOutcome(true, "POP!! CLEAN!");
                    return;
                }
            } else {
                _m.valueA -= _m.valueC * dt;
                if (_m.valueA < 0.0f) _m.valueA = 0.0f;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "STILL STUCK!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 85. MG_A_STOP_SNEEZE — PINCH WOLF'S SNOUT DURING CHOO!! SURGE!
        // -----------------------------------------------------------------
        case MG_A_STOP_SNEEZE: {
            _m.flagB = in.down;

            if (_m.step == 0) {
                // Wolf inhaling "AHH... AHH..."
                _m.timerA -= dt;
                if (in.down && _mgTime > 0.25f) {
                    _m.valueB += dt;
                    if (_m.valueB >= 0.36f / _speedMult) {
                        addHitstop(0.06f);
                        addShake(7.5f);
                        spawnBurst(140.0f, 54.0f, 34, C_WHITE, C_CYAN, 95.0f, 210.0f, false, 2);
                        resolveOutcome(false, "TICKLED! ACHOO!");
                        return;
                    }
                } else if (_m.valueB > 0.0f) {
                    _m.valueB -= 2.2f * dt;
                    if (_m.valueB < 0.0f) _m.valueB = 0.0f;
                }

                if (_m.timerA <= 0.0f) {
                    _m.step = 1; // GIANT CHOO!! DANGER SURGE!
                    addShake(4.0f);
                    addFlash(C_GOLD, 0.05f);
                }
            } else if (_m.step == 1) {
                if (in.down) {
                    _m.flagA = true;
                    _m.valueA += dt / _m.valueC;
                    if ((esp_random() % 4) == 0) {
                        addShake(1.6f);
                        spawnBurst(172.0f + randf(-28.0f, 28.0f), 32.0f, 1,
                                   C_CYAN, C_WHITE, 25.0f, 70.0f, true, 1);
                    }
                    if (_m.valueA >= 1.0f) {
                        _m.valueA = 1.0f;
                        addHitstop(0.08f);
                        addShake(3.2f);
                        spawnBurst(154.0f, 52.0f, 22, C_CYAN, C_WHITE, 25.0f, 85.0f, false, 2);
                        resolveOutcome(true, "HELD IT!!");
                        return;
                    }
                } else {
                    // Letting go or waiting too long during CHOO!! blasts Red away!
                    _m.timerB -= (_m.flagA ? 2.4f : 1.0f) * dt;
                    if (_m.timerB <= 0.0f) {
                        addHitstop(0.07f);
                        addShake(8.5f);
                        addFlash(C_WHITE, 0.12f);
                        spawnBurst(138.0f, 54.0f, 38, C_WHITE, C_CYAN, 100.0f, 225.0f, false, 2);
                        resolveOutcome(false, "BLOWN AWAY!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration) {
                if (_m.step == 1 && _m.valueA >= 0.72f && in.down) {
                    resolveOutcome(true, "HELD IT!!");
                } else {
                    addShake(8.0f);
                    resolveOutcome(false, "BLOWN AWAY!");
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 86. MG_A_SHAVE_WOLF — SHAVE ALL 3 FUR PATCHES CLEAN!
        // -----------------------------------------------------------------
        case MG_A_SHAVE_WOLF: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.px += _m.pvx * dt;
            if (_m.px > 212.0f) { _m.px = 212.0f; _m.pvx = -fabsf(_m.pvx); }
            if (_m.px < 56.0f)  { _m.px = 56.0f;  _m.pvx =  fabsf(_m.pvx); }

            if (_mgTime > 0.14f && _m.cooldown <= 0.0f && in.justPressed) {
                _m.actionTimer = 0.17f;
                int hitIdx = -1;
                float bestD = 999.0f;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float d = fabsf(_m.px - _m.ex[i]);
                    if (d <= _m.valueA && d < bestD) {
                        bestD = d;
                        hitIdx = i;
                    }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.count++;
                    _m.flagA = false;
                    addShake(2.8f);
                    spawnBurst(_m.ex[hitIdx], _m.ey[hitIdx], 18, C_STONE_DK, C_WHITE, 40.0f, 120.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.08f);
                        addFlash(C_WHITE, 0.08f);
                        spawnBurst(CANVAS_CX, 64.0f, 30, C_GOLD, C_WHITE, 45.0f, 140.0f, false, 2);
                        resolveOutcome(true, "SO SMOOTH!!");
                        return;
                    }
                } else {
                    _m.flagA    = true;
                    _m.cooldown = 0.22f;
                    addShake(1.6f);
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "STILL HAIRY!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 87. MG_A_MOSQUITO_SLAP — WAIT UNTIL IT LANDS, THEN SMACK!
        // -----------------------------------------------------------------
        case MG_A_MOSQUITO_SLAP: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                float a = _m.valueA + _mgTime * _m.valueB;
                float buzzX = (float)CANVAS_CX + sinf(a) * 68.0f;
                float buzzY = 30.0f + sinf(a * 2.1f) * 13.0f;

                if (_m.timerA < 0.20f) {
                    float t = clampf(1.0f - _m.timerA / 0.20f, 0.0f, 1.0f);
                    _m.ex[0] = buzzX + (_m.ex[1] - buzzX) * t;
                    _m.ey[0] = buzzY + (64.0f - buzzY) * t;
                } else {
                    _m.ex[0] = buzzX;
                    _m.ey[0] = buzzY;
                }

                if (_mgTime > 0.18f && in.justPressed) {
                    // Slapped Red's bare arm while mosquito was still flying!
                    _m.flagA = true;
                    addShake(5.0f);
                    addFlash(C_CRIMSON, 0.10f);
                    spawnBurst(CANVAS_CX, 72.0f, 18, C_RED_BRIGHT, C_WHITE, 40.0f, 115.0f, true, 2);
                    resolveOutcome(false, "TOO EARLY!");
                    return;
                }

                if (_m.timerA <= 0.0f) {
                    _m.step  = 1;
                    _m.ex[0] = _m.ex[1];
                    _m.ey[0] = 64.0f;
                    addShake(1.5f);
                }
            } else if (_m.step == 1) {
                _m.timerB -= dt;
                if (in.justPressed) {
                    addHitstop(0.09f);
                    addShake(6.5f);
                    addFlash(C_WHITE, 0.09f);
                    spawnBurst(_m.ex[0], _m.ey[0], 30, C_GOLD, C_RED_BRIGHT, 55.0f, 165.0f, true, 2);
                    resolveOutcome(true, "SMACK! GOT IT!");
                    return;
                }
                if (_m.timerB <= 0.0f) {
                    _m.flagA = false;
                    addShake(3.5f);
                    spawnBurst(_m.ex[0], _m.ey[0], 14, C_CRIMSON, C_PINK, 30.0f, 90.0f, true, 2);
                    resolveOutcome(false, "ITCHY BITE!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "ITCHY BITE!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 88. MG_A_THREAD_NEEDLE — ZIP CRIMSON THREAD THROUGH THE EYE!
        // -----------------------------------------------------------------
        case MG_A_THREAD_NEEDLE: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.ey[0]   = 54.0f + sinf(_m.valueA) * 28.0f;

                if (_mgTime > 0.14f && in.justPressed) {
                    _m.step = 1;
                    // Needle eye in MgScenes::drawNeedle sits at [ey-10 .. ey+6], center = ey - 2!
                    float eyeCenterY = _m.ey[0] - 2.0f;
                    _m.flagA = (fabsf(eyeCenterY - _m.py) <= _m.valueC);
                    if (_m.flagA) {
                        // Gentle visual snap into eye center on clean timing
                        _m.ey[0] = _m.py + 2.0f;
                    }
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "TOO SLOW!");
                }
            } else if (_m.step == 1) {
                _m.px += 680.0f * dt;
                if (_m.flagA) {
                    if (_m.px >= 246.0f) {
                        _m.px = 246.0f;
                        addHitstop(0.08f);
                        addShake(3.2f);
                        addFlash(C_WHITE, 0.07f);
                        spawnBurst(_m.ex[0], _m.py, 26, C_GOLD, C_CRIMSON, 45.0f, 135.0f, false, 2);
                        resolveOutcome(true, "SEW GOOD!!");
                        return;
                    }
                } else {
                    if (_m.px >= _m.ex[0] - 4.0f) {
                        _m.px = _m.ex[0] - 4.0f;
                        addShake(4.5f);
                        spawnBurst(_m.ex[0] - 3.0f, _m.py, 18, C_WHITE, C_GOLD, 40.0f, 120.0f, true, 1);
                        resolveOutcome(false, "BENT THREAD!");
                        return;
                    }
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 89. MG_A_KEY_UNLOCK — JAM GOLDEN KEY INTO COTTAGE KEYHOLE!
        // -----------------------------------------------------------------
        case MG_A_KEY_UNLOCK: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (_m.px > 214.0f) { _m.px = 214.0f; _m.pvx = -fabsf(_m.pvx); }
                if (_m.px < 54.0f)  { _m.px = 54.0f;  _m.pvx =  fabsf(_m.pvx); }

                if (_mgTime > 0.14f && in.justPressed) {
                    _m.step  = 1;
                    _m.flagA = (fabsf(_m.px - _m.ex[0]) <= _m.valueC);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "LOCKED OUT!");
                }
            } else if (_m.step == 1) {
                _m.py -= 440.0f * dt;
                if (_m.py <= _m.ey[0] + 2.0f) {
                    if (_m.flagA) {
                        _m.px = _m.ex[0];
                        _m.py = _m.ey[0];
                        addHitstop(0.08f);
                        addShake(4.2f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst(_m.ex[0], _m.ey[0], 28, C_GOLD, C_WHITE, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "CLICK! OPEN!");
                    } else {
                        _m.py = _m.ey[0] + 6.0f;
                        addShake(5.0f);
                        spawnBurst(_m.px, _m.ey[0] + 4.0f, 18, C_AMBER, C_WHITE, 45.0f, 125.0f, true, 2);
                        resolveOutcome(false, "CLANG! MISSED!");
                    }
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 90. MG_A_DONT_PRESS — WARIOWARE REVERSE PSYCHOLOGY!
        // -----------------------------------------------------------------
        case MG_A_DONT_PRESS: {
            if (_mgTime > 0.22f && in.justPressed) {
                _m.flagA = true;
                addHitstop(0.07f);
                addShake(11.0f);
                addFlash(C_WHITE, 0.14f);
                spawnBurst(CANVAS_CX, 56.0f, 44, C_ORANGE, C_GOLD, 65.0f, 210.0f, true, 3);
                spawnBurst(CANVAS_CX, 56.0f, 24, C_RED_BRIGHT, C_WHITE, 40.0f, 150.0f, false, 2);
                resolveOutcome(false, "BOOM! TOLD YOU!");
                return;
            }
            if (_mgTime >= _mgDuration) {
                addFlash(C_EMERALD, 0.08f);
                spawnBurst(CANVAS_CX, 54.0f, 30, C_GOLD, C_EMERALD, 45.0f, 135.0f, true, 2);
                resolveOutcome(true, "RESISTED!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 91. MG_A_RADISH_YANK — MASH TO RIP COLOSSAL RADISH OUT!
        // -----------------------------------------------------------------
        case MG_A_RADISH_YANK: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.valueA += _m.valueB;
                _m.actionTimer = 0.12f;
                _m.count++;
                addShake(2.4f);
                spawnBurst(CANVAS_CX, 76.0f, 9, C_DIRT_TOP, C_GRASS_HI, 35.0f, 110.0f, true, 2);
                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.08f);
                    addShake(5.5f);
                    addFlash(C_WHITE, 0.08f);
                    spawnBurst(CANVAS_CX, 64.0f, 36, C_GRASS_HI, C_GOLD, 55.0f, 165.0f, true, 2);
                    resolveOutcome(true, "GIANT HARVEST!");
                    return;
                }
            } else {
                _m.valueA -= _m.valueC * dt;
                if (_m.valueA < 0.0f) _m.valueA = 0.0f;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO DEEP!");
            }
            break;
        }

        default:
            break;
    }
}

// =========================================================================
//                             RENDER DISPATCHER
// =========================================================================

void RedWareGame::renderStageAbsurd(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 83. MG_A_NOSE_PICK — GIANT WOLF SNOUT + SWEEPING FINGER!
        // -----------------------------------------------------------------
        case MG_A_NOSE_PICK: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            int noseX = (int)_m.valueA;
            int noseY = 44;
            int fx    = (int)_m.px;
            int fy    = (int)_m.py;

            // Giant goofy close-up Wolf head & furry ears!
            uint16_t furMid = rgb565BE(78, 80, 98);
            uint16_t furDk  = rgb565BE(52, 54, 70);
            gfx.fillTriangle(noseX - 66, 12, noseX - 84, -8, noseX - 38, 0, furDk);
            gfx.fillTriangle(noseX + 66, 12, noseX + 84, -8, noseX + 38, 0, furDk);
            gfx.fillRoundedRect(noseX - 68, -6, 136, 68, furMid);
            gfx.drawRect(noseX - 68, -6, 136, 68, C_OUTLINE);

            // Big comic Wolf eyes above the snout — pupils TRACK the sweeping finger!
            int eyeL = noseX - 30;
            int eyeR = noseX + 30;
            int eyeY = 18;
            int lookX = (int)clampf((_m.px - _m.valueA) * 0.07f, -4.0f, 4.0f);
            gfx.fillCircle(eyeL, eyeY, 10, C_WHITE);
            gfx.fillCircle(eyeR, eyeY, 10, C_WHITE);
            gfx.drawCircle(eyeL, eyeY, 10, C_OUTLINE);
            gfx.drawCircle(eyeR, eyeY, 10, C_OUTLINE);

            if (_outcome == Outcome::WON) {
                // Hilarious cross-eyed SHOCKED face!
                gfx.fillCircle(eyeL + 4, eyeY + 2, 4, C_BLACK);
                gfx.fillCircle(eyeR - 4, eyeY + 2, 4, C_BLACK);
                gfx.putPixel(eyeL + 3, eyeY, C_WHITE);
                gfx.putPixel(eyeR - 5, eyeY, C_WHITE);
                drawSweatDrop(gfx, noseX - 58, 16);
                drawSweatDrop(gfx, noseX + 58, 16);
            } else {
                int lookY = (_m.step == 1) ? 3 : 4;
                gfx.fillCircle(eyeL + lookX, eyeY + lookY, 4, C_BLACK);
                gfx.fillCircle(eyeR + lookX, eyeY + lookY, 4, C_BLACK);
                gfx.putPixel(eyeL + lookX - 1, eyeY + lookY - 1, C_WHITE);
                gfx.putPixel(eyeR + lookX - 1, eyeY + lookY - 1, C_WHITE);
            }

            // Nostril alignment detection -> Wolf's nostrils flare dramatically when finger aligns!
            bool alignedL = (fabsf(_m.px - (float)(noseX - 14)) <= _m.valueC);
            bool alignedR = (fabsf(_m.px - (float)(noseX + 14)) <= _m.valueC);
            bool flared   = alignedL || alignedR || (_outcome == Outcome::WON);

            MgScenes::drawGiantWolfNose(gfx, noseX, noseY, flared);

            // Subtle shimmering target halo on aligned nostril
            if (_outcome == Outcome::PENDING && _m.step == 0) {
                if (alignedL) gfx.drawRingThick(noseX - 14, noseY + 8, 12, 2, C_GOLD);
                if (alignedR) gfx.drawRingThick(noseX + 14, noseY + 8, 12, 2, C_GOLD);
            }

            // Cartoon hand knuckle base attached beneath the finger
            uint16_t skinCol = rgb565BE(255, 206, 168);
            int bounceY = (_outcome == Outcome::LOST && _m.flagB)
                          ? (int)(fabsf(sinf(_outcomeTime * 22.0f)) * 7.0f) : 0;
            gfx.fillRoundedRect(fx - 13, fy + 24 + bounceY, 26, 20, skinCol);
            gfx.drawRect(fx - 13, fy + 24 + bounceY, 26, 20, C_OUTLINE);
            MgScenes::drawFinger(gfx, fx, fy + bounceY);

            // On WIN: draw dark nostril upper rim overlapping fingertip so it looks genuinely INSIDE!
            if (_outcome == Outcome::WON) {
                int nx = _m.flagA ? (noseX - 14) : (noseX + 14);
                gfx.fillRect(nx - 9, noseY - 1, 18, 6, rgb565BE(34, 30, 40));
                gfx.drawHLine(nx - 7, noseY + 5, 14, C_BLACK);
                int rPop = 16 + (int)(sinf(clampf(_outcomeTime * 9.0f, 0.0f, 1.57f)) * 8.0f);
                drawComicStar(gfx, nx - 16, noseY + 4, 5, C_GOLD);
                drawComicStar(gfx, nx + 16, noseY + 12, 4, C_EMERALD);
                gfx.drawCircle(nx, noseY + 8, rPop, C_GOLD);
            } else if (_outcome == Outcome::LOST && _m.step == 1) {
                drawComicBurst(gfx, fx, fy + bounceY, 13, 6, C_CRIMSON, C_GOLD, _outcomeTime * 6.0f);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 84. MG_A_TOOTH_PULL — GIANT WOLF MOUTH + WOBBLY TOOTH ON STRING!
        // -----------------------------------------------------------------
        case MG_A_TOOTH_PULL: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            // Giant Wolf muzzle framing top & mouth cavity
            gfx.fillRect(0, 0, CANVAS_W, 20, rgb565BE(82, 84, 102));
            gfx.fillRoundedRect(18, 12, CANVAS_W - 36, 86, rgb565BE(88, 14, 32));
            gfx.drawRect(18, 12, CANVAS_W - 36, 86, C_OUTLINE);

            // Nervous Wolf eyes peeking at top corners!
            for (int side = -1; side <= 1; side += 2) {
                int ex = CANVAS_CX + side * 78;
                gfx.fillCircle(ex, 10, 8, C_WHITE);
                gfx.drawCircle(ex, 10, 8, C_OUTLINE);
                int jit = (_m.actionTimer > 0.0f) ? (((int)(_mgTime * 60.0f) & 1) ? 2 : -2) : 0;
                gfx.fillCircle(ex - side * 2 + jit, 11, 3, C_BLACK);
            }

            // Dangling cartoon uvula & rosy tongue in throat
            int uvSwing = (int)(sinf(_mgTime * 9.0f) * 3.0f);
            gfx.fillCircle(CANVAS_CX + uvSwing, 28, 7, C_CRIMSON);
            gfx.fillCircle(CANVAS_CX, 82, 46, rgb565BE(214, 68, 96));

            // Upper side fangs
            gfx.fillTriangle(48, 14, 58, 34, 68, 14, C_CREAM);
            gfx.fillTriangle(200, 14, 210, 34, 220, 14, C_CREAM);

            // Giant pink lower gums across bottom!
            gfx.fillRoundedRect(14, 74, CANVAS_W - 28, 34, rgb565BE(248, 118, 142));
            gfx.drawHLine(14, 74, CANVAS_W - 28, C_OUTLINE);

            // Neighboring healthy teeth on left & right
            static const int SIDE_TEETH[4] = { 64, 94, 174, 204 };
            for (int i = 0; i < 4; ++i) {
                gfx.fillRoundedRect(SIDE_TEETH[i] - 9, 60, 18, 22, C_CREAM);
                gfx.drawRect(SIDE_TEETH[i] - 9, 60, 18, 22, C_OUTLINE);
            }

            // Compute pull height & frantic wobble!
            float pullPx = _m.valueA * 38.0f;
            if (_outcome == Outcome::WON) {
                pullPx = 38.0f + _outcomeTime * 115.0f;
            }
            int wobAmp = (_outcome == Outcome::PENDING) ? (int)(1.0f + _m.valueA * 5.0f) : 0;
            int wobX   = (wobAmp > 0) ? (int)(sinf(_mgTime * 42.0f) * (float)wobAmp) : 0;
            int toothX = CANVAS_CX + wobX;
            int toothY = 70 - (int)pullPx;

            // Socket hole in gums under the loose tooth!
            gfx.fillRoundedRect(CANVAS_CX - 11, 72, 22, 14, rgb565BE(138, 28, 52));

            // Stretchy pink root fibers while pulling!
            if (_outcome == Outcome::PENDING && pullPx > 4.0f) {
                gfx.drawLine(CANVAS_CX - 5, 76, toothX - 4, toothY + 10, C_PINK, 2);
                gfx.drawLine(CANVAS_CX + 5, 76, toothX + 4, toothY + 10, C_PINK, 2);
            }

            // Taut dental floss string tied around tooth going straight UP!
            int tugUp = (_m.actionTimer > 0.0f) ? -5 : 0;
            gfx.drawLine(toothX, toothY - 4, CANVAS_CX, 0, C_WHITE, 2);
            gfx.drawLine(toothX + 1, toothY - 4, CANVAS_CX + 1, 0, C_CYAN, 1);

            // The gleaming loose tooth!
            MgScenes::drawTooth(gfx, toothX, 70, (int)pullPx);

            // Knot wrapped around tooth
            gfx.drawHLine(toothX - 10, toothY - 2, 20, C_CRIMSON);
            gfx.fillCircle(toothX, toothY - 2, 2, C_GOLD);

            // Comic pulling grip handle at very top
            gfx.fillRoundedRect(CANVAS_CX - 14, 2 + tugUp, 28, 9, C_CRIMSON);
            gfx.drawRect(CANVAS_CX - 14, 2 + tugUp, 28, 9, C_OUTLINE);

            // Sweat drops & comic tension pops!
            if (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING) {
                drawSweatDrop(gfx, 36, 30);
                drawSweatDrop(gfx, 232, 30);
                gfx.drawTextOutlined(toothX + 16, toothY - 8, "CREAK!", C_GOLD, C_OUTLINE, 1);
            }
            if (_outcome == Outcome::WON) {
                drawComicStar(gfx, CANVAS_CX, 76, 6, C_GOLD);
                drawComicStar(gfx, toothX - 14, toothY, 5, C_WHITE);
                drawComicStar(gfx, toothX + 14, toothY - 6, 4, C_GOLD);
            }

            // Crisp top-right pull progress bar!
            MgScenes::drawMeterBar(gfx, 186, 4, 74, 9, _m.valueA, (_m.valueA > 0.72f) ? C_EMERALD : C_GOLD);
            break;
        }

        // -----------------------------------------------------------------
        // 85. MG_A_STOP_SNEEZE — INHALE ("AHH...") -> HOLD PINCH ON CHOO!!
        // -----------------------------------------------------------------
        case MG_A_STOP_SNEEZE: {
            bool inSurge  = (_m.step == 1);
            bool pinching = _m.flagB && (_outcome != Outcome::LOST);

            if (inSurge && _outcome == Outcome::PENDING) {
                // High-tension pulsing danger studio during CHOO!!
                bool flash = (((int)(_mgTime * 16.0f)) & 1) == 0;
                gfx.fillGradientV(0, 106, flash ? 110 : 72, 16, 42, 180, 42, 54);
                for (int i = 0; i < 10; ++i) {
                    float a = (float)i * 0.6283f + _mgTime * 1.4f;
                    int x1 = 172 + (int)(cosf(a) * 180.0f);
                    int y1 = 52  + (int)(sinf(a) * 110.0f);
                    gfx.drawLine(172, 52, x1, y1, flash ? C_GOLD : C_RED_BRIGHT, 1);
                }
            } else {
                MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);
            }

            // Floor strip for Red on left
            gfx.fillRect(0, 92, CANVAS_W, 14, C_WOOD_DARK);
            gfx.drawHLine(0, 92, CANVAS_W, C_AMBER);

            // Giant Wolf close-up face on right (center X=174, Y=50)
            int jitterX = 0;
            int jitterY = 0;
            if (inSurge && _outcome == Outcome::PENDING) {
                jitterX = (((int)(_mgTime * 55.0f)) & 1) ? 2 : -2;
                jitterY = (((int)(_mgTime * 43.0f)) & 1) ? 1 : -1;
            }
            int wx = 176 + jitterX;
            int wy = 50 + jitterY;

            // Face color turns hilarious purple-magenta while holding sneeze in!
            uint16_t faceCol = rgb565BE(84, 86, 106);
            if (pinching && inSurge) {
                faceCol = (_m.valueA > 0.55f) ? rgb565BE(152, 68, 178) : rgb565BE(126, 78, 138);
            }
            gfx.fillRoundedRect(wx - 62, wy - 44, 124, 82, faceCol);
            gfx.drawRect(wx - 62, wy - 44, 124, 82, C_OUTLINE);

            // Puffed-out straining cheeks when pinching!
            if (pinching && inSurge) {
                int pr = 11 + (int)(_m.valueA * 7.0f);
                gfx.fillCircle(wx - 46, wy + 12, pr, C_PINK);
                gfx.fillCircle(wx + 46, wy + 12, pr, C_PINK);
                gfx.drawCircle(wx - 46, wy + 12, pr, C_OUTLINE);
                gfx.drawCircle(wx + 46, wy + 12, pr, C_OUTLINE);
            }

            // Expressive scrunched "> <" inhaling eyes!
            if (_outcome == Outcome::WON) {
                // Relieved happy arched eyes
                gfx.drawHLine(wx - 34, wy - 26, 14, C_WHITE);
                gfx.drawHLine(wx + 20, wy - 26, 14, C_WHITE);
                drawSweatDrop(gfx, wx - 48, wy - 30);
            } else if (inSurge) {
                gfx.drawLine(wx - 36, wy - 32, wx - 22, wy - 25, C_WHITE, 2);
                gfx.drawLine(wx - 36, wy - 18, wx - 22, wy - 25, C_WHITE, 2);
                gfx.drawLine(wx + 36, wy - 32, wx + 22, wy - 25, C_WHITE, 2);
                gfx.drawLine(wx + 36, wy - 18, wx + 22, wy - 25, C_WHITE, 2);
            } else {
                // Watery twitching pre-sneeze eyes
                gfx.fillCircle(wx - 28, wy - 26, 7, C_WHITE);
                gfx.fillCircle(wx + 28, wy - 26, 7, C_WHITE);
                gfx.fillCircle(wx - 28, wy - 25, 3, C_BLACK);
                gfx.fillCircle(wx + 28, wy - 25, 3, C_BLACK);
                gfx.fillRect(wx - 34, wy - 21, 12, 3, C_CYAN); // watery tears!
                gfx.fillRect(wx + 22, wy - 21, 12, 3, C_CYAN);
            }

            // Giant Wolf Nose!
            MgScenes::drawGiantWolfNose(gfx, wx, wy, inSurge && !pinching);

            // Growing translucent comic sneeze bubble during "AHH... AHH..."!
            if (_outcome == Outcome::PENDING) {
                if (!inSurge) {
                    float frac = clampf(1.0f - _m.timerA / (_m.valueD > 0.01f ? _m.valueD : 1.0f), 0.0f, 1.0f);
                    int br = 6 + (int)(frac * 15.0f + sinf(_mgTime * 11.0f) * 2.5f);
                    int bx = wx - 22 - br / 2;
                    int by = wy + 12;
                    gfx.fillCircleBlend50(bx, by, br, C_CYAN);
                    gfx.drawCircle(bx, by, br, C_WHITE);
                    gfx.fillCircle(bx - br / 3, by - br / 3, 2, C_WHITE);

                    // Comic "AHH..." buildup text!
                    const char* ahhTxt = (frac < 0.5f) ? "AHH..." : "AHH... AHH...";
                    gfx.drawTextOutlinedCentered(84, 24, ahhTxt, C_CREAM, C_OUTLINE, 1);
                    gfx.drawTextOutlinedCentered(84, 38, "WAIT...", C_CYAN, C_OUTLINE, 1);
                } else {
                    // GIANT CHOO!! SURGE CALLOUT + CONTAINMENT METER!
                    bool blink = (((int)(_mgTime * 18.0f)) & 1) == 0;
                    if (!pinching) {
                        gfx.drawTextOutlinedCentered(72, 22, "CHOO!!", blink ? C_RED_BRIGHT : C_GOLD, C_OUTLINE, 2);
                        gfx.drawTextOutlinedCentered(72, 42, "HOLD NOW!!", C_WHITE, C_CRIMSON, 1);
                    } else {
                        gfx.drawTextOutlinedCentered(72, 22, "PINCHING!", C_EMERALD, C_OUTLINE, 1);
                        MgScenes::drawMeterBar(gfx, 26, 36, 86, 11, _m.valueA, C_EMERALD);
                    }
                }
            }

            // Two giant cartoon fingers clamping Wolf's snout when holding!
            if (pinching) {
                MgScenes::drawFinger(gfx, wx - 16, wy + 2);
                MgScenes::drawFinger(gfx, wx + 16, wy + 2);
                gfx.drawLine(wx - 22, wy + 8, wx + 22, wy + 8, C_GOLD, 2);
            }

            // Little Red Riding Hood on left!
            if (_outcome == Outcome::LOST) {
                // MASSIVE COMIC SNEEZE HURRICANE BLASTING RED AWAY!!
                float blast = clampf(_outcomeTime * 3.5f, 0.2f, 1.0f);
                int reach = (int)(blast * 170.0f);
                gfx.fillTriangle(wx - 18, wy + 8, wx - 18 - reach, 8, wx - 18 - reach, 100, C_WHITE, true);
                gfx.fillTriangle(wx - 18, wy + 8, wx - 18 - reach, 24, wx - 18 - reach, 86, C_CYAN, true);
                for (int i = 0; i < 6; ++i) {
                    int ly = 18 + i * 14;
                    gfx.drawLine(wx - 20, wy + 8, wx - 20 - reach, ly, (i & 1) ? C_WHITE : C_CYAN, 2);
                }
                int rx = 44 - (int)(_outcomeTime * 120.0f);
                int ry = 94 - (int)(sinf(_outcomeTime * 6.0f) * 24.0f);
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_HIT, _mgTime * 2.0f);
                gfx.drawSpriteFeet(SPR_RED, rFr, rx, ry, 2, false, TINT_CRIMSON);
            } else {
                int hop = (_outcome == Outcome::WON) ? (int)(fabsf(sinf(_outcomeTime * 14.0f)) * 12.0f) : 0;
                AnimId rAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE;
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 1.8f);
                gfx.fillEllipseShadow(44, 94, 15, 4);
                gfx.drawSpriteFeet(SPR_RED, rFr, 44, 94 - hop, 2, false);
                if (_outcome == Outcome::WON) {
                    // Tiny squeaky held-in sneeze puff!
                    int py = wy + 6 - (int)(_outcomeTime * 26.0f);
                    gfx.fillCircle(wx - 16, py, 5, C_WHITE);
                    gfx.drawTextOutlined(wx - 34, py - 12, "..PFF!", C_CYAN, C_OUTLINE, 1);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 86. MG_A_SHAVE_WOLF — BARBERSHOP CLOSE-UP WOLF CHIN SHAVE!
        // -----------------------------------------------------------------
        case MG_A_SHAVE_WOLF: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            // Rotating red/white/cyan barbershop poles framing left & right edges!
            int poleShift = (int)(_mgTime * 36.0f) % 24;
            for (int y = -24; y < 106; y += 8) {
                int stripe = ((y + 24) / 8) % 3;
                uint16_t pCol = (stripe == 0) ? C_CRIMSON : ((stripe == 1) ? C_WHITE : C_SKY);
                gfx.fillRect(0, y + poleShift, 12, 8, pCol);
                gfx.fillRect(CANVAS_W - 12, y + poleShift, 12, 8, pCol);
            }
            gfx.drawVLine(12, 0, 106, C_OUTLINE);
            gfx.drawVLine(CANVAS_W - 13, 0, 106, C_OUTLINE);

            // Giant Close-up Wolf Jaw & Chin!
            uint16_t jawSkin = (_outcome == Outcome::WON)
                               ? rgb565BE(255, 198, 186) : rgb565BE(232, 184, 174);
            // Neck underneath
            gfx.fillRect(88, 86, 92, 22, rgb565BE(86, 88, 106));
            // Big rounded chin
            gfx.fillRoundedRect(38, 22, 192, 74, jawSkin);
            gfx.drawRect(38, 22, 192, 74, C_OUTLINE);
            // Rosy chin dimple & smooth blush highlights
            gfx.fillCircle(72, 46, 8, C_PINK);
            gfx.fillCircle(196, 46, 8, C_PINK);
            gfx.drawHLine(128, 86, 12, rgb565BE(196, 134, 128));

            // Wolf upper muzzle + smiling fangs peeking at very top!
            gfx.fillRoundedRect(34, -4, 200, 30, rgb565BE(92, 94, 112));
            gfx.drawHLine(34, 26, 200, C_OUTLINE);
            gfx.fillRoundedRect(118, -2, 32, 16, rgb565BE(32, 28, 38)); // nose tip
            gfx.fillTriangle(86, 26, 93, 39, 100, 26, C_WHITE);        // left fang
            gfx.fillTriangle(168, 26, 175, 39, 182, 26, C_WHITE);      // right fang
            gfx.drawLine(86, 26, 93, 39, C_OUTLINE, 1);
            gfx.drawLine(100, 26, 93, 39, C_OUTLINE, 1);
            gfx.drawLine(168, 26, 175, 39, C_OUTLINE, 1);
            gfx.drawLine(182, 26, 175, 39, C_OUTLINE, 1);

            // 3 Fur Patches (or gleaming sparkles once shaved!)
            for (int i = 0; i < 3; ++i) {
                int px = (int)_m.ex[i];
                int py = (int)_m.ey[i];
                if (_m.eAlive[i]) {
                    bool targeted = (fabsf(_m.px - _m.ex[i]) <= _m.valueA) && (_outcome == Outcome::PENDING);
                    // Frothy white shaving foam halo
                    gfx.fillCircle(px - 10, py + 4, 8, C_WHITE);
                    gfx.fillCircle(px + 10, py + 4, 8, C_WHITE);
                    gfx.fillCircle(px,      py - 5, 9, C_WHITE);
                    // Thick shaggy dark fur tuft!
                    uint16_t tuftCol = rgb565BE(44, 42, 56);
                    gfx.fillCircle(px, py + 2, 13, tuftCol);
                    gfx.fillTriangle(px - 15, py + 2, px - 9, py + 17, px - 2, py + 6, tuftCol);
                    gfx.fillTriangle(px - 4,  py + 6, px,     py + 19, px + 5, py + 6, tuftCol);
                    gfx.fillTriangle(px + 3,  py + 6, px + 10, py + 17, px + 15, py + 2, tuftCol);
                    // Bristle hairs
                    gfx.drawLine(px - 6, py - 4, px - 8, py + 9, C_BLACK, 1);
                    gfx.drawLine(px,     py - 5, px,     py + 11, C_BLACK, 1);
                    gfx.drawLine(px + 6, py - 4, px + 8, py + 9, C_BLACK, 1);
                    if (targeted) {
                        gfx.drawRingThick(px, py + 2, 17, 2, C_GOLD);
                    }
                } else {
                    // Squeaky-clean shimmering star!
                    int sr = 4 + (((int)(_globalTime * 10.0f) + i) & 1) * 2;
                    drawComicStar(gfx, px, py, sr, C_GOLD);
                }
            }

            // Gleaming Barber Razor sweeping across the chin!
            int rx = (int)_m.px;
            float normX = (_m.px - (float)CANVAS_CX) / 80.0f;
            int ry = 67 - (int)(normX * normX * 10.0f);
            int swipeY = (_m.actionTimer > 0.0f) ? 8 : 0;

            if (_outcome == Outcome::PENDING) {
                // Shave swipe flash!
                if (_m.actionTimer > 0.06f) {
                    gfx.fillRectBlend50(rx - 14, ry - 10, 28, 22, _m.flagA ? C_CRIMSON : C_WHITE);
                    if (_m.flagA) {
                        gfx.drawTextOutlinedCentered(rx, ry - 20, "WHOOSH!", C_AMBER, C_OUTLINE, 1);
                    }
                }
                // Razor handle (crimson)
                gfx.fillRoundedRect(rx - 4, ry + 6 + swipeY, 8, 22, C_CRIMSON);
                gfx.drawRect(rx - 4, ry + 6 + swipeY, 8, 22, C_OUTLINE);
                // Shiny chrome razor head!
                gfx.fillRoundedRect(rx - 16, ry - 4 + swipeY, 32, 11, C_STONE);
                gfx.fillRect(rx - 14, ry - 3 + swipeY, 28, 4, C_WHITE);
                gfx.drawRect(rx - 16, ry - 4 + swipeY, 32, 11, C_OUTLINE);
                gfx.drawHLine(rx - 14, ry + 2 + swipeY, 28, C_CYAN);
            } else if (_outcome == Outcome::WON) {
                // Gleaming sparkle chorus across squeaky-clean chin!
                drawComicStar(gfx, 78,  48, 6, C_WHITE);
                drawComicStar(gfx, 134, 62, 7, C_GOLD);
                drawComicStar(gfx, 190, 48, 6, C_WHITE);
            }

            // Remaining patch pips top-right
            for (int i = 0; i < 3; ++i) {
                gfx.fillCircle(216 + i * 13, 8, 4, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(216 + i * 13, 8, 4, C_WHITE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 87. MG_A_MOSQUITO_SLAP — BUZZING MOSQUITO ON RED'S ARM!
        // -----------------------------------------------------------------
        case MG_A_MOSQUITO_SLAP: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Red's giant close-up forearm across lower canvas!
            uint16_t skinMain = rgb565BE(255, 206, 168);
            uint16_t skinHi   = rgb565BE(255, 228, 200);
            uint16_t skinShad = rgb565BE(224, 166, 128);

            // Crimson hooded cloak sleeve on left
            gfx.fillRoundedRect(-4, 58, 52, 46, C_CRIMSON);
            gfx.fillRect(42, 58, 7, 46, C_GOLD);
            gfx.drawRect(-4, 58, 52, 46, C_OUTLINE);

            // Forearm skin
            gfx.fillRoundedRect(48, 66, 178, 36, skinMain);
            gfx.fillRect(50, 68, 172, 6, skinHi);
            gfx.fillRect(50, 94, 172, 7, skinShad);
            gfx.drawRect(48, 66, 178, 36, C_OUTLINE);

            // Closed hand/fist on right
            gfx.fillRoundedRect(222, 62, 42, 40, skinMain);
            gfx.drawRect(222, 62, 42, 40, C_OUTLINE);
            gfx.drawHLine(238, 74, 24, skinShad);
            gfx.drawHLine(238, 86, 24, skinShad);

            int mx = (int)_m.ex[0];
            int my = (int)_m.ey[0];

            if (_outcome == Outcome::PENDING) {
                if (_m.step == 0) {
                    // Buzzing wildly overhead!
                    MgScenes::drawMosquito(gfx, mx, my, _mgTime);
                    if (((int)(_mgTime * 10.0f) & 1) == 0) {
                        gfx.drawTextOutlined(mx + 10, my - 10, "BZZ!", C_GOLD, C_OUTLINE, 1);
                    }
                } else {
                    // LANDED ON ARM! Flashing target + giant "!" + swelling crimson belly!
                    bool blink = (((int)(_mgTime * 20.0f)) & 1) == 0;
                    gfx.drawRingThick(mx, my, blink ? 16 : 13, 2, blink ? C_RED_BRIGHT : C_GOLD);
                    MgScenes::drawMosquito(gfx, mx, my, _mgTime * 0.25f);
                    float drink01 = clampf(1.0f - _m.timerB / (_m.valueD > 0.01f ? _m.valueD : 1.0f), 0.0f, 1.0f);
                    gfx.fillCircle(mx + 3, my + 1, 2 + (int)(drink01 * 3.5f), C_CRIMSON);
                    int popY = (int)(fabsf(sinf(_mgTime * 18.0f)) * 4.0f);
                    gfx.drawTextOutlinedCentered(mx, my - 32 - popY, "!", blink ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 2);
                    gfx.drawTextOutlinedCentered(mx, my - 44, "SLAP!", C_WHITE, C_CRIMSON, 1);
                }
            } else if (_outcome == Outcome::WON) {
                // SMACK!! Flattened mosquito + comic starburst + cartoon hand slamming down!
                gfx.fillCircle(mx, 72, 7, C_CRIMSON);
                gfx.drawLine(mx - 10, 72, mx + 10, 72, C_BLACK, 2);
                gfx.drawLine(mx - 6, 68, mx + 6, 76, C_BLACK, 1);
                drawComicBurst(gfx, mx, 64, 24, 11, C_GOLD, C_WHITE, _outcomeTime * 4.0f);
                int lift = (int)(clampf((_outcomeTime - 0.14f) * 70.0f, 0.0f, 22.0f));
                drawSlapHand(gfx, mx, 64 - lift, skinMain);
            } else {
                // FAIL!
                if (_m.flagA) {
                    // Slapped Red's own arm too early!
                    gfx.fillCircleBlend50(CANVAS_CX, 78, 16, C_CRIMSON);
                    drawSlapHand(gfx, CANVAS_CX, 74, C_RED_BRIGHT);
                    // Smug mosquito buzzing safely away up top!
                    int fx = mx + (int)(_outcomeTime * 45.0f);
                    int fy = my - (int)(_outcomeTime * 22.0f);
                    MgScenes::drawMosquito(gfx, fx, fy, _globalTime);
                } else {
                    // Big itchy red mosquito bite welt + fat mosquito flying off!
                    int weltR = 6 + (((int)(_outcomeTime * 14.0f)) & 1);
                    gfx.fillCircle(mx, 67, weltR, C_RED_BRIGHT);
                    gfx.fillCircle(mx, 66, 3, C_PINK);
                    gfx.drawTextOutlinedCentered(mx, 48, "ITCH!!", C_RED_BRIGHT, C_OUTLINE, 1);
                    int fx = mx + (int)(_outcomeTime * 95.0f);
                    int fy = 56 - (int)(_outcomeTime * 75.0f);
                    MgScenes::drawMosquito(gfx, fx, fy, _globalTime);
                    gfx.fillCircle(fx + 3, fy + 2, 5, C_CRIMSON); // bloated red belly!
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 88. MG_A_THREAD_NEEDLE — GIANT SILVER NEEDLE + CRIMSON THREAD!
        // -----------------------------------------------------------------
        case MG_A_THREAD_NEEDLE: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);
            // Rich deep sewing-table velvet backdrop center band so silver needle & crimson thread POP!
            gfx.fillRectBlend50(0, 12, CANVAS_W, 84, rgb565BE(18, 12, 34));
            gfx.drawHLine(0, 12, CANVAS_W, C_GOLD);
            gfx.drawHLine(0, 96, CANVAS_W, C_GOLD);

            int nx = (int)_m.ex[0];
            int ny = (int)_m.ey[0];
            int tx = (int)_m.px;
            int ty = (int)_m.py;

            // Alignment preview glow when eye aligns with thread Y!
            float eyeCenterY = _m.ey[0] - 2.0f;
            bool aligned = (fabsf(eyeCenterY - _m.py) <= _m.valueC);

            if (_outcome == Outcome::PENDING && _m.step == 0) {
                gfx.drawDottedLine(tx + 4, ty, nx - 5, ty, aligned ? C_EMERALD : C_CREAM, 5);
            }

            // Pinched fingers on far left holding the crimson thread!
            uint16_t skinCol = rgb565BE(255, 206, 168);
            gfx.fillRoundedRect(-4, ty - 14, 52, 14, skinCol);
            gfx.fillRoundedRect(-4, ty + 1,  52, 14, skinCol);
            gfx.drawRect(-4, ty - 14, 52, 14, C_OUTLINE);
            gfx.drawRect(-4, ty + 1,  52, 14, C_OUTLINE);
            // Golden sewing thimble on thumb!
            gfx.fillRoundedRect(38, ty - 13, 12, 12, C_GOLD);
            gfx.drawRect(38, ty - 13, 12, 12, C_OUTLINE);

            // Giant gleaming silver needle!
            MgScenes::drawNeedle(gfx, nx, ny);
            // Bright highlight around eye when lined up!
            if (aligned && _outcome == Outcome::PENDING) {
                gfx.drawRect(nx - 4, ny - 12, 8, 20, C_EMERALD);
                gfx.drawRect(nx - 5, ny - 13, 10, 22, C_WHITE);
            }

            // Crimson thread!
            if (_outcome == Outcome::LOST && _m.step == 1) {
                // Hilarious accordion-crumpled thread after bonking the silver shaft!
                gfx.drawLine(46, ty, 152, ty, C_CRIMSON, 3);
                gfx.drawLine(152, ty, 160, ty - 8, C_RED_BRIGHT, 2);
                gfx.drawLine(160, ty - 8, 168, ty + 9, C_CRIMSON, 2);
                gfx.drawLine(168, ty + 9, 176, ty - 6, C_RED_BRIGHT, 2);
                gfx.drawLine(176, ty - 6, nx - 4, ty + 2, C_CRIMSON, 2);
                drawComicBurst(gfx, nx - 4, ty, 10, 4, C_GOLD, C_WHITE, _outcomeTime * 8.0f);
            } else {
                // Smooth crimson thread (with waving silk ribbon tail if threaded through!)
                int tipEnd = (tx < nx + 4) ? tx : (nx + 4);
                gfx.drawLine(46, ty, tipEnd, ty, C_CRIMSON, 3);
                gfx.drawLine(46, ty - 1, tipEnd, ty - 1, C_RED_BRIGHT, 1);

                if (tx > nx + 4) {
                    int prevX = nx + 4;
                    int prevY = ty;
                    for (int sx = nx + 10; sx <= tx; sx += 8) {
                        int wave = (int)(sinf((float)(sx - nx) * 0.14f - _globalTime * 14.0f) * 5.0f);
                        gfx.drawLine(prevX, prevY, sx, ty + wave, C_CRIMSON, 3);
                        gfx.drawLine(prevX, prevY - 1, sx, ty + wave - 1, C_PINK, 1);
                        prevX = sx;
                        prevY = ty + wave;
                    }
                    // Redraw right side of needle rim over thread so it visibly passes THROUGH the eye!
                    gfx.drawVLine(nx + 2, ny - 11, 18, C_GOLD);
                    gfx.drawVLine(nx + 1, ny - 34, 23, C_STONE);
                    gfx.drawVLine(nx + 1, ny + 7,  27, C_STONE);
                } else {
                    // Pointed thread tip aiming right
                    gfx.fillTriangle(tx, ty - 2, tx + 6, ty, tx, ty + 2, C_GOLD);
                }

                if (_outcome == Outcome::WON) {
                    drawComicStar(gfx, nx, ty - 14, 5, C_GOLD);
                    drawComicStar(gfx, nx + 26, ty + 10, 5, C_WHITE);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 89. MG_A_KEY_UNLOCK — GIANT GOLDEN KEY + GRANDMA'S COTTAGE LOCK!
        // -----------------------------------------------------------------
        case MG_A_KEY_UNLOCK: {
            int khX = (int)_m.ex[0];
            int khY = (int)_m.ey[0];

            // Warm cozy cottage glow & Grandma waving inside doorway behind sliding door!
            int doorShift = (_outcome == Outcome::WON)
                            ? (int)(clampf(_outcomeTime * 95.0f, 0.0f, 54.0f)) : 0;
            int doorW = CANVAS_W - doorShift;

            if (_outcome == Outcome::WON) {
                gfx.fillGradientV(0, 106, 255, 224, 112, 248, 152, 54);
                uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, ANIM_SPECIAL, _globalTime * 2.0f);
                gfx.drawSpriteFeet(SPR_GRANDMA, gFr, CANVAS_W - 24, 100, 2, true);
                drawComicStar(gfx, CANVAS_W - 38, 28, 5, C_WHITE);
            }

            // Vertical oak timber planks
            gfx.fillRect(0, 0, doorW, 106, C_WOOD);
            for (int x = 0; x < doorW; x += 28) {
                gfx.drawVLine(x, 0, 106, C_WOOD_DARK);
                gfx.drawVLine(x + 1, 0, 106, rgb565BE(142, 90, 52));
            }
            // Crossbeam & wrought iron strap hinges on left
            gfx.fillRect(0, 12, doorW, 10, C_WOOD_DARK);
            gfx.fillRect(0, 88, doorW, 12, C_WOOD_DARK);
            gfx.fillRect(0, 13, 34, 8, C_STONE_DK);
            gfx.fillRect(0, 89, 34, 8, C_STONE_DK);
            gfx.fillCircle(26, 17, 2, C_STONE);
            gfx.fillCircle(26, 93, 2, C_STONE);
            if (doorShift > 0) {
                gfx.drawVLine(doorW - 1, 0, 106, C_OUTLINE);
            }

            // Ornate brass escutcheon backplate around keyhole!
            int lockX = khX - doorShift / 2;
            gfx.fillRoundedRect(lockX - 28, khY - 26, 56, 52, rgb565BE(136, 92, 24));
            gfx.drawRect(lockX - 28, khY - 26, 56, 52, C_GOLD);
            gfx.fillCircle(lockX - 22, khY - 20, 2, C_GOLD);
            gfx.fillCircle(lockX + 22, khY - 20, 2, C_GOLD);
            gfx.fillCircle(lockX - 22, khY + 20, 2, C_GOLD);
            gfx.fillCircle(lockX + 22, khY + 20, 2, C_GOLD);

            // Ornate Keyhole!
            MgScenes::drawKeyhole(gfx, lockX, khY);

            bool aligned = (fabsf(_m.px - _m.ex[0]) <= _m.valueC) && (_outcome == Outcome::PENDING);
            if (aligned) {
                gfx.drawRingThick(lockX, khY, 21, 2, C_EMERALD);
                gfx.drawTextOutlinedCentered(lockX, khY - 36, "!", C_EMERALD, C_OUTLINE, 1);
            }

            // Giant Golden Key!
            int kx = (_outcome == Outcome::WON) ? lockX : (int)_m.px;
            int ky = (int)_m.py;
            if (_outcome == Outcome::LOST && _m.step == 1) {
                // Rebounding clanged key!
                ky += (int)(fabsf(sinf(_outcomeTime * 20.0f)) * 9.0f);
                drawComicBurst(gfx, kx, khY + 4, 15, 6, C_AMBER, C_WHITE, _outcomeTime * 7.0f);
            }
            if (_outcome == Outcome::WON) {
                // Key turned inside the keyhole + giant golden CLICK starburst!
                drawComicBurst(gfx, lockX, khY, 24, 10, C_GOLD, C_WHITE, _outcomeTime * 5.0f);
                gfx.drawRingThick(lockX, khY, 9, 3, C_GOLD);
                gfx.fillRect(lockX - 3, khY - 12, 6, 24, C_GOLD);
                gfx.drawRect(lockX - 3, khY - 12, 6, 24, C_OUTLINE);
            } else {
                // Helpful bouncing golden alignment chevron directly over key center!
                if (_m.step == 0) {
                    int bob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 3.0f);
                    gfx.fillTriangle(kx, ky - 14 - bob, kx - 5, ky - 7 - bob, kx + 5, ky - 7 - bob,
                                     aligned ? C_EMERALD : C_GOLD);
                }
                MgScenes::drawKey(gfx, kx, ky);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 90. MG_A_DONT_PRESS — GIANT TEMPTING BIG RED BUTTON!!
        // -----------------------------------------------------------------
        case MG_A_DONT_PRESS: {
            // High-alert dramatic comic hazard studio!
            gfx.fillGradientV(0, 106, 26, 12, 34, 46, 14, 28);

            // Pulsing crimson sunburst rays behind button!
            float pulse = 0.5f + 0.5f * sinf(_mgTime * 10.0f);
            for (int i = 0; i < 12; ++i) {
                float a = (float)i * 0.5236f + _mgTime * 0.45f;
                int x1 = CANVAS_CX + (int)(cosf(a) * 160.0f);
                int y1 = 60 + (int)(sinf(a) * 100.0f);
                int x2 = CANVAS_CX + (int)(cosf(a + 0.14f) * 160.0f);
                int y2 = 60 + (int)(sinf(a + 0.14f) * 100.0f);
                gfx.fillTriangle(CANVAS_CX, 60, x1, y1, x2, y2,
                                 (pulse > 0.5f) ? C_CRIMSON : rgb565BE(98, 20, 42), true);
            }

            // Scrolling yellow & black hazard caution stripes top & bottom!
            int hOff = (int)(_mgTime * 42.0f) % 16;
            for (int x = -16; x < CANVAS_W + 16; x += 16) {
                gfx.fillRect(x + hOff, 0,  8, 8, C_GOLD);
                gfx.fillRect(x + hOff + 8, 0, 8, 8, C_BLACK);
                gfx.fillRect(x - hOff + 16, 98, 8, 8, C_GOLD);
                gfx.fillRect(x - hOff + 24, 98, 8, 8, C_BLACK);
            }

            // Red nervously covering ears (left) & Wolf mischievously tempting (right)!
            bool exploded = (_outcome == Outcome::LOST);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,
                (_outcome == Outcome::WON) ? ANIM_SPECIAL : (exploded ? ANIM_HIT : ANIM_IDLE),
                _globalTime * 1.8f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF,
                exploded ? ANIM_HIT : ANIM_IDLE, _globalTime * 1.8f);
            SpriteTint castTint = exploded ? TINT_SILHOUETTE : TINT_NONE;
            int hop = (_outcome == Outcome::WON) ? (int)(fabsf(sinf(_outcomeTime * 14.0f)) * 10.0f) : 0;
            gfx.fillEllipseShadow(34, 94, 15, 4);
            gfx.fillEllipseShadow(234, 94, 18, 4);
            gfx.drawSpriteFeet(SPR_RED,  rFr, 34,  94 - hop, 2, false, castTint);
            gfx.drawSpriteFeet(SPR_WOLF, wFr, 234, 94,       2, true,  castTint);

            // Giant shiny tempting Big Red Button!
            if (_outcome == Outcome::PENDING) {
                gfx.fillCircleBlend50(CANVAS_CX, 62, 34 + (int)(pulse * 8.0f), C_RED_BRIGHT);
            }
            MgScenes::drawBigRedButton(gfx, CANVAS_CX, 62, _m.flagA);

            if (_outcome == Outcome::PENDING) {
                // Bouncing neon arrows pointing straight at the button!
                int arrShift = (int)(fabsf(sinf(_mgTime * 12.0f)) * 8.0f);
                bool blink   = (((int)(_mgTime * 10.0f)) & 1) == 0;
                uint16_t aCol = blink ? C_GOLD : C_CYAN;
                // Left arrow ->
                gfx.fillTriangle(88 + arrShift, 60, 74 + arrShift, 52, 74 + arrShift, 68, aCol);
                gfx.fillRect(62 + arrShift, 57, 14, 6, aCol);
                // Right arrow <-
                gfx.fillTriangle(180 - arrShift, 60, 194 - arrShift, 52, 194 - arrShift, 68, aCol);
                gfx.fillRect(192 - arrShift, 57, 14, 6, aCol);
                // Top arrow v
                gfx.fillTriangle(CANVAS_CX, 44 + arrShift / 2,
                                 CANVAS_CX - 8, 34 + arrShift / 2,
                                 CANVAS_CX + 8, 34 + arrShift / 2, blink ? C_RED_BRIGHT : C_GOLD);

                // Rotating mischievous WarioWare warning/bait banners!
                static const char* TAUNTS[4] = {
                    "DO NOT PRESS!!",
                    "SERIOUSLY DON'T!",
                    "SO SHINY... NO!",
                    "HANDS OFF!!"
                };
                int tIdx = (_m.count + (int)(_mgTime / 0.72f)) & 3;
                gfx.drawTextOutlinedCentered(CANVAS_CX, 16, TAUNTS[tIdx],
                                             blink ? C_GOLD : C_WHITE, C_CRIMSON, 1);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 85, "WAIT OUT FUSE!", C_CREAM, C_OUTLINE, 1);
            } else if (_outcome == Outcome::LOST) {
                // HUGE COMICAL CARTOON MUSHROOM-CLOUD EXPLOSION!!
                float ex = clampf(_outcomeTime * 3.2f, 0.15f, 1.0f);
                int r1 = (int)(ex * 68.0f);
                int r2 = (int)(ex * 50.0f);
                int r3 = (int)(ex * 32.0f);
                drawComicBurst(gfx, CANVAS_CX, 56, r1 + 14, r2, C_RED_BRIGHT, C_ORANGE, _outcomeTime * 3.0f);
                gfx.fillCircle(CANVAS_CX - 28, 42 - (int)(ex * 12.0f), r3, C_ORANGE);
                gfx.fillCircle(CANVAS_CX + 28, 42 - (int)(ex * 12.0f), r3, C_ORANGE);
                gfx.fillCircle(CANVAS_CX,      32 - (int)(ex * 16.0f), r2, C_GOLD);
                gfx.fillCircle(CANVAS_CX,      46, r3, C_WHITE);
            } else {
                // Smug golden halo floating above untouched button!
                int hBob = (int)(sinf(_outcomeTime * 10.0f) * 2.0f);
                gfx.drawCircle(CANVAS_CX, 34 + hBob, 14, C_GOLD);
                gfx.drawCircle(CANVAS_CX, 34 + hBob, 13, C_WHITE);
                drawComicStar(gfx, CANVAS_CX - 24, 48, 5, C_GOLD);
                drawComicStar(gfx, CANVAS_CX + 24, 48, 5, C_EMERALD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 91. MG_A_RADISH_YANK — RED & PIP RIP COLOSSAL RADISH OUT OF SOIL!
        // -----------------------------------------------------------------
        case MG_A_RADISH_YANK: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Cute Grandma's garden wooden picket fence in mid-ground
            gfx.fillRect(0, 62, CANVAS_W, 4, C_CREAM);
            gfx.fillRect(0, 72, CANVAS_W, 4, C_CREAM);
            for (int x = 8; x < CANVAS_W; x += 18) {
                gfx.fillRect(x, 54, 7, 26, C_CREAM);
                gfx.fillTriangle(x, 54, x + 3, 49, x + 7, 54, C_CREAM);
                gfx.drawRect(x, 54, 7, 26, C_WOOD);
            }

            // Compute radish lift & mash strain animation!
            float lift = _m.valueA * 36.0f;
            if (_outcome == Outcome::WON) {
                lift = 36.0f + _outcomeTime * 105.0f;
            }
            int wobAmp = (_outcome == Outcome::PENDING) ? (int)(1.0f + _m.valueA * 4.5f) : 0;
            int wobX   = (wobAmp > 0) ? (int)(sinf(_mgTime * 40.0f) * (float)wobAmp) : 0;
            int radX   = CANVAS_CX + wobX;
            int baseY  = 84;
            bool poppedFree = (lift >= 24.0f) || (_outcome == Outcome::WON);

            // If still buried in soil, draw radish BEHIND the foreground soil bed!
            if (!poppedFree) {
                MgScenes::drawRadish(gfx, radX, baseY, (int)lift);
            }

            // Foreground garden soil bed (y = 76..106)
            gfx.fillRect(0, 76, CANVAS_W, 30, C_DIRT);
            gfx.fillRect(0, 75, CANVAS_W, 5, C_DIRT_TOP);
            // Grass borders framing left & right of garden plot
            gfx.fillRect(0, 74, 58, 6, C_GRASS);
            gfx.fillRect(210, 74, 58, 6, C_GRASS);
            gfx.drawHLine(0, 74, 58, C_GRASS_HI);
            gfx.drawHLine(210, 74, 58, C_GRASS_HI);

            // Soil cracks & crater hole under the colossal radish!
            if (poppedFree) {
                gfx.fillCircle(CANVAS_CX, 82, 16, C_BLACK);
                gfx.drawCircle(CANVAS_CX, 82, 16, C_DIRT_TOP);
                // Draw freed colossal radish soaring in front!
                MgScenes::drawRadish(gfx, radX, baseY, (int)lift);
                if (_outcome == Outcome::WON) {
                    drawComicStar(gfx, radX - 18, baseY - (int)lift, 5, C_GOLD);
                    drawComicStar(gfx, radX + 18, baseY - (int)lift - 8, 5, C_WHITE);
                }
            } else {
                // Cracking dirt mound lines growing as player mashes!
                int cLen = 8 + (int)(_m.valueA * 22.0f);
                gfx.drawLine(CANVAS_CX - 8, 78, CANVAS_CX - 8 - cLen, 85, C_BLACK, 2);
                gfx.drawLine(CANVAS_CX + 8, 78, CANVAS_CX + 8 + cLen, 85, C_BLACK, 2);
                gfx.drawLine(CANVAS_CX,     79, CANVAS_CX + 4,        90, C_BLACK, 1);
            }

            // Red (left) & Pip (right) gripping the leafy tops and leaning back hard!
            int lean = (_m.actionTimer > 0.0f) ? 6 : 0;
            if (_outcome == Outcome::WON) {
                lean = 10 + (int)(clampf(_outcomeTime * 40.0f, 0.0f, 14.0f));
            }
            int redX = 88 - lean;
            int pipX = 180 + lean;
            int hop  = (_outcome == Outcome::WON) ? (int)(fabsf(sinf(_outcomeTime * 14.0f)) * 10.0f) : 0;

            // Taut grip lines connecting Red & Pip's hands to the radish leaves while pulling!
            if (_outcome != Outcome::WON) {
                int leafY = baseY - (int)lift - 18;
                gfx.drawLine(redX + 12, 68, radX - 8, leafY, C_WHITE, 2);
                gfx.drawLine(pipX - 12, 68, radX + 8, leafY, C_WHITE, 2);
            }

            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,
                (_outcome == Outcome::WON) ? ANIM_SPECIAL : ((lean > 0) ? ANIM_ATTACK : ANIM_IDLE),
                _globalTime * 2.0f);
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP,
                (_outcome == Outcome::WON || lean > 0) ? ANIM_RUN : ANIM_IDLE,
                _globalTime * 2.2f);

            gfx.fillEllipseShadow(redX, 88, 15, 4);
            gfx.fillEllipseShadow(pipX, 88, 13, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, redX, 88 - hop, 2, false);
            gfx.drawSpriteFeet(SPR_PIP, pFr, pipX, 88 - hop, 2, true);

            // Straining comic sweat drops & "HEAVE!" pop on mash!
            if (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING) {
                drawSweatDrop(gfx, redX - 16, 46);
                drawSweatDrop(gfx, pipX + 16, 46);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 20, (_m.count & 1) ? "HEAVE!" : "HO!!",
                                             C_GOLD, C_OUTLINE, 1);
            }

            // Crisp top-right pull progress bar!
            MgScenes::drawMeterBar(gfx, 186, 4, 74, 9, _m.valueA, (_m.valueA > 0.72f) ? C_EMERALD : C_GOLD);
            break;
        }

        default:
            break;
    }
}
