#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//  STAGE 14: BRAIN & PUZZLES (IDs 152..163 — 12 Microgames!)
// =========================================================================

static float brainAngleDiff(float a, float b) {
    float d = fmodf(a - b + 9.424778f, 6.283185f) - 3.141593f;
    return fabsf(d);
}

static void drawForestBunny(GfxCanvas& gfx, int cx, int feetY, bool lit, bool hopped) {
    int y = feetY - (hopped ? 10 : 0);
    uint16_t col  = lit ? C_CREAM : rgb565BE(12, 18, 30);
    uint16_t earIn = lit ? C_PINK : rgb565BE(12, 18, 30);
    uint16_t out  = lit ? C_OUTLINE : rgb565BE(24, 38, 56);
    // Tall iconic bunny ears!
    gfx.fillRoundedRect(cx - 8, y - 40, 5, 16, col);
    gfx.fillRoundedRect(cx + 3, y - 40, 5, 16, col);
    gfx.drawRect(cx - 8, y - 40, 5, 16, out);
    gfx.drawRect(cx + 3, y - 40, 5, 16, out);
    if (lit) {
        gfx.fillRect(cx - 6, y - 37, 2, 10, earIn);
        gfx.fillRect(cx + 5, y - 37, 2, 10, earIn);
    }
    // Round head & plump body
    gfx.fillCircle(cx, y - 20, 9, col);
    gfx.drawCircle(cx, y - 20, 9, out);
    gfx.fillRoundedRect(cx - 11, y - 14, 22, 14, col);
    gfx.drawRect(cx - 11, y - 14, 22, 14, out);
    // Fluffy cotton tail
    gfx.fillCircle(cx + 12, y - 6, 4, col);
    if (lit) {
        gfx.fillRect(cx - 4, y - 22, 2, 2, C_BLACK);
        gfx.fillRect(cx + 2, y - 22, 2, 2, C_BLACK);
        gfx.putPixel(cx, y - 19, C_PINK);
    }
}

static void drawPineSilhouette(GfxCanvas& gfx, int cx, int feetY, bool lit) {
    uint16_t trunk = lit ? C_WOOD_DARK : rgb565BE(12, 18, 30);
    uint16_t leaf1 = lit ? C_PINE : rgb565BE(12, 18, 30);
    uint16_t leaf2 = lit ? C_GRASS : rgb565BE(16, 26, 42);
    gfx.fillRect(cx - 4, feetY - 12, 8, 12, trunk);
    gfx.fillTriangle(cx, feetY - 42, cx - 15, feetY - 22, cx + 15, feetY - 22, leaf2);
    gfx.fillTriangle(cx, feetY - 32, cx - 19, feetY - 10, cx + 19, feetY - 10, leaf1);
    if (lit) {
        gfx.drawLine(cx, feetY - 42, cx - 15, feetY - 22, C_GRASS_HI, 1);
        gfx.drawLine(cx, feetY - 42, cx + 15, feetY - 22, C_OUTLINE, 1);
    }
}

static void drawLantern(GfxCanvas& gfx, int cx, int cy, bool lit, bool selected) {
    // Chain up to crossbar at y = 18
    gfx.drawVLine(cx, 18, cy - 16 - 18, C_STONE);
    if (lit) {
        gfx.fillCircleBlend50(cx, cy + 2, 24, C_GOLD);
        gfx.fillCircleBlend50(cx, cy + 2, 15, C_WHITE);
    }
    // Iron cap & base
    gfx.fillTriangle(cx - 12, cy - 10, cx, cy - 18, cx + 12, cy - 10, C_STONE_DK);
    gfx.fillRect(cx - 12, cy - 10, 24, 3, C_STONE);
    // Glass chamber
    uint16_t glassCol = lit ? C_GOLD : rgb565BE(24, 28, 44);
    gfx.fillRoundedRect(cx - 10, cy - 7, 20, 22, glassCol);
    gfx.drawRect(cx - 10, cy - 7, 20, 22, selected ? C_CYAN : C_STONE);
    if (lit) {
        gfx.fillCircle(cx, cy + 4, 5, C_WHITE);
        gfx.fillTriangle(cx - 3, cy + 4, cx, cy - 5, cx + 3, cy + 4, C_CREAM);
    } else {
        gfx.drawVLine(cx - 5, cy - 4, 15, rgb565BE(44, 52, 74));
        gfx.drawVLine(cx + 5, cy - 4, 15, rgb565BE(44, 52, 74));
    }
    gfx.fillRect(cx - 12, cy + 15, 24, 4, C_STONE_DK);
    gfx.drawRect(cx - 12, cy + 15, 24, 4, C_OUTLINE);
}

static void drawCardCrown(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillRect(cx - 13, cy + 2, 26, 8, C_GOLD);
    gfx.fillTriangle(cx - 13, cy + 2, cx - 14, cy - 10, cx - 5, cy + 2, C_GOLD);
    gfx.fillTriangle(cx - 6,  cy + 2, cx,      cy - 13, cx + 6, cy + 2, C_GOLD);
    gfx.fillTriangle(cx + 5,  cy + 2, cx + 14, cy - 10, cx + 13, cy + 2, C_GOLD);
    gfx.drawRect(cx - 13, cy + 2, 26, 8, C_OUTLINE);
    gfx.fillCircle(cx - 13, cy - 10, 2, C_WHITE);
    gfx.fillCircle(cx,      cy - 13, 2, C_WHITE);
    gfx.fillCircle(cx + 13, cy - 10, 2, C_WHITE);
    gfx.fillCircle(cx,     cy + 6, 2, C_RED_BRIGHT);
    gfx.fillCircle(cx - 8, cy + 6, 2, C_CYAN);
    gfx.fillCircle(cx + 8, cy + 6, 2, C_CYAN);
}

static void drawCardBigHeart(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillCircle(cx - 6, cy - 4, 7, C_CRIMSON);
    gfx.fillCircle(cx + 6, cy - 4, 7, C_CRIMSON);
    gfx.fillTriangle(cx - 13, cy - 2, cx + 13, cy - 2, cx, cy + 13, C_CRIMSON);
    gfx.fillCircle(cx - 7, cy - 6, 2, C_PINK);
}

static void drawCardStar(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillTriangle(cx, cy - 15, cx - 5, cy + 2, cx + 5, cy + 2, C_GOLD);
    gfx.fillTriangle(cx, cy + 15, cx - 5, cy - 2, cx + 5, cy - 2, C_GOLD);
    gfx.fillTriangle(cx - 15, cy, cx + 2, cy - 5, cx + 2, cy + 5, C_GOLD);
    gfx.fillTriangle(cx + 15, cy, cx - 2, cy - 5, cx - 2, cy + 5, C_GOLD);
    gfx.fillCircle(cx, cy, 6, C_GOLD);
    gfx.fillCircle(cx, cy, 3, C_WHITE);
}

bool RedWareGame::initStageBrain() {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 152. MG_Q_BIGGER_NUM
        // -----------------------------------------------------------------
        case MG_Q_BIGGER_NUM: {
            _cmdText    = "PICK BIGGER!";
            _hintText   = "TAP THE LARGER NUMBER";
            _mgDuration = 4.1f / _speedMult;
            int a = 0, b = 0;
            if (_diffLevel == 1) {
                a = 1 + (int)(esp_random() % 9);
                do { b = 1 + (int)(esp_random() % 9); } while (((a > b) ? (a - b) : (b - a)) < 2);
            } else if (_diffLevel == 2) {
                a = 2 + (int)(esp_random() % 18);
                do { b = 2 + (int)(esp_random() % 18); } while (((a > b) ? (a - b) : (b - a)) < 2);
            } else {
                a = 12 + (int)(esp_random() % 86);
                int delta = 1 + (int)(esp_random() % 9);
                b = ((esp_random() & 1) == 0 && a + delta <= 99) ? (a + delta) : (a - delta);
            }
            _m.eType[0] = (uint8_t)a;
            _m.eType[1] = (uint8_t)b;
            _m.count    = (b > a) ? 1 : 0;                  // winning side 0 or 1
            _m.step     = 1 - _m.count;                     // start cursor on smaller!
            _m.timerA   = 0.0f;
            _m.valueA   = (0.58f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            return true;
        }

        // -----------------------------------------------------------------
        // 153. MG_Q_COLOR_MATCH
        // -----------------------------------------------------------------
        case MG_Q_COLOR_MATCH: {
            _cmdText    = "MATCH COLOR!";
            _hintText   = "TAP MATCHING GEM";
            _mgDuration = 4.4f / _speedMult;
            _m.count    = (int)(esp_random() % 4);          // 0=RED, 1=GOLD, 2=CYAN, 3=GREEN
            _m.step     = (_m.count + 1 + (int)(esp_random() % 3)) % 4;
            _m.timerA   = 0.0f;
            _m.valueA   = (0.54f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            return true;
        }

        // -----------------------------------------------------------------
        // 154. MG_Q_SAFE_CRACK
        // -----------------------------------------------------------------
        case MG_Q_SAFE_CRACK: {
            _cmdText       = "CRACK SAFE!";
            _hintText      = "TAP NOTCH 2 TIMES";
            _mgDuration    = 4.8f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 2;
            _m.valueA      = 0.85f;                         // starts away from top (-PI/2)
            float spd      = (2.60f + (_diffLevel - 1) * 0.38f) * _speedMult;
            _m.valueB      = ((esp_random() & 1) == 0) ? spd : -spd;
            _m.valueC      = 0.60f - (_diffLevel - 1) * 0.05f; // notch half-width (rad)
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 155. MG_Q_MATH_SIGN
        // -----------------------------------------------------------------
        case MG_Q_MATH_SIGN: {
            _cmdText    = "SOLVE IT!";
            _hintText   = "TAP THE RIGHT ANSWER";
            _mgDuration = 4.5f / _speedMult;
            int a = 2, b = 3, ans = 5;
            bool isSub = false;
            if (_diffLevel == 1) {
                a = 1 + (int)(esp_random() % 5);
                b = 1 + (int)(esp_random() % 4);
                ans = a + b;
            } else if (_diffLevel == 2) {
                a = 3 + (int)(esp_random() % 6);
                b = 2 + (int)(esp_random() % 6);
                ans = a + b;
            } else {
                isSub = (esp_random() & 1) == 0;
                if (isSub) {
                    a = 7 + (int)(esp_random() % 9);
                    b = 2 + (int)(esp_random() % 5);
                    ans = a - b;
                } else {
                    a = 4 + (int)(esp_random() % 6);
                    b = 3 + (int)(esp_random() % 6);
                    ans = a + b;
                }
            }
            _m.eType[0] = (uint8_t)a;
            _m.eType[1] = (uint8_t)b;
            _m.eType[2] = (uint8_t)ans;
            _m.flagA    = isSub;
            _m.count    = (int)(esp_random() % 3);          // winning choice index 0..2
            int d1 = (ans > 2) ? (ans - 1) : (ans + 2);
            int d2 = ans + 1;
            if (d2 == d1) d2 = ans + 3;
            int decIdx = 0;
            for (int i = 0; i < 3; ++i) {
                if (i == _m.count) {
                    _m.eType[3 + i] = (uint8_t)ans;
                } else {
                    _m.eType[3 + i] = (uint8_t)((decIdx == 0) ? d1 : d2);
                    decIdx++;
                }
            }
            _m.step   = (_m.count + 1) % 3;                 // starts away from answer
            _m.timerA = 0.0f;
            _m.valueA = (0.64f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            return true;
        }

        // -----------------------------------------------------------------
        // 156. MG_Q_SPOT_WOLF
        // -----------------------------------------------------------------
        case MG_Q_SPOT_WOLF: {
            _cmdText    = "SPOT WOLF!";
            _hintText   = "TAP LIGHT ON WOLF";
            _mgDuration = 4.2f / _speedMult;
            _m.count    = (int)(esp_random() % 3);          // Wolf slot
            for (int i = 0; i < 3; ++i) {
                if (i == _m.count) _m.eType[i] = 2;         // 2 = Wolf
                else               _m.eType[i] = (uint8_t)(esp_random() & 1); // 0=tree, 1=bunny
            }
            // Ensure variety when both decoys are identical occasionally? Random 0/1 is great!
            _m.step   = (_m.count + 1) % 3;
            _m.timerA = 0.0f;
            _m.valueA = (0.56f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            return true;
        }

        // -----------------------------------------------------------------
        // 157. MG_Q_ARROW_SYNC
        // -----------------------------------------------------------------
        case MG_Q_ARROW_SYNC: {
            _cmdText    = "GO NORTH!";
            _hintText   = "TAP ARROW AT NORTH (N)";
            _mgDuration = 4.2f / _speedMult;
            _m.valueA   = randf(0.8f, 2.4f);                // angle rad (North is -PI/2)
            float spd   = (2.60f + (_diffLevel - 1) * 0.38f) * _speedMult;
            _m.valueB   = ((esp_random() & 1) == 0) ? spd : -spd;
            _m.valueC   = 0.60f - (_diffLevel - 1) * 0.05f; // North zone half-width
            _m.step     = 0;
            return true;
        }

        // -----------------------------------------------------------------
        // 158. MG_Q_BRIDGE_GAP
        // -----------------------------------------------------------------
        case MG_Q_BRIDGE_GAP: {
            _cmdText    = "DROP BRIDGE!";
            _hintText   = "ALIGN PLANK IN GAP";
            _mgDuration = 4.2f / _speedMult;
            bool left   = (esp_random() & 1) == 0;
            _m.px       = left ? 66.0f : 202.0f;
            _m.py       = 44.0f;                            // hovers above chasm
            float spd   = (104.0f + (_diffLevel - 1) * 16.0f) * _speedMult;
            _m.pvx      = left ? spd : -spd;
            _m.valueA   = 22.0f - (_diffLevel - 1) * 2.0f;  // gap center tolerance
            _m.step     = 0;                                // 0=sliding, 1=dropping, 2=landed
            return true;
        }

        // -----------------------------------------------------------------
        // 159. MG_Q_MEMORY_FLASH
        // -----------------------------------------------------------------
        case MG_Q_MEMORY_FLASH: {
            _cmdText    = "REMEMBER!";
            _hintText   = "TAP FLASHED LANTERN";
            _mgDuration = 4.6f / _speedMult;
            _m.count    = (int)(esp_random() % 3);          // lantern that flashed
            _m.step     = (_m.count + 1) % 3;               // cursor starts elsewhere
            _m.flagA    = false;                            // false=flashing phase, true=pick phase
            _m.valueB   = 0.72f / (0.85f + 0.15f * _speedMult); // flash duration (~0.7s)
            _m.valueA   = (0.55f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            _m.timerA   = 0.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 160. MG_Q_SHADOW_MATCH
        // -----------------------------------------------------------------
        case MG_Q_SHADOW_MATCH: {
            _cmdText    = "FIND RED!";
            _hintText   = "TAP RED'S SILHOUETTE";
            _mgDuration = 4.2f / _speedMult;
            _m.step     = (int)(esp_random() & 1);          // 0=Wolf, 1=Crow, 2=RED!
            _m.timerA   = 0.0f;
            _m.valueA   = (0.56f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            return true;
        }

        // -----------------------------------------------------------------
        // 161. MG_Q_CLOCK_STRIKE
        // -----------------------------------------------------------------
        case MG_Q_CLOCK_STRIKE: {
            _cmdText    = "STRIKE 12!";
            _hintText   = "TAP HAND OVER 12";
            _mgDuration = 4.0f / _speedMult;
            _m.valueA   = randf(0.95f, 2.45f);              // hand angle (12 is -PI/2)
            _m.valueB   = (3.20f + (_diffLevel - 1) * 0.44f) * _speedMult; // fast clockwise!
            _m.valueC   = 0.64f - (_diffLevel - 1) * 0.05f; // 12 o'clock tolerance (rad)
            _m.step     = 0;
            return true;
        }

        // -----------------------------------------------------------------
        // 162. MG_Q_PAIR_CARD
        // -----------------------------------------------------------------
        case MG_Q_PAIR_CARD: {
            _cmdText    = "UNIQUE CARD!";
            _hintText   = "TAP THE ODD CARD OUT";
            _mgDuration = 4.1f / _speedMult;
            _m.count    = (int)(esp_random() % 3);          // unique card index
            _m.flagA    = (esp_random() & 1) == 0;          // false=2 Apples+Crown, true=2 Hearts+Star
            _m.step     = (_m.count + 1) % 3;
            _m.timerA   = 0.0f;
            _m.valueA   = (0.54f - (_diffLevel - 1) * 0.06f) / (0.82f + 0.18f * _speedMult);
            return true;
        }

        // -----------------------------------------------------------------
        // 163. MG_Q_STOP_AT_ZERO
        // -----------------------------------------------------------------
        case MG_Q_STOP_AT_ZERO: {
            _cmdText    = "WAIT FOR 0!";
            _hintText   = "TAP ONLY ON ZERO!";
            float stepT = (0.68f - (_diffLevel - 1) * 0.06f) / _speedMult;
            float jitter = (_diffLevel > 1) ? randf(-0.14f, 0.24f) * stepT : 0.0f;
            float tZero  = 3.0f * stepT + jitter;
            float zWin   = (0.78f - (_diffLevel - 1) * 0.09f) / (0.80f + 0.20f * _speedMult);
            _m.valueA    = stepT;                           // duration per tick (3, 2)
            _m.valueB    = tZero;                           // exact time 0! appears
            _m.valueC    = tZero + zWin;                    // exact deadline after 0!
            _mgDuration  = _m.valueC + 0.14f;
            _m.step      = 3;                               // displayed digit: 3 -> 2 -> 1 -> 0
            return true;
        }

        default: return false;
    }
}

void RedWareGame::updateStageBrain(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 152. MG_Q_BIGGER_NUM
        // -----------------------------------------------------------------
        case MG_Q_BIGGER_NUM: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = 1 - _m.step;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                float sx = (_m.step == 0) ? 74.0f : 194.0f;
                if (_m.step == _m.count) {
                    addHitstop(0.06f);
                    spawnBurst(sx, 54.0f, 28, C_GOLD, C_EMERALD, 45.0f, 135.0f, true, 2);
                    resolveOutcome(true, "BIG BRAIN!");
                } else {
                    spawnBurst(sx, 54.0f, 16, C_CRIMSON, C_CREAM, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "TOO SMALL!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 153. MG_Q_COLOR_MATCH
        // -----------------------------------------------------------------
        case MG_Q_COLOR_MATCH: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 4;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                if (_m.step == _m.count) {
                    addHitstop(0.07f);
                    spawnBurst(CANVAS_CX, 60.0f, 30, C_GOLD, C_WHITE, 45.0f, 145.0f, true, 2);
                    resolveOutcome(true, "GEM MATCHED!");
                } else {
                    spawnBurst(CANVAS_CX, 60.0f, 18, C_CRIMSON, C_STONE, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "WRONG COLOR!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 154. MG_Q_SAFE_CRACK
        // -----------------------------------------------------------------
        case MG_Q_SAFE_CRACK: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueA += _m.valueB * dt;
            if (_m.valueA >= 6.283185f) _m.valueA -= 6.283185f;
            if (_m.valueA < 0.0f)       _m.valueA += 6.283185f;

            if (_mgTime > 0.18f && _m.cooldown <= 0.0f && in.justPressed) {
                float d = brainAngleDiff(_m.valueA, -1.570796f);
                if (d <= _m.valueC) {
                    _m.count++;
                    _m.actionTimer = 0.28f;
                    _m.cooldown    = 0.28f / _speedMult;
                    addShake(3.2f);
                    spawnBurst(CANVAS_CX, 22.0f, 20, C_GOLD, C_EMERALD, 35.0f, 120.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.08f);
                        spawnBurst(CANVAS_CX, 56.0f, 34, C_GOLD, C_WHITE, 50.0f, 160.0f, true, 2);
                        resolveOutcome(true, "CRACKED OPEN!");
                        return;
                    }
                    // Reverse safe dial cleanly for tumbler #2!
                    _m.valueB = -_m.valueB * 1.10f;
                    _m.valueA += (_m.valueB > 0.0f) ? 0.42f : -0.42f;
                } else {
                    addShake(3.0f);
                    resolveOutcome(false, "LOCK JAMMED!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "STILL LOCKED!");
            break;
        }

        // -----------------------------------------------------------------
        // 155. MG_Q_MATH_SIGN
        // -----------------------------------------------------------------
        case MG_Q_MATH_SIGN: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 3;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                if (_m.step == _m.count) {
                    addHitstop(0.06f);
                    spawnBurst(192.0f, 54.0f, 28, C_EMERALD, C_GOLD, 45.0f, 135.0f, true, 2);
                    resolveOutcome(true, "A+ GENIUS!");
                } else {
                    spawnBurst(192.0f, 54.0f, 16, C_CRIMSON, C_CREAM, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "WRONG SUM!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "BELL RANG!");
            break;
        }

        // -----------------------------------------------------------------
        // 156. MG_Q_SPOT_WOLF
        // -----------------------------------------------------------------
        case MG_Q_SPOT_WOLF: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 3;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                float sx = 56.0f + _m.step * 78.0f;
                if (_m.step == _m.count) {
                    addHitstop(0.07f);
                    spawnBurst(sx, 62.0f, 28, C_GOLD, C_CYAN, 45.0f, 135.0f, true, 2);
                    resolveOutcome(true, "WOLF SPOTTED!");
                } else {
                    spawnBurst(sx, 68.0f, 16, C_GRASS_HI, C_CREAM, 30.0f, 90.0f, true, 2);
                    resolveOutcome(false, _m.eType[_m.step] == 0 ? "JUST A TREE!" : "JUST A BUNNY!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "SLIPPED AWAY!");
            break;
        }

        // -----------------------------------------------------------------
        // 157. MG_Q_ARROW_SYNC
        // -----------------------------------------------------------------
        case MG_Q_ARROW_SYNC: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA >= 6.283185f) _m.valueA -= 6.283185f;
                if (_m.valueA < 0.0f)       _m.valueA += 6.283185f;
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    if (brainAngleDiff(_m.valueA, -1.570796f) <= _m.valueC) {
                        addHitstop(0.07f);
                        addShake(3.0f);
                        spawnBurst(CANVAS_CX, 24.0f, 30, C_GOLD, C_EMERALD, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "TRUE NORTH!");
                    } else {
                        resolveOutcome(false, "LOST WAY!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "NO COURSE!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 158. MG_Q_BRIDGE_GAP
        // -----------------------------------------------------------------
        case MG_Q_BRIDGE_GAP: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (_m.px > 204.0f) { _m.px = 204.0f; _m.pvx = -fabsf(_m.pvx); }
                if (_m.px < 64.0f)  { _m.px = 64.0f;  _m.pvx =  fabsf(_m.pvx); }
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "STUCK HERE!");
            } else if (_m.step == 1) {
                _m.py += 320.0f * (0.9f + 0.1f * _speedMult) * dt;
                if (_m.py >= 74.0f) {
                    _m.py   = 74.0f;
                    _m.step = 2;
                    if (fabsf(_m.px - (float)CANVAS_CX) <= _m.valueA) {
                        _m.px = (float)CANVAS_CX; // snap flush in gap!
                        addHitstop(0.07f);
                        addShake(3.8f);
                        spawnBurst(90.0f, 74.0f, 14, C_GOLD, C_CREAM, 25.0f, 85.0f, true, 2);
                        spawnBurst(178.0f, 74.0f, 14, C_GOLD, C_CREAM, 25.0f, 85.0f, true, 2);
                        resolveOutcome(true, "SAFE BRIDGE!");
                    } else {
                        addShake(3.5f);
                        spawnBurst(_m.px, 78.0f, 18, C_WOOD, C_AMBER, 35.0f, 105.0f, true, 2);
                        resolveOutcome(false, "MISALIGNED!");
                    }
                    return;
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 159. MG_Q_MEMORY_FLASH
        // -----------------------------------------------------------------
        case MG_Q_MEMORY_FLASH: {
            if (!_m.flagA) {
                if (_mgTime >= _m.valueB) {
                    _m.flagA  = true;
                    _m.timerA = 0.0f;
                }
            } else {
                _m.timerA += dt;
                if (_m.timerA >= _m.valueA) {
                    _m.timerA -= _m.valueA;
                    _m.step = (_m.step + 1) % 3;
                }
                if (in.justPressed) {
                    float sx = 58.0f + _m.step * 76.0f;
                    if (_m.step == _m.count) {
                        addHitstop(0.07f);
                        spawnBurst(sx, 66.0f, 30, C_GOLD, C_WHITE, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "SHARP MEMORY!");
                    } else {
                        spawnBurst(sx, 66.0f, 16, C_STONE, C_CRIMSON, 30.0f, 90.0f, true, 2);
                        resolveOutcome(false, "WRONG ONE!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "FORGOT!");
            break;
        }

        // -----------------------------------------------------------------
        // 160. MG_Q_SHADOW_MATCH
        // -----------------------------------------------------------------
        case MG_Q_SHADOW_MATCH: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 3;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                if (_m.step == 2) {
                    addHitstop(0.07f);
                    spawnBurst(CANVAS_CX, 58.0f, 30, C_RED_BRIGHT, C_GOLD, 45.0f, 145.0f, true, 2);
                    resolveOutcome(true, "THAT'S RED!");
                } else {
                    spawnBurst(CANVAS_CX, 58.0f, 18, C_VIOLET, C_STONE, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, (_m.step == 0) ? "THAT'S WOLF!" : "THAT'S CROW!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "CURTAIN CLOSED!");
            break;
        }

        // -----------------------------------------------------------------
        // 161. MG_Q_CLOCK_STRIKE
        // -----------------------------------------------------------------
        case MG_Q_CLOCK_STRIKE: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA >= 6.283185f) _m.valueA -= 6.283185f;
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    if (brainAngleDiff(_m.valueA, -1.570796f) <= _m.valueC) {
                        addHitstop(0.07f);
                        addShake(4.0f);
                        spawnBurst(CANVAS_CX, 22.0f, 32, C_GOLD, C_EMERALD, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "STRUCK 12!!");
                    } else {
                        resolveOutcome(false, "OFF THE HOUR!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "OUT OF TIME!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 162. MG_Q_PAIR_CARD
        // -----------------------------------------------------------------
        case MG_Q_PAIR_CARD: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 3;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                float sx = 54.0f + _m.step * 80.0f;
                if (_m.step == _m.count) {
                    addHitstop(0.07f);
                    spawnBurst(sx, 58.0f, 28, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "ROYAL PICK!");
                } else {
                    spawnBurst(sx, 58.0f, 16, C_CRIMSON, C_CREAM, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "THAT'S A PAIR!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "FOLDED!");
            break;
        }

        // -----------------------------------------------------------------
        // 163. MG_Q_STOP_AT_ZERO
        // -----------------------------------------------------------------
        case MG_Q_STOP_AT_ZERO: {
            int newStep = 3;
            if (_mgTime >= _m.valueB)             newStep = 0;
            else if (_mgTime >= _m.valueA * 2.0f) newStep = 1;
            else if (_mgTime >= _m.valueA)        newStep = 2;

            if (newStep != _m.step) {
                _m.step = newStep;
                if (newStep == 0) {
                    addShake(3.0f);
                    spawnBurst(CANVAS_CX, 54.0f, 18, C_EMERALD, C_GOLD, 35.0f, 115.0f, false, 2);
                } else {
                    spawnBurst(CANVAS_CX, 54.0f, 8, C_GOLD, C_WHITE, 20.0f, 65.0f, false, 1);
                }
            }

            if (_mgTime > 0.18f && in.justPressed) {
                if (_mgTime >= _m.valueB && _mgTime <= _m.valueC) {
                    addHitstop(0.08f);
                    addShake(5.0f);
                    spawnBurst(CANVAS_CX, 54.0f, 36, C_EMERALD, C_GOLD, 50.0f, 165.0f, true, 2);
                    resolveOutcome(true, "ZERO!! BOOM!");
                } else if (_mgTime < _m.valueB) {
                    addShake(4.5f);
                    resolveOutcome(false, "TOO EARLY!");
                } else {
                    resolveOutcome(false, "TOO LATE!");
                }
                return;
            }

            if (_mgTime > _m.valueC) {
                resolveOutcome(false, "TOO SLOW!");
            }
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageBrain(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 152. MG_Q_BIGGER_NUM
        // -----------------------------------------------------------------
        case MG_Q_BIGGER_NUM: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            static const int SX[2] = { 74, 194 };
            for (int i = 0; i < 2; ++i) {
                int cx = SX[i];
                bool sel = (_m.step == i);
                // Sturdy wooden signpost leg
                gfx.fillRect(cx - 5, 76, 10, 20, C_WOOD_DARK);
                gfx.drawRect(cx - 5, 76, 10, 20, C_OUTLINE);
                // Highlight glow frame when selected!
                if (sel) {
                    gfx.fillRoundedRect(cx - 39, 26, 78, 56, C_GOLD);
                }
                // Huge nailed timber sign board
                gfx.fillRoundedRect(cx - 35, 30, 70, 48, C_WOOD);
                gfx.fillRect(cx - 32, 33, 64, 42, rgb565BE(148, 92, 52));
                gfx.drawRect(cx - 35, 30, 70, 48, sel ? C_WHITE : C_WOOD_DARK);
                // Corner nail rivets
                gfx.fillCircle(cx - 30, 35, 2, C_STONE);
                gfx.fillCircle(cx + 30, 35, 2, C_STONE);
                gfx.fillCircle(cx - 30, 73, 2, C_STONE);
                gfx.fillCircle(cx + 30, 73, 2, C_STONE);
                // Huge crisp number!
                char buf[8];
                snprintf(buf, sizeof(buf), "%u", (unsigned)_m.eType[i]);
                uint16_t numCol = sel ? C_WHITE : C_CREAM;
                if (_outcome == Outcome::WON && i == _m.count) numCol = C_EMERALD;
                if (_outcome == Outcome::LOST && sel)          numCol = C_RED_BRIGHT;
                gfx.drawTextOutlinedCentered(cx, 44, buf, numCol, C_OUTLINE, 3);
            }

            // Bouncing golden selector arrow above active sign
            if (_outcome == Outcome::PENDING) {
                int selX = SX[_m.step];
                int abob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 4.0f);
                gfx.fillTriangle(selX, 24 - abob, selX - 9, 12 - abob, selX + 9, 12 - abob, C_GOLD);
                gfx.drawLine(selX - 9, 12 - abob, selX, 24 - abob, C_WHITE, 1);
                gfx.drawLine(selX + 9, 12 - abob, selX, 24 - abob, C_WHITE, 1);
            }

            // Red at crossroads looking toward selected sign!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            gfx.fillEllipseShadow(CANVAS_CX, 96, 12, 3);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, 96, 1, _m.step == 0);
            break;
        }

        // -----------------------------------------------------------------
        // 153. MG_Q_COLOR_MATCH
        // -----------------------------------------------------------------
        case MG_Q_COLOR_MATCH: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            static const uint16_t GEM_COLS[4]  = { C_RED_BRIGHT, C_GOLD, C_CYAN, C_EMERALD };
            static const uint16_t GEM_HI[4]    = { C_PINK, C_CREAM, C_WHITE, C_GRASS_HI };
            static const char*    GEM_NAMES[4] = { "RED", "GOLD", "CYAN", "GREEN" };

            // Top target color swatch banner!
            uint16_t tgtCol = GEM_COLS[_m.count];
            gfx.fillRoundedRect(76, 8, 116, 20, C_NIGHT);
            gfx.drawRect(76, 8, 116, 20, tgtCol);
            gfx.fillRoundedRect(82, 11, 20, 14, tgtCol);
            gfx.drawRect(82, 11, 20, 14, C_WHITE);
            gfx.drawTextOutlined(108, 14, GEM_NAMES[_m.count], tgtCol, C_OUTLINE, 1);

            // Velvet display pedestal
            gfx.fillRoundedRect(102, 82, 64, 14, C_WOOD_DARK);
            gfx.drawRect(102, 82, 64, 14, C_GOLD);

            // Huge faceted center crystal gem!
            uint16_t curCol = GEM_COLS[_m.step];
            uint16_t hiCol  = GEM_HI[_m.step];
            int cx = CANVAS_CX, cy = 58;
            int pulse = (int)(sinf(_mgTime * 10.0f) * 2.0f);
            gfx.fillCircleBlend50(cx, cy, 24 + pulse, curCol);
            // Faceted diamond shape (top crown + bottom pavilion)
            gfx.fillTriangle(cx - 20, cy - 2, cx, cy - 24, cx + 20, cy - 2, curCol);
            gfx.fillTriangle(cx - 20, cy - 2, cx, cy + 22, cx + 20, cy - 2, curCol);
            // Specular highlight facets
            gfx.fillTriangle(cx - 12, cy - 2, cx, cy - 20, cx - 2, cy - 2, hiCol);
            gfx.fillTriangle(cx - 8, cy - 2, cx, cy + 16, cx + 2, cy - 2, hiCol);
            gfx.drawLine(cx - 20, cy - 2, cx, cy - 24, C_WHITE, 2);
            gfx.drawLine(cx + 20, cy - 2, cx, cy - 24, C_OUTLINE, 1);
            gfx.drawLine(cx - 20, cy - 2, cx, cy + 22, C_OUTLINE, 2);
            gfx.drawLine(cx + 20, cy - 2, cx, cy + 22, C_OUTLINE, 2);
            gfx.drawHLine(cx - 20, cy - 2, 40, C_WHITE);
            gfx.drawTextOutlinedCentered(cx, 85, GEM_NAMES[_m.step], curCol, C_OUTLINE, 1);

            // Red & Witch flanking pedestal
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_IDLE, _mgTime * 1.5f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, ANIM_IDLE, _mgTime * 1.5f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 40, 94, 2, false);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, 228, 94, 2, true);
            break;
        }

        // -----------------------------------------------------------------
        // 154. MG_Q_SAFE_CRACK
        // -----------------------------------------------------------------
        case MG_Q_SAFE_CRACK: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Heavy steel vault door plate!
            gfx.fillRoundedRect(46, 10, 176, 88, C_STONE_DK);
            gfx.drawRect(46, 10, 176, 88, C_STONE);
            gfx.drawRect(50, 14, 168, 80, C_OUTLINE);
            // Corner rivets
            gfx.fillCircle(56, 20, 2, C_STONE);
            gfx.fillCircle(212, 20, 2, C_STONE);
            gfx.fillCircle(56, 88, 2, C_STONE);
            gfx.fillCircle(212, 88, 2, C_STONE);

            // 2 Sliding lock bolts on right side of door!
            for (int i = 0; i < 2; ++i) {
                bool unlocked = (i < _m.count);
                int by = 34 + i * 34;
                int bx = unlocked ? 196 : 206;
                gfx.fillRoundedRect(bx, by, 22, 10, unlocked ? C_EMERALD : C_AMBER);
                gfx.drawRect(bx, by, 22, 10, C_OUTLINE);
                gfx.fillCircle(66, by + 5, 5, unlocked ? C_EMERALD : C_NIGHT);
                gfx.drawCircle(66, by + 5, 5, C_GOLD);
            }

            // Big circular brass vault dial at (134, 56)
            int cx = CANVAS_CX, cy = 56, R = 33;
            bool inNotch = (brainAngleDiff(_m.valueA, -1.570796f) <= _m.valueC);
            gfx.fillCircle(cx, cy, R + 3, C_WOOD_DARK);
            gfx.fillCircle(cx, cy, R, rgb565BE(46, 48, 62));
            gfx.drawRingThick(cx, cy, R, 2, inNotch ? C_EMERALD : C_GOLD);

            // Glowing golden top notch wedge around 12 o'clock (-PI/2)!
            for (int s = 0; s < 3; ++s) {
                float a0 = (-1.570796f - _m.valueC) + (2.0f * _m.valueC) * ((float)s / 3.0f);
                float a1 = (-1.570796f - _m.valueC) + (2.0f * _m.valueC) * ((float)(s + 1) / 3.0f);
                gfx.fillTriangle(cx, cy, cx + (int)(cosf(a0) * R), cy + (int)(sinf(a0) * R),
                                 cx + (int)(cosf(a1) * R), cy + (int)(sinf(a1) * R),
                                 inNotch ? C_EMERALD : C_AMBER, true);
            }
            // Fixed golden notch marker triangle at top!
            gfx.fillTriangle(cx, cy - R + 5, cx - 7, cy - R - 7, cx + 7, cy - R - 7,
                             inNotch ? C_EMERALD : C_GOLD);
            gfx.drawLine(cx - 7, cy - R - 7, cx, cy - R + 5, C_WHITE, 1);
            gfx.drawLine(cx + 7, cy - R - 7, cx, cy - R + 5, C_WHITE, 1);

            // Rotating dial ticks & bold pointer!
            for (int k = 0; k < 8; ++k) {
                float a = _m.valueA + (float)k * 0.785398f;
                int x0 = cx + (int)(cosf(a) * 24.0f), y0 = cy + (int)(sinf(a) * 24.0f);
                int x1 = cx + (int)(cosf(a) * 30.0f), y1 = cy + (int)(sinf(a) * 30.0f);
                gfx.drawLine(x0, y0, x1, y1, C_CREAM, 1);
            }
            int px = cx + (int)(cosf(_m.valueA) * (R - 2));
            int py = cy + (int)(sinf(_m.valueA) * (R - 2));
            gfx.drawLine(cx, cy, px, py, C_OUTLINE, 5);
            gfx.drawLine(cx, cy, px, py, inNotch ? C_EMERALD : C_RED_BRIGHT, 3);
            gfx.fillCircle(px, py, 4, inNotch ? C_WHITE : C_GOLD);
            gfx.fillCircle(cx, cy, 8, C_GOLD);
            gfx.drawCircle(cx, cy, 8, C_OUTLINE);

            // Progress badge on left vault panel
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/2", _m.count);
            gfx.fillRoundedRect(54, 48, 26, 14, C_NIGHT);
            gfx.drawRect(54, 48, 26, 14, C_GOLD);
            gfx.drawTextCentered(67, 52, buf, (_m.count > 0) ? C_EMERALD : C_GOLD, 1, false);
            if (_m.actionTimer > 0.0f) {
                gfx.drawTextOutlinedCentered(cx, 92, "CLICK!", C_EMERALD, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 155. MG_Q_MATH_SIGN
        // -----------------------------------------------------------------
        case MG_Q_MATH_SIGN: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // Framed schoolroom green slate chalkboard!
            gfx.fillRoundedRect(24, 14, 220, 78, C_WOOD);
            gfx.fillRect(30, 20, 208, 66, rgb565BE(22, 62, 46));
            gfx.drawRect(30, 20, 208, 66, C_WOOD_DARK);
            // Chalk ledge & chalk stick
            gfx.fillRect(20, 90, 228, 6, C_WOOD_DARK);
            gfx.fillRect(108, 87, 16, 3, C_WHITE);
            gfx.fillRect(130, 86, 14, 4, C_AMBER);

            // Equation text on left side of chalkboard!
            char eqBuf[16];
            snprintf(eqBuf, sizeof(eqBuf), "%u%c%u=",
                     (unsigned)_m.eType[0], _m.flagA ? '-' : '+', (unsigned)_m.eType[1]);
            gfx.drawTextOutlinedCentered(96, 42, eqBuf, C_CREAM, C_OUTLINE, 3);

            // Cycling glowing golden answer box on right!
            uint16_t boxCol = C_GOLD;
            if (_outcome == Outcome::WON)       boxCol = C_EMERALD;
            else if (_outcome == Outcome::LOST) boxCol = C_RED_BRIGHT;
            gfx.fillRoundedRect(162, 28, 62, 44, rgb565BE(14, 38, 30));
            gfx.drawRect(162, 28, 62, 44, boxCol);
            gfx.drawRect(163, 29, 60, 42, boxCol);

            char ansBuf[8];
            snprintf(ansBuf, sizeof(ansBuf), "%u", (unsigned)_m.eType[3 + _m.step]);
            gfx.drawTextOutlinedCentered(193, 40, ansBuf, (_outcome == Outcome::WON) ? C_EMERALD : C_GOLD, C_OUTLINE, 3);

            // 3 tiny slot indicator dots below answer box
            for (int i = 0; i < 3; ++i) {
                int dx = 179 + i * 14;
                gfx.fillCircle(dx, 79, (i == _m.step) ? 3 : 2, (i == _m.step) ? C_GOLD : C_STONE);
            }

            // Grandma teacher smiling at bottom-left!
            uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, ANIM_IDLE, _mgTime * 1.5f);
            gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 24, 98, 1, false);
            break;
        }

        // -----------------------------------------------------------------
        // 156. MG_Q_SPOT_WOLF
        // -----------------------------------------------------------------
        case MG_Q_SPOT_WOLF: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            // Bright golden searchlight cone on active slot!
            int selX = 56 + _m.step * 78;
            gfx.fillTriangle(selX, 4, selX - 34, 94, selX + 34, 94, C_GOLD, true);

            for (int i = 0; i < 3; ++i) {
                int sx = 56 + i * 78;
                bool lit = (i == _m.step) || (_outcome != Outcome::PENDING && i == _m.count);
                uint8_t type = _m.eType[i];
                if (type == 2) {
                    // The Wolf!
                    AnimId wAnim = (_outcome == Outcome::WON) ? ANIM_HIT : (lit ? ANIM_ATTACK : ANIM_IDLE);
                    uint8_t wFr  = GfxCanvas::animFrame(SPR_WOLF, wAnim, _mgTime * 1.8f);
                    gfx.drawSpriteFeet(SPR_WOLF, wFr, sx, 90, 2, true, lit ? TINT_NONE : TINT_SILHOUETTE);
                    if (lit && _outcome == Outcome::PENDING) {
                        gfx.fillRect(sx - 10, 56, 3, 2, C_RED_BRIGHT);
                        gfx.fillRect(sx - 4,  56, 3, 2, C_RED_BRIGHT);
                    }
                } else if (type == 0) {
                    drawPineSilhouette(gfx, sx, 90, lit);
                } else {
                    bool hopped = (_outcome == Outcome::LOST && lit);
                    drawForestBunny(gfx, sx, 90, lit, hopped);
                }
            }

            // Swirling foreground forest mist wisps
            for (int x = -16; x < CANVAS_W + 16; x += 48) {
                int mx = x + ((int)(_mgTime * 22.0f) % 48);
                gfx.fillCircleBlend50(mx, 94, 16, C_TEAL);
            }

            // Searchlight pointer arrow
            if (_outcome == Outcome::PENDING) {
                int abob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 4.0f);
                gfx.fillTriangle(selX, 24 - abob, selX - 8, 12 - abob, selX + 8, 12 - abob, C_GOLD);
                gfx.drawCircle(selX, 66, 28, C_GOLD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 157. MG_Q_ARROW_SYNC
        // -----------------------------------------------------------------
        case MG_Q_ARROW_SYNC: {
            // Starry nocturnal navigator's map backdrop!
            gfx.fillGradientV(0, 106, 12, 18, 46, 20, 38, 72);
            for (int x = 16; x < CANVAS_W; x += 32) gfx.drawVLine(x, 0, 106, rgb565BE(22, 34, 68));
            for (int y = 16; y < 106; y += 26)      gfx.drawHLine(0, y, CANVAS_W, rgb565BE(22, 34, 68));

            int cx = CANVAS_CX, cy = 58, R = 34;
            bool atNorth = (brainAngleDiff(_m.valueA, -1.570796f) <= _m.valueC);

            // Ornate golden compass rose bezel
            gfx.fillCircle(cx, cy, R + 5, C_WOOD_DARK);
            gfx.drawRingThick(cx, cy, R + 4, 2, atNorth ? C_EMERALD : C_GOLD);
            gfx.fillCircle(cx, cy, R, rgb565BE(26, 24, 48));

            // Glowing North target sector wedge around -PI/2!
            for (int s = 0; s < 3; ++s) {
                float a0 = (-1.570796f - _m.valueC) + (2.0f * _m.valueC) * ((float)s / 3.0f);
                float a1 = (-1.570796f - _m.valueC) + (2.0f * _m.valueC) * ((float)(s + 1) / 3.0f);
                gfx.fillTriangle(cx, cy, cx + (int)(cosf(a0) * R), cy + (int)(sinf(a0) * R),
                                 cx + (int)(cosf(a1) * R), cy + (int)(sinf(a1) * R),
                                 atNorth ? C_EMERALD : C_GOLD, true);
            }

            // Decorative 4-point rose star & N/E/S/W letters
            gfx.drawHLine(cx - R + 6, cy, (R - 6) * 2, rgb565BE(74, 86, 124));
            gfx.drawVLine(cx, cy - R + 6, (R - 6) * 2, rgb565BE(74, 86, 124));
            gfx.drawTextOutlinedCentered(cx, 10, "N", atNorth ? C_EMERALD : C_GOLD, C_OUTLINE, 2);
            gfx.drawTextCentered(cx + R + 12, cy - 3, "E", C_CREAM, 1, true);
            gfx.drawTextCentered(cx - R - 12, cy - 3, "W", C_CREAM, 1, true);
            gfx.drawTextCentered(cx, cy + R + 4, "S", C_CREAM, 1, true);

            // Spinning compass arrow (bold red/gold head + silver tail)!
            float ca = cosf(_m.valueA), sa = sinf(_m.valueA);
            float px = -sa, py = ca; // perpendicular unit vector
            int tipX  = cx + (int)(ca * (R - 3)), tipY  = cy + (int)(sa * (R - 3));
            int tailX = cx - (int)(ca * 22.0f),   tailY = cy - (int)(sa * 22.0f);
            int sLx   = cx + (int)(px * 6.0f),    sLy   = cy + (int)(py * 6.0f);
            int sRx   = cx - (int)(px * 6.0f),    sRy   = cy - (int)(py * 6.0f);
            gfx.fillTriangle(tailX, tailY, sLx, sLy, sRx, sRy, C_STONE);
            gfx.fillTriangle(tipX, tipY, sLx, sLy, sRx, sRy, atNorth ? C_EMERALD : C_RED_BRIGHT);
            gfx.drawLine(cx, cy, tipX, tipY, C_WHITE, 1);
            gfx.fillCircle(cx, cy, 5, C_GOLD);
            gfx.drawCircle(cx, cy, 5, C_OUTLINE);
            break;
        }

        // -----------------------------------------------------------------
        // 158. MG_Q_BRIDGE_GAP
        // -----------------------------------------------------------------
        case MG_Q_BRIDGE_GAP: {
            MgScenes::drawBg(gfx, BG_DAWN_CANYON, _mgTime);

            // Deep canyon chasm gap between x = 88 and x = 180!
            gfx.fillRect(88, 74, 92, 32, rgb565BE(18, 12, 30));
            // Left rocky cliff (x = 0..88) & right cliff (x = 180..268)
            gfx.fillRect(0, 74, 88, 32, C_STONE_DK);
            gfx.fillRect(0, 74, 88, 6, C_GRASS);
            gfx.drawHLine(0, 74, 88, C_GRASS_HI);
            gfx.fillRect(180, 74, 88, 32, C_STONE_DK);
            gfx.fillRect(180, 74, 88, 6, C_GRASS);
            gfx.drawHLine(180, 74, 88, C_GRASS_HI);

            // Red waiting on left cliff (or running across on win!)
            int redX = 44;
            if (_outcome == Outcome::WON) {
                redX = 44 + (int)(_outcomeTime * 210.0f);
                if (redX > 224) redX = 224;
            }
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.2f);
            gfx.fillEllipseShadow(redX, 74, 13, 3);
            gfx.drawSpriteFeet(SPR_RED, rFr, redX, 74, 2, false);
            // Goal pie waiting on right cliff!
            MgScenes::drawPie(gfx, 228, 70);

            // Alignment guide rails at cliff ledges!
            bool aligned = fabsf(_m.px - (float)CANVAS_CX) <= _m.valueA;
            uint16_t gCol = aligned ? C_EMERALD : C_GOLD;
            gfx.drawDottedLine(88, 36, 88, 74, gCol, 4);
            gfx.drawDottedLine(180, 36, 180, 74, gCol, 4);
            gfx.fillRect(84, 72, 6, 6, gCol);
            gfx.fillRect(178, 72, 6, 6, gCol);

            // Floating wooden bridge plank (width 92, centered at _m.px, _m.py)!
            int bx = (int)_m.px;
            int by = (int)_m.py;
            int tilt = (_outcome == Outcome::LOST) ? ((_m.px < CANVAS_CX) ? -8 : 8) : 0;
            if (tilt == 0) {
                gfx.fillRoundedRect(bx - 46, by - 5, 92, 11, C_WOOD);
                gfx.fillRect(bx - 44, by - 4, 88, 3, C_AMBER);
                for (int px = bx - 36; px <= bx + 36; px += 12) {
                    gfx.drawVLine(px, by - 5, 11, C_WOOD_DARK);
                }
                gfx.drawRect(bx - 46, by - 5, 92, 11, aligned ? C_EMERALD : C_OUTLINE);
            } else {
                gfx.drawLine(bx - 44, by - tilt, bx + 44, by + tilt, C_WOOD, 9);
                gfx.drawLine(bx - 44, by - tilt, bx + 44, by + tilt, C_AMBER, 3);
            }
            if (aligned && _m.step == 0) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 24, "DROP!", C_EMERALD, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 159. MG_Q_MEMORY_FLASH
        // -----------------------------------------------------------------
        case MG_Q_MEMORY_FLASH: {
            drawNightForestBg(gfx, 0.0f, C_AMBER);

            // Sturdy timber crossbar holding 3 lanterns
            gfx.fillRect(20, 14, 228, 6, C_WOOD);
            gfx.drawRect(20, 14, 228, 6, C_WOOD_DARK);

            for (int i = 0; i < 3; ++i) {
                int lx = 58 + i * 76;
                bool lit = false;
                if (!_m.flagA) {
                    // Flash phase: target lantern shines blazing gold!
                    lit = (i == _m.count);
                } else if (_outcome != Outcome::PENDING) {
                    // Reveal correct lantern on outcome!
                    lit = (i == _m.count);
                }
                bool sel = (_m.flagA && i == _m.step);
                drawLantern(gfx, lx, 64, lit, sel);
            }

            if (!_m.flagA) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 90, "WATCH CLOSELY!", C_GOLD, C_OUTLINE, 1);
            } else if (_outcome == Outcome::PENDING) {
                int selX = 58 + _m.step * 76;
                int abob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 4.0f);
                gfx.fillTriangle(selX, 88 + abob, selX - 8, 98 + abob, selX + 8, 98 + abob, C_CYAN);
                gfx.drawRect(selX - 18, 42, 36, 44, C_CYAN);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 160. MG_Q_SHADOW_MATCH
        // -----------------------------------------------------------------
        case MG_Q_SHADOW_MATCH: {
            // Crimson velvet shadow-puppet theater!
            gfx.fillGradientV(0, 106, 62, 10, 26, 22, 6, 18);
            for (int x = 0; x < 42; x += 10) {
                gfx.fillRect(x, 0, 5, 106, rgb565BE(108, 16, 36));
                gfx.fillRect(CANVAS_W - 5 - x, 0, 5, 106, rgb565BE(108, 16, 36));
            }
            gfx.drawVLine(42, 0, 106, C_GOLD);
            gfx.drawVLine(CANVAS_W - 43, 0, 106, C_GOLD);

            // Backlit golden shadow-puppet screen disc in center!
            int cx = CANVAS_CX, cy = 56;
            gfx.fillCircle(cx, cy, 40, C_WOOD_DARK);
            gfx.drawRingThick(cx, cy, 39, 2, C_GOLD);
            gfx.fillCircle(cx, cy, 36, C_CREAM);
            gfx.fillCircleBlend50(cx, cy, 30, C_GOLD);

            // Subtle rotating theater spotlight spokes behind silhouette
            for (int k = 0; k < 6; ++k) {
                float a = _mgTime * 1.8f + (float)k * 1.0472f;
                int x1 = cx + (int)(cosf(a) * 34.0f);
                int y1 = cy + (int)(sinf(a) * 34.0f);
                gfx.drawLine(cx, cy, x1, y1, C_AMBER, 1);
            }

            // Mystery silhouette cycling Wolf / Crow / RED!
            static const SpriteId SHAD_SPR[3] = { SPR_WOLF, SPR_CROW, SPR_RED };
            SpriteId curSpr = SHAD_SPR[_m.step % 3];
            SpriteTint tint = (_outcome == Outcome::PENDING) ? TINT_SILHOUETTE : TINT_NONE;
            AnimId anim     = (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE;
            uint8_t fr      = GfxCanvas::animFrame(curSpr, anim, _mgTime * 1.8f);
            int bob         = (int)(sinf(_mgTime * 7.0f) * 2.0f);
            gfx.drawSpriteFeet(curSpr, fr, cx, 84 + bob, 2, _m.step == 0, tint);

            // Side hint badges: tiny Red emblem!
            gfx.fillRoundedRect(4, 34, 34, 38, C_NIGHT);
            gfx.drawRect(4, 34, 34, 38, C_GOLD);
            gfx.drawSpriteFeet(SPR_RED, 0, 21, 64, 1, false);
            gfx.drawTextCentered(21, 64, "RED", C_GOLD, 1, false);
            break;
        }

        // -----------------------------------------------------------------
        // 161. MG_Q_CLOCK_STRIKE
        // -----------------------------------------------------------------
        case MG_Q_CLOCK_STRIKE: {
            MgScenes::drawBg(gfx, BG_CHAPEL_GLASS, _mgTime);

            int cx = CANVAS_CX, cy = 56, R = 37;
            bool atTwelve = (brainAngleDiff(_m.valueA, -1.570796f) <= _m.valueC);

            // Twin brass alarm bells at top shoulders (jiggle when at 12!)
            int jig = (atTwelve && (((int)(_mgTime * 28.0f)) & 1) == 0) ? 2 : 0;
            gfx.fillCircle(cx - 28, 22 - jig, 10, C_GOLD);
            gfx.drawCircle(cx - 28, 22 - jig, 10, C_OUTLINE);
            gfx.fillCircle(cx + 28, 22 + jig, 10, C_GOLD);
            gfx.drawCircle(cx + 28, 22 + jig, 10, C_OUTLINE);

            // Polished brass clock bezel & crisp ivory face
            gfx.fillCircle(cx, cy, R + 4, C_AMBER);
            gfx.drawRingThick(cx, cy, R + 3, 2, atTwelve ? C_EMERALD : C_GOLD);
            gfx.fillCircle(cx, cy, R, C_CREAM);

            // Glowing 12-o'clock sweet wedge!
            for (int s = 0; s < 3; ++s) {
                float a0 = (-1.570796f - _m.valueC) + (2.0f * _m.valueC) * ((float)s / 3.0f);
                float a1 = (-1.570796f - _m.valueC) + (2.0f * _m.valueC) * ((float)(s + 1) / 3.0f);
                gfx.fillTriangle(cx, cy, cx + (int)(cosf(a0) * R), cy + (int)(sinf(a0) * R),
                                 cx + (int)(cosf(a1) * R), cy + (int)(sinf(a1) * R),
                                 atTwelve ? C_EMERALD : C_GOLD, true);
            }

            // 12 Hour ticks + crisp 12, 3, 6, 9 numerals
            for (int h = 0; h < 12; ++h) {
                float a = (float)h * (6.283185f / 12.0f);
                int x0 = cx + (int)(cosf(a) * 30.0f), y0 = cy + (int)(sinf(a) * 30.0f);
                int x1 = cx + (int)(cosf(a) * 35.0f), y1 = cy + (int)(sinf(a) * 35.0f);
                gfx.drawLine(x0, y0, x1, y1, C_OUTLINE, (h % 3 == 0) ? 2 : 1);
            }
            gfx.drawTextOutlinedCentered(cx, cy - 29, "12", atTwelve ? C_EMERALD : C_CRIMSON, C_OUTLINE, 1);
            gfx.drawTextCentered(cx + 24, cy - 3, "3", C_OUTLINE, 1, false);
            gfx.drawTextCentered(cx,      cy + 21, "6", C_OUTLINE, 1, false);
            gfx.drawTextCentered(cx - 24, cy - 3, "9", C_OUTLINE, 1, false);

            // Decorative short hour hand pointing at 12
            gfx.drawLine(cx, cy, cx, cy - 16, C_STONE_DK, 3);
            // Fast sweeping minute hand!
            int hx = cx + (int)(cosf(_m.valueA) * 31.0f);
            int hy = cy + (int)(sinf(_m.valueA) * 31.0f);
            gfx.drawLine(cx, cy, hx, hy, C_OUTLINE, 4);
            gfx.drawLine(cx, cy, hx, hy, atTwelve ? C_EMERALD : C_CRIMSON, 2);
            gfx.fillCircle(hx, hy, 3, atTwelve ? C_EMERALD : C_RED_BRIGHT);
            gfx.fillCircle(cx, cy, 5, C_GOLD);
            gfx.drawCircle(cx, cy, 5, C_OUTLINE);
            break;
        }

        // -----------------------------------------------------------------
        // 162. MG_Q_PAIR_CARD
        // -----------------------------------------------------------------
        case MG_Q_PAIR_CARD: {
            // Royal emerald velvet card tabletop!
            gfx.fillGradientV(0, 106, 16, 76, 48, 10, 48, 32);
            gfx.drawRect(4, 4, CANVAS_W - 8, 98, C_GOLD);
            gfx.drawRect(7, 7, CANVAS_W - 14, 92, C_AMBER);

            for (int i = 0; i < 3; ++i) {
                int cx = 54 + i * 80;
                bool sel    = (i == _m.step);
                bool unique = (i == _m.count);
                int lift = sel ? 6 : 0;
                if (_outcome == Outcome::WON && unique) lift = 10;
                int cy = 58 - lift;

                // Card drop shadow
                gfx.fillRoundedRect(cx - 24, cy - 28 + 4, 52, 64, rgb565BE(8, 28, 18));
                // Glowing cursor border around active card!
                if (sel) {
                    gfx.fillRoundedRect(cx - 30, cy - 34, 60, 68, C_GOLD);
                }
                // Ivory playing card body
                gfx.fillRoundedRect(cx - 26, cy - 30, 52, 60, C_CREAM);
                gfx.drawRect(cx - 26, cy - 30, 52, 60, sel ? C_WHITE : C_OUTLINE);
                gfx.drawRect(cx - 22, cy - 26, 44, 52, unique ? C_AMBER : C_STONE);

                // Central hand-drawn emblem!
                if (!_m.flagA) {
                    // 2 Matching Apples + 1 Unique Crown!
                    if (unique) {
                        drawCardCrown(gfx, cx, cy);
                    } else {
                        MgScenes::drawApple(gfx, cx, cy + 2, 11);
                    }
                } else {
                    // 2 Matching Hearts + 1 Unique Star!
                    if (unique) {
                        drawCardStar(gfx, cx, cy);
                    } else {
                        drawCardBigHeart(gfx, cx, cy);
                    }
                }
            }

            // Bouncing selector pointer above active card
            if (_outcome == Outcome::PENDING) {
                int selX = 54 + _m.step * 80;
                int abob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 3.0f);
                gfx.fillTriangle(selX, 18 - abob, selX - 8, 9 - abob, selX + 8, 9 - abob, C_GOLD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 163. MG_Q_STOP_AT_ZERO
        // -----------------------------------------------------------------
        case MG_Q_STOP_AT_ZERO: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            bool isZero = (_m.step == 0);
            // Giant countdown marquee display cabinet!
            gfx.fillRoundedRect(74, 14, 120, 78, C_NIGHT);
            uint16_t rimCol = isZero ? C_EMERALD : ((_m.step == 1) ? C_RED_BRIGHT : C_GOLD);
            gfx.drawRect(74, 14, 120, 78, rimCol);
            gfx.drawRect(76, 16, 116, 74, C_WHITE);

            // Blinking studio marquee bulbs around cabinet border!
            for (int i = 0; i < 10; ++i) {
                bool on = (((int)(_mgTime * 12.0f) + i) & 1) == 0;
                uint16_t bCol = isZero ? (on ? C_WHITE : C_EMERALD) : (on ? C_GOLD : C_AMBER);
                gfx.fillCircle(80 + i * 12, 14, 2, bCol);
                gfx.fillCircle(80 + i * 12, 91, 2, bCol);
            }

            // Giant bold flashing countdown numeral!
            char numBuf[4];
            if (isZero) snprintf(numBuf, sizeof(numBuf), "0!");
            else        snprintf(numBuf, sizeof(numBuf), "%d", _m.step);

            uint16_t numCol = C_CYAN;
            if (_m.step == 2)      numCol = C_GOLD;
            else if (_m.step == 1) numCol = C_ORANGE;
            else if (isZero)       numCol = C_EMERALD;

            int pop = (int)(fabsf(sinf(_mgTime * 16.0f)) * (isZero ? 4.0f : 1.0f));
            if (isZero) {
                gfx.fillCircleBlend50(CANVAS_CX, 52, 34, C_EMERALD);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 30 - pop, numBuf, C_WHITE, C_EMERALD, 4);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 72, "TAP NOW!!", C_GOLD, C_OUTLINE, 1);
            } else {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 32 - pop, numBuf, numCol, C_OUTLINE, 4);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 74, "WAIT...", C_CREAM, C_OUTLINE, 1);
            }

            // Red coiled to dash on left, shiny red button on right!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, isZero ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.0f);
            gfx.fillEllipseShadow(36, 94, 15, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, 36, 94, 2, false);
            MgScenes::drawBigRedButton(gfx, 232, 74, _btnDownVisual);
            break;
        }

        default: break;
    }
}
