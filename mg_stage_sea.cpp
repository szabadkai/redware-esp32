#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//  STAGE 15: SKY, SEA & VOYAGE (IDs 164..175 — 12 Microgames!)
// =========================================================================

static constexpr float SEA_PI = 3.14159265f;

// Helper: draw a lush floating pixel cloud with sunlit highlights
static void drawFluffyCloud(GfxCanvas& gfx, int x0, int x1, int topY, bool golden) {
    int cx = (x0 + x1) / 2;
    int w  = x1 - x0;
    uint16_t mainCol = golden ? C_CREAM : C_WHITE;
    uint16_t rimCol  = golden ? C_GOLD  : rgb565BE(176, 214, 248);
    uint16_t botCol  = golden ? C_AMBER : rgb565BE(132, 182, 232);

    gfx.fillRoundedRect(x0 + 2, topY + 6, w - 4, 10, botCol);
    gfx.fillRoundedRect(x0, topY + 2, w, 10, mainCol);
    gfx.fillCircle(x0 + 10, topY + 4, 8, mainCol);
    gfx.fillCircle(cx,      topY,     10, mainCol);
    gfx.fillCircle(x1 - 10, topY + 4, 8, mainCol);
    gfx.drawHLine(x0 + 4, topY + 12, w - 8, rimCol);
    if (golden) {
        gfx.drawCircle(cx, topY, 10, C_GOLD);
    }
}

// Helper: draw a shimmering royal golden crown
static void drawSeaCrown(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillRect(cx - 10, cy - 1, 20, 7, C_GOLD);
    gfx.fillTriangle(cx - 10, cy - 1, cx - 11, cy - 9, cx - 4, cy - 1, C_GOLD);
    gfx.fillTriangle(cx - 4,  cy - 1, cx,      cy - 12, cx + 4, cy - 1, C_GOLD);
    gfx.fillTriangle(cx + 4,  cy - 1, cx + 11, cy - 9, cx + 10, cy - 1, C_GOLD);
    gfx.drawRect(cx - 10, cy - 1, 20, 7, C_AMBER);
    gfx.fillCircle(cx,     cy + 2, 2, C_CRIMSON);
    gfx.fillCircle(cx - 6, cy + 2, 1, C_CYAN);
    gfx.fillCircle(cx + 6, cy + 2, 1, C_EMERALD);
    gfx.putPixel(cx,      cy - 12, C_WHITE);
    gfx.putPixel(cx - 11, cy - 9,  C_WHITE);
    gfx.putPixel(cx + 11, cy - 9,  C_WHITE);
}

// Helper: draw wooden boat hull centered at (bx, waterY)
static void drawWoodBoat(GfxCanvas& gfx, int bx, int wy, bool faceLeft) {
    gfx.fillRoundedRect(bx - 17, wy - 4, 34, 8, C_WOOD);
    gfx.fillTriangle(bx - 17, wy - 4, bx - 22, wy - 4, bx - 14, wy + 4, C_WOOD_DARK);
    gfx.fillTriangle(bx + 17, wy - 4, bx + 22, wy - 4, bx + 14, wy + 4, C_WOOD_DARK);
    gfx.drawHLine(bx - 19, wy - 4, 38, C_AMBER);
    gfx.drawHLine(bx - 15, wy,     30, C_WOOD_DARK);
    // Tiny bow pennant
    int bowX = faceLeft ? (bx - 18) : (bx + 18);
    int dir  = faceLeft ? 1 : -1;
    gfx.drawVLine(bowX, wy - 14, 10, C_CREAM);
    gfx.fillTriangle(bowX, wy - 14, bowX + dir * 7, wy - 12, bowX, wy - 10, C_RED_BRIGHT);
}

bool RedWareGame::initStageSea() {
    switch (_curMg) {
        // 164. MG_V_ROW_BOAT
        case MG_V_ROW_BOAT: {
            _cmdText       = "ROW FAST!";
            _hintText      = "MASH TO REACH DOCK!";
            _mgDuration    = 4.3f / (0.72f + 0.28f * _speedMult);
            _m.px          = 52.0f;
            _m.pvx         = 0.0f;
            _m.ex[0]       = -10.0f; // Snapping river croc X
            _m.evx[0]      = (36.0f + _diffLevel * 6.5f) * (0.76f + 0.24f * _speedMult);
            _m.targetCount = 7 + (_diffLevel - 1) * 2; // 7, 9, 11 taps
            _m.count       = 0;
            _m.actionTimer = 0.0f;
            return true;
        }
        // 165. MG_V_ANCHOR_DROP
        case MG_V_ANCHOR_DROP: {
            _cmdText    = "DROP ANCHOR!";
            _hintText   = "TAP ABOVE TREASURE!";
            _mgDuration = 4.3f / _speedMult;
            bool left   = (esp_random() & 1u) == 0u;
            _m.px       = left ? 30.0f : 238.0f;
            float spd   = (114.0f + _diffLevel * 20.0f) * _speedMult;
            _m.pvx      = left ? spd : -spd;
            _m.ex[0]    = randf(80.0f, 188.0f); // Sunken treasure chest X
            _m.ey[0]    = 89.0f;
            _m.step     = 0;                    // 0=gliding, 1=dropping anchor
            _m.ex[1]    = _m.px;
            _m.ey[1]    = 44.0f;
            _m.valueA   = 20.0f - (_diffLevel - 1) * 2.5f; // chest hit half-width
            _m.flagA    = false;                // chest popped open
            return true;
        }
        // 166. MG_V_WAVE_SURF
        case MG_V_WAVE_SURF: {
            _cmdText    = "SURF WAVE!";
            _hintText   = "HOLD=HIGH  LET GO=LOW";
            _mgDuration = (3.85f - (_diffLevel - 1) * 0.22f) / _speedMult;
            _m.px       = 68.0f;
            _m.py       = 58.0f;
            _m.pvy      = 0.0f;
            float spd   = (96.0f + _diffLevel * 12.0f) * _speedMult;
            bool firstHi = (esp_random() & 1u) == 0u;
            _m.ex[0]    = 248.0f;
            _m.ey[0]    = firstHi ? 42.0f : 77.0f;
            _m.evx[0]   = -spd;
            _m.ex[1]    = 248.0f + 138.0f;
            _m.ey[1]    = firstHi ? 77.0f : 42.0f;
            _m.evx[1]   = -spd;
            _m.count    = 2;
            return true;
        }
        // 167. MG_V_WHALE_SPOUT
        case MG_V_WHALE_SPOUT: {
            _cmdText    = "RIDE SPOUT!";
            _hintText   = "HOLD TO REACH CROWN!";
            _mgDuration = 4.2f / _speedMult;
            _m.px       = (float)CANVAS_CX;
            _m.py       = 70.0f;
            _m.pvy      = 0.0f;
            _m.count    = (_diffLevel == 3) ? 2 : 1; // Patrol crows at mid-air
            float cSpd  = (102.0f + (_diffLevel - 1) * 16.0f) * _speedMult;
            bool dirR   = (esp_random() & 1u) == 0u;
            _m.ex[0]    = dirR ? 86.0f : 182.0f;
            _m.ey[0]    = 48.0f;
            _m.evx[0]   = dirR ? cSpd : -cSpd;
            _m.ex[1]    = _m.ex[0] + (dirR ? -148.0f : 148.0f);
            _m.ey[1]    = 48.0f;
            _m.evx[1]   = _m.evx[0];
            _m.flagA    = false; // Crown grabbed
            return true;
        }
        // 168. MG_V_CLOUD_HOP
        case MG_V_CLOUD_HOP: {
            _cmdText    = "CLOUD HOP!";
            _hintText   = "TAP TO LEAP CLOUDS!";
            _mgDuration = 4.4f / _speedMult;
            _m.px       = 24.0f;
            _m.py       = 78.0f;
            _m.pvx      = 76.0f + _diffLevel * 6.0f; // simulated with dtSim = dt * _speedMult
            _m.pvy      = 0.0f;
            _m.onGround = true;
            float sh    = (_diffLevel - 1) * 4.0f;
            // Cloud bounds: [ex[i], ey[i]] = [x0, x1]
            _m.ex[0] = 14.0f;             _m.ey[0] = 76.0f - sh * 0.5f; // Cloud 1 (y=78)
            _m.ex[1] = 106.0f + sh * 0.5f; _m.ey[1] = 160.0f - sh * 0.5f; // Cloud 2 (y=66)
            _m.ex[2] = 190.0f + sh * 0.5f; _m.ey[2] = 256.0f;             // Cloud 3 Rainbow (y=54)
            _m.timerA = 0.0f; // Coyote time
            _m.timerB = 0.0f; // Jump input buffer
            return true;
        }
        // 169. MG_V_KITE_FLY
        case MG_V_KITE_FLY: {
            _cmdText    = "FLY KITE!";
            _hintText   = "HOLD OVER PINE TREES!";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 96.0f;
            _m.py       = 64.0f;
            _m.pvy      = 0.0f;
            float spd   = (102.0f + _diffLevel * 12.0f) * _speedMult;
            _m.ex[0]    = 228.0f;
            _m.ey[0]    = 46.0f - (_diffLevel - 1) * 3.0f; // Tree 1 apex Y
            _m.evx[0]   = -spd;
            _m.ex[1]    = 364.0f;
            _m.ey[1]    = 42.0f - (_diffLevel - 1) * 3.0f; // Tree 2 apex Y
            _m.evx[1]   = -spd;
            _m.count    = 2;
            return true;
        }
        // 170. MG_V_BALLOON_RISE
        case MG_V_BALLOON_RISE: {
            _cmdText    = "RISE OVER!";
            _hintText   = "HOLD BURNER OVER PEAK!";
            _mgDuration = 4.5f / _speedMult;
            _m.px       = 28.0f;
            _m.py       = 78.0f;
            _m.pvx      = (68.0f + _diffLevel * 6.0f) * _speedMult;
            _m.pvy      = 0.0f;
            _m.ex[0]    = 166.0f;                          // Mountain summit X
            _m.ey[0]    = 44.0f - (_diffLevel - 1) * 4.0f; // Summit apex Y (44, 40, 36)
            _m.valueA   = 1.0f;                            // Propane fuel 0..1
            _m.valueB   = 0.54f + (_diffLevel - 1) * 0.10f; // Fuel burn rate/s
            return true;
        }
        // 171. MG_V_CRAB_PINCH
        case MG_V_CRAB_PINCH: {
            _cmdText    = "SNATCH PEARL!";
            _hintText   = "TAP WHEN CLAWS OPEN!";
            _mgDuration = 4.3f / _speedMult;
            _m.step     = 0; // 0=SHUT (danger), 1=WIDE OPEN (grab!)
            _m.timerA   = randf(0.45f, 0.85f) / _speedMult;
            _m.valueA   = 0.0f; // Smooth visual claw open 0..1
            _m.flagA    = false; // Pearl snatched
            return true;
        }
        // 172. MG_V_BOTTLE_CATCH
        case MG_V_BOTTLE_CATCH: {
            _cmdText    = "SCOOP BOTTLE!";
            _hintText   = "TAP INSIDE NET RING!";
            _mgDuration = 4.3f / _speedMult;
            _m.ex[0]    = 264.0f; // Bottle X
            _m.ey[0]    = 74.0f;
            _m.evx[0]   = -(116.0f + _diffLevel * 22.0f) * _speedMult;
            _m.ex[1]    = 158.0f; // Scoop net center X
            _m.ey[1]    = 74.0f;
            _m.valueA   = 19.0f - (_diffLevel - 1) * 2.5f; // Net radius
            _m.flagA    = false;
            _m.actionTimer = 0.0f;
            return true;
        }
        // 173. MG_V_LIGHTHOUSE
        case MG_V_LIGHTHOUSE: {
            _cmdText    = "LIGHT SHIP!";
            _hintText   = "TAP WHEN BEAM HITS SHIP!";
            _mgDuration = 4.3f / _speedMult;
            _m.ex[0]    = randf(156.0f, 224.0f); // Ship X
            _m.ey[0]    = randf(68.0f, 84.0f);   // Ship Y
            _m.evx[0]   = -10.0f * _speedMult;
            bool topSt  = (esp_random() & 1u) == 0u;
            _m.valueA   = topSt ? -0.32f : 0.92f; // Beam angle rad
            float spd   = (1.48f + _diffLevel * 0.28f) * _speedMult;
            _m.valueB   = topSt ? spd : -spd;
            _m.valueC   = 0.165f - (_diffLevel - 1) * 0.024f; // Beam half-angle tol
            _m.flagA    = false; // Illuminated win
            return true;
        }
        // 174. MG_V_WATERFALL
        case MG_V_WATERFALL: {
            _cmdText       = "PADDLE LEFT!";
            _hintText      = "MASH BACK TO DOCK!";
            _mgDuration    = 4.3f / (0.72f + 0.28f * _speedMult);
            _m.px          = 148.0f;
            _m.pvx         = 0.0f;
            _m.valueA      = (34.0f + _diffLevel * 6.0f) * (0.76f + 0.24f * _speedMult); // Current pull right
            _m.actionTimer = 0.0f;
            return true;
        }
        // 175. MG_V_RAINBOW_LEAP
        case MG_V_RAINBOW_LEAP: {
            _cmdText    = "LEAP GOLD!";
            _hintText   = "HOLD CHARGE -> RELEASE!";
            _mgDuration = 4.5f / _speedMult;
            _m.px       = 38.0f;
            _m.py       = 86.0f;
            _m.step     = 0;     // 0=charging, 1=leaping
            _m.valueA   = 0.0f;  // Charge power 0..1
            _m.valueB   = (0.96f + _diffLevel * 0.12f) * _speedMult; // Charge rate
            float halfW = 0.145f - (_diffLevel - 1) * 0.022f;        // 0.145, 0.123, 0.101
            _m.valueC   = 0.68f - halfW; // Sweet min
            _m.valueD   = 0.68f + halfW; // Sweet max
            _m.flagA    = false;         // Has started charging
            _m.timerA   = 0.0f;          // Flight progress 0..1
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateStageSea(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 164. MG_V_ROW_BOAT
        // -----------------------------------------------------------------
        case MG_V_ROW_BOAT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.count++;
                float impulse = (182.0f / (float)_m.targetCount) * 4.4f;
                _m.pvx = clampf(_m.pvx + impulse, 0.0f, 260.0f);
                _m.actionTimer = 0.18f;
                addShake(1.2f);
                spawnBurst(_m.px - 10.0f, 76.0f, 6, C_CYAN, C_WHITE, 20.0f, 62.0f, true, 1);
            }

            float drag = clampf(4.4f * dt, 0.0f, 0.9f);
            _m.pvx -= _m.pvx * drag;
            float driftLeft = 8.0f + _diffLevel * 2.5f;
            _m.px += (_m.pvx - driftLeft) * dt;
            if (_m.px < 26.0f) _m.px = 26.0f;

            // Snapping croc swims right
            _m.ex[0] += _m.evx[0] * dt;
            if (_m.ex[0] + 18.0f >= _m.px - 15.0f) {
                spawnBurst(_m.px - 10.0f, 74.0f, 26, C_EMERALD, C_CRIMSON, 40.0f, 130.0f, true, 2);
                resolveOutcome(false, "CROC BITE!!");
                return;
            }
            if (_m.px >= 208.0f) {
                _m.px = 210.0f;
                addHitstop(0.06f);
                spawnBurst(222.0f, 68.0f, 28, C_GOLD, C_CYAN, 45.0f, 130.0f, true, 2);
                resolveOutcome(true, "SAFE DOCK!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // -----------------------------------------------------------------
        // 165. MG_V_ANCHOR_DROP
        // -----------------------------------------------------------------
        case MG_V_ANCHOR_DROP: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (_m.px < 26.0f)  { _m.px = 26.0f;  _m.pvx =  fabsf(_m.pvx); }
                if (_m.px > 242.0f) { _m.px = 242.0f; _m.pvx = -fabsf(_m.pvx); }
                _m.ex[1] = _m.px;
                _m.ey[1] = 44.0f;

                if (_mgTime > 0.16f && in.justPressed) {
                    _m.step  = 1;
                    _m.ex[1] = _m.px;
                    _m.ey[1] = 46.0f;
                    addShake(2.0f);
                    spawnBurst(_m.px, 44.0f, 12, C_CYAN, C_WHITE, 25.0f, 75.0f, true, 1);
                }
            } else if (_m.step == 1) {
                _m.px    += _m.pvx * 0.15f * dt;
                _m.ey[1] += 285.0f * _speedMult * dt;
                if ((esp_random() % 3u) == 0u) {
                    spawnBurst(_m.ex[1], _m.ey[1] - 4.0f, 1, C_CYAN, C_WHITE, 8.0f, 24.0f, false, 1);
                }
                if (_m.ey[1] >= 86.0f) {
                    _m.ey[1] = 86.0f;
                    if (fabsf(_m.ex[1] - _m.ex[0]) <= _m.valueA) {
                        _m.flagA = true;
                        addHitstop(0.07f);
                        addShake(4.0f);
                        spawnBurst(_m.ex[0], 84.0f, 36, C_GOLD, C_AMBER, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "TREASURE!!");
                    } else {
                        addShake(3.0f);
                        spawnBurst(_m.ex[1], 90.0f, 16, C_DIRT_TOP, C_CYAN, 25.0f, 80.0f, true, 2);
                        resolveOutcome(false, "MISSED CHEST!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "NO DROP!");
            break;
        }

        // -----------------------------------------------------------------
        // 166. MG_V_WAVE_SURF
        // -----------------------------------------------------------------
        case MG_V_WAVE_SURF: {
            float targetVy = in.down ? (-132.0f * _speedMult) : (122.0f * _speedMult);
            _m.pvy += (targetVy - _m.pvy) * clampf(14.0f * dt, 0.0f, 1.0f);
            _m.py   = clampf(_m.py + _m.pvy * dt, 34.0f, 82.0f);

            if ((esp_random() % 3u) == 0u) {
                spawnBurst(_m.px - 10.0f, _m.py + 4.0f, 1, C_WHITE, C_CYAN, 15.0f, 40.0f, false, 1);
            }

            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i] += _m.evx[i] * dt;
                float logY = _m.ey[i] + sinf(_mgTime * 6.0f + (float)i * 2.1f) * 3.0f;
                if (fabsf(_m.ex[i] - _m.px) < 15.0f && fabsf(logY - _m.py) < 11.5f) {
                    spawnBurst(_m.px, _m.py, 28, C_CYAN, C_WHITE, 45.0f, 140.0f, true, 2);
                    resolveOutcome(false, "WIPEOUT!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                addHitstop(0.05f);
                spawnBurst(_m.px, _m.py, 26, C_GOLD, C_CYAN, 40.0f, 130.0f, true, 2);
                resolveOutcome(true, "RADICAL!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 167. MG_V_WHALE_SPOUT
        // -----------------------------------------------------------------
        case MG_V_WHALE_SPOUT: {
            float acc = in.down ? (-280.0f * _speedMult) : (235.0f * _speedMult);
            _m.pvy += acc * dt;
            _m.pvy  = clampf(_m.pvy, -96.0f * _speedMult, 88.0f * _speedMult);
            _m.py  += _m.pvy * dt;
            if (_m.py > 70.0f) { _m.py = 70.0f; if (_m.pvy > 0.0f) _m.pvy = 0.0f; }
            if (_m.py < 20.0f) { _m.py = 20.0f; }

            if (in.down && (esp_random() % 2u) == 0u) {
                spawnBurst(_m.px, _m.py + 2.0f, 2, C_CYAN, C_WHITE, 18.0f, 55.0f, true, 1);
            }

            // Patrol crows sweeping across mid-height
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i] += _m.evx[i] * dt;
                if (_m.evx[i] > 0.0f && _m.ex[i] > 286.0f) _m.ex[i] -= 304.0f;
                if (_m.evx[i] < 0.0f && _m.ex[i] < -18.0f) _m.ex[i] += 304.0f;

                float cy = _m.ey[i] + sinf(_mgTime * 8.0f + (float)i) * 2.5f;
                if (fabsf(_m.ex[i] - _m.px) < 13.5f && fabsf(cy - (_m.py - 8.0f)) < 10.0f) {
                    spawnBurst(_m.px, _m.py - 8.0f, 22, C_CRIMSON, C_WHITE, 40.0f, 125.0f, true, 2);
                    resolveOutcome(false, "PECKED!!");
                    return;
                }
            }

            if (_m.py <= 34.0f) {
                _m.flagA = true;
                addHitstop(0.07f);
                spawnBurst((float)CANVAS_CX, 22.0f, 34, C_GOLD, C_CYAN, 50.0f, 150.0f, true, 2);
                resolveOutcome(true, "CROWNED!!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO LOW!");
            break;
        }

        // -----------------------------------------------------------------
        // 168. MG_V_CLOUD_HOP
        // -----------------------------------------------------------------
        case MG_V_CLOUD_HOP: {
            float dtSim = dt * _speedMult;
            static const float CLOUD_Y[3] = { 78.0f, 66.0f, 54.0f };

            if (in.justPressed && _mgTime > 0.12f) _m.timerB = 0.12f; // jump buffer
            if (_m.timerB > 0.0f) _m.timerB -= dt;

            if (_m.onGround) _m.timerA = 0.0f;
            else             _m.timerA += dt;

            if (_m.timerB > 0.0f && (_m.onGround || _m.timerA < 0.09f)) {
                _m.onGround = false;
                _m.pvy      = -225.0f;
                _m.timerB   = 0.0f;
                _m.timerA   = 1.0f;
                spawnBurst(_m.px, _m.py, 10, C_WHITE, C_CYAN, 20.0f, 68.0f, true, 1);
            }

            float prevY = _m.py;
            _m.px += _m.pvx * dtSim;

            if (!_m.onGround) {
                _m.pvy += 620.0f * dtSim;
                _m.py  += _m.pvy * dtSim;
                if (_m.pvy >= 0.0f) {
                    for (int c = 0; c < 3; ++c) {
                        if (_m.px >= _m.ex[c] - 3.0f && _m.px <= _m.ey[c] + 3.0f &&
                            prevY <= CLOUD_Y[c] + 4.0f && _m.py >= CLOUD_Y[c]) {
                            _m.py       = CLOUD_Y[c];
                            _m.pvy      = 0.0f;
                            _m.onGround = true;
                            spawnBurst(_m.px, _m.py, 8, C_WHITE, (c == 2) ? C_GOLD : C_SKY, 18.0f, 60.0f, true, 1);
                            if (c == 2) {
                                addHitstop(0.07f);
                                spawnBurst(_m.px, 50.0f, 34, C_GOLD, C_PINK, 45.0f, 145.0f, true, 2);
                                resolveOutcome(true, "CLOUD 9!!");
                                return;
                            }
                            break;
                        }
                    }
                }
            } else {
                // Check if Red walked off current cloud edge
                bool supported = false;
                for (int c = 0; c < 3; ++c) {
                    if (fabsf(_m.py - CLOUD_Y[c]) < 2.0f &&
                        _m.px >= _m.ex[c] - 3.0f && _m.px <= _m.ey[c] + 3.0f) {
                        supported = true;
                        break;
                    }
                }
                if (!supported) {
                    _m.onGround = false;
                    _m.pvy      = 0.0f;
                }
            }

            if (_m.py > 104.0f) {
                resolveOutcome(false, "FELL DOWN!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 169. MG_V_KITE_FLY
        // -----------------------------------------------------------------
        case MG_V_KITE_FLY: {
            float acc = in.down ? (-260.0f * _speedMult) : (215.0f * _speedMult);
            _m.pvy += acc * dt;
            _m.pvy  = clampf(_m.pvy, -94.0f * _speedMult, 92.0f * _speedMult);
            _m.py  += _m.pvy * dt;
            if (_m.py > 82.0f) { _m.py = 82.0f; if (_m.pvy > 0.0f) _m.pvy = 0.0f; }

            // Top storm cloud band zaps kite if pulled too high!
            if (_m.py <= 13.0f) {
                spawnBurst(_m.px, 14.0f, 26, C_GOLD, C_CYAN, 45.0f, 140.0f, true, 2);
                resolveOutcome(false, "STORM ZAP!");
                return;
            }

            bool allCleared = true;
            for (int i = 0; i < _m.count; ++i) {
                _m.ex[i] += _m.evx[i] * dt;
                if (_m.ex[i] > _m.px - 24.0f) allCleared = false;

                // Triangular pine tree collision
                float ty = _m.ey[i];
                if (_m.py + 7.0f > ty) {
                    float frac  = clampf((_m.py + 7.0f - ty) / (94.0f - ty), 0.0f, 1.0f);
                    float halfW = 4.0f + frac * 17.0f;
                    if (fabsf(_m.px - _m.ex[i]) < halfW) {
                        spawnBurst(_m.px, _m.py, 26, C_CRIMSON, C_GRASS_HI, 40.0f, 125.0f, true, 2);
                        resolveOutcome(false, "TANGLED!!");
                        return;
                    }
                }
            }

            if (allCleared || _mgTime >= _mgDuration) {
                addHitstop(0.05f);
                spawnBurst(_m.px, _m.py, 28, C_GOLD, C_CRIMSON, 45.0f, 135.0f, true, 2);
                resolveOutcome(true, "HIGH FLYER!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 170. MG_V_BALLOON_RISE
        // -----------------------------------------------------------------
        case MG_V_BALLOON_RISE: {
            bool burning = in.down && (_m.valueA > 0.0f);
            if (burning) {
                _m.valueA = clampf(_m.valueA - _m.valueB * _speedMult * dt, 0.0f, 1.0f);
                if ((esp_random() % 2u) == 0u) {
                    spawnBurst(_m.px, _m.py + 1.0f, 1, C_ORANGE, C_GOLD, 12.0f, 34.0f, false, 1);
                }
            }

            float acc = burning ? (-135.0f * _speedMult) : (128.0f * _speedMult);
            _m.pvy += acc * dt;
            _m.pvy  = clampf(_m.pvy, -66.0f * _speedMult, 72.0f * _speedMult);
            _m.py  += _m.pvy * dt;
            _m.px  += _m.pvx * dt;

            if (_m.py < 22.0f) { _m.py = 22.0f; if (_m.pvy < 0.0f) _m.pvy = 0.0f; }
            // Safe foothill floor before mountain base
            if (_m.px < 108.0f && _m.py > 82.0f) {
                _m.py = 82.0f;
                if (_m.pvy > 0.0f) _m.pvy = 0.0f;
            }
            if (_m.py > 88.0f) {
                resolveOutcome(false, "GROUNDED!");
                return;
            }

            // Mountain peak triangle: apex (ex[0], ey[0]), base [ex[0]-56, ex[0]+56] at y=92
            float dx = fabsf(_m.px - _m.ex[0]);
            if (dx < 54.0f) {
                float slopeY = _m.ey[0] + (dx / 56.0f) * (92.0f - _m.ey[0]);
                if (_m.py + 7.0f >= slopeY) {
                    spawnBurst(_m.px, _m.py, 28, C_WHITE, C_CRIMSON, 45.0f, 135.0f, true, 2);
                    resolveOutcome(false, "PEAK CRASH!");
                    return;
                }
            }

            if (_m.px >= 224.0f) {
                addHitstop(0.06f);
                spawnBurst(_m.px, _m.py - 10.0f, 30, C_GOLD, C_CYAN, 45.0f, 135.0f, true, 2);
                resolveOutcome(true, "SUMMIT CLEAR!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 171. MG_V_CRAB_PINCH
        // -----------------------------------------------------------------
        case MG_V_CRAB_PINCH: {
            _m.timerA -= dt;
            if (_m.timerA <= 0.0f) {
                if (_m.step == 0) {
                    _m.step   = 1; // WIDE OPEN!
                    _m.timerA = (0.76f - (_diffLevel - 1) * 0.14f) / (0.82f + 0.18f * _speedMult);
                    spawnBurst((float)CANVAS_CX, 48.0f, 10, C_CYAN, C_GOLD, 25.0f, 70.0f, false, 1);
                } else {
                    _m.step   = 0; // SNAP SHUT!
                    _m.timerA = randf(0.42f, 0.78f) / _speedMult;
                    addShake(2.2f);
                }
            }

            float targetOpen = (_m.step == 1) ? 1.0f : 0.0f;
            _m.valueA += (targetOpen - _m.valueA) * clampf(16.0f * dt, 0.0f, 1.0f);

            if (_mgTime > 0.16f && in.justPressed) {
                if (_m.step == 1) {
                    _m.flagA = true;
                    addHitstop(0.07f);
                    addShake(3.5f);
                    spawnBurst((float)CANVAS_CX, 48.0f, 34, C_WHITE, C_CYAN, 50.0f, 150.0f, true, 2);
                    resolveOutcome(true, "PEARL GOT!");
                } else {
                    addShake(6.0f);
                    spawnBurst((float)CANVAS_CX, 52.0f, 26, C_CRIMSON, C_ORANGE, 45.0f, 140.0f, true, 2);
                    resolveOutcome(false, "PINCHED!!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // -----------------------------------------------------------------
        // 172. MG_V_BOTTLE_CATCH
        // -----------------------------------------------------------------
        case MG_V_BOTTLE_CATCH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            _m.ex[0] += _m.evx[0] * dt;
            if (_m.ex[0] < -16.0f) _m.ex[0] = 278.0f;

            if (_mgTime > 0.16f && in.justPressed) {
                _m.actionTimer = 0.25f;
                addShake(2.2f);
                spawnBurst(_m.ex[1], _m.ey[1], 14, C_CYAN, C_WHITE, 28.0f, 88.0f, true, 1);
                if (fabsf(_m.ex[0] - _m.ex[1]) <= _m.valueA + 5.0f) {
                    _m.flagA = true;
                    addHitstop(0.07f);
                    spawnBurst(_m.ex[1], _m.ey[1] - 8.0f, 30, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "MESSAGE GOT!");
                } else {
                    resolveOutcome(false, "SPLASH MISS!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "DRIFTED OFF!");
            break;
        }

        // -----------------------------------------------------------------
        // 173. MG_V_LIGHTHOUSE
        // -----------------------------------------------------------------
        case MG_V_LIGHTHOUSE: {
            _m.ex[0] += _m.evx[0] * dt;
            if (_m.ex[0] < 92.0f) _m.ex[0] = 92.0f;

            _m.valueA += _m.valueB * dt;
            if (_m.valueA < -0.35f) { _m.valueA = -0.35f; _m.valueB =  fabsf(_m.valueB); }
            if (_m.valueA >  0.95f) { _m.valueA =  0.95f; _m.valueB = -fabsf(_m.valueB); }

            float shipAng = atan2f(_m.ey[0] - 28.0f, _m.ex[0] - 34.0f);
            if (_mgTime > 0.16f && in.justPressed) {
                if (fabsf(_m.valueA - shipAng) <= _m.valueC) {
                    _m.valueA = shipAng;
                    _m.flagA  = true;
                    addHitstop(0.07f);
                    addFlash(C_GOLD, 0.08f);
                    spawnBurst(_m.ex[0], _m.ey[0] - 8.0f, 32, C_GOLD, C_WHITE, 45.0f, 145.0f, true, 2);
                    resolveOutcome(true, "SAFE HARBOR!");
                } else {
                    resolveOutcome(false, "LOST IN FOG!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "SHIPWRECK!");
            break;
        }

        // -----------------------------------------------------------------
        // 174. MG_V_WATERFALL
        // -----------------------------------------------------------------
        case MG_V_WATERFALL: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.pvx = clampf(_m.pvx - 98.0f, -225.0f, 90.0f);
                _m.actionTimer = 0.18f;
                addShake(1.2f);
                spawnBurst(_m.px + 10.0f, 76.0f, 6, C_CYAN, C_WHITE, 20.0f, 62.0f, true, 1);
            }

            float drag = clampf(4.2f * dt, 0.0f, 0.9f);
            _m.pvx -= _m.pvx * drag;
            _m.px  += (_m.pvx + _m.valueA) * dt;

            if (_m.px <= 56.0f) {
                _m.px = 52.0f;
                addHitstop(0.06f);
                spawnBurst(44.0f, 68.0f, 28, C_EMERALD, C_GOLD, 45.0f, 130.0f, true, 2);
                resolveOutcome(true, "SAFE SHORE!");
                return;
            }
            if (_m.px >= 210.0f) {
                spawnBurst(216.0f, 76.0f, 32, C_CYAN, C_WHITE, 50.0f, 150.0f, true, 2);
                resolveOutcome(false, "OVER FALLS!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "SWEPT AWAY!");
            break;
        }

        // -----------------------------------------------------------------
        // 175. MG_V_RAINBOW_LEAP
        // -----------------------------------------------------------------
        case MG_V_RAINBOW_LEAP: {
            if (_m.step == 0) {
                if (in.down && _mgTime > 0.12f) {
                    _m.flagA  = true;
                    _m.valueA += _m.valueB * dt;
                    if (_m.valueA >= 1.0f) { _m.valueA = 1.0f; _m.valueB = -fabsf(_m.valueB); }
                    if (_m.valueA <= 0.0f) { _m.valueA = 0.0f; _m.valueB =  fabsf(_m.valueB); }
                } else if (_m.flagA && in.justReleased) {
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                    addShake(2.2f);
                    spawnBurst(_m.px, _m.py, 14, C_GOLD, C_PINK, 30.0f, 90.0f, true, 2);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "DIDN'T LEAP!");
                }
            } else if (_m.step == 1) {
                _m.timerA += dt * (1.75f * _speedMult);
                float t     = clampf(_m.timerA, 0.0f, 1.0f);
                float landX = 112.0f + _m.valueA * 150.0f;
                float peakH = 26.0f + _m.valueA * 48.0f;
                _m.px = 38.0f + (landX - 38.0f) * t;
                _m.py = 86.0f - 4.0f * peakH * t * (1.0f - t);

                if ((esp_random() % 2u) == 0u) {
                    static const uint16_t RB[4] = { C_RED_BRIGHT, C_GOLD, C_EMERALD, C_CYAN };
                    spawnBurst(_m.px, _m.py - 8.0f, 1, RB[(int)(t * 16.0f) & 3], C_WHITE, 8.0f, 26.0f, false, 1);
                }

                if (_m.timerA >= 1.0f) {
                    _m.py = 86.0f;
                    if (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD) {
                        addHitstop(0.07f);
                        addShake(4.0f);
                        spawnBurst(214.0f, 76.0f, 38, C_GOLD, C_AMBER, 55.0f, 165.0f, true, 2);
                        resolveOutcome(true, "POT OF GOLD!");
                    } else if (_m.valueA < _m.valueC) {
                        resolveOutcome(false, "TOO SHORT!");
                    } else {
                        resolveOutcome(false, "OVERSHOT!");
                    }
                    return;
                }
            }
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageSea(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 164. MG_V_ROW_BOAT
        // -----------------------------------------------------------------
        case MG_V_ROW_BOAT: {
            MgScenes::drawBg(gfx, BG_RIVER_BROOK, _mgTime);

            // Distant sunlit river pines along top bank
            for (int x = 10; x < 230; x += 34) {
                gfx.fillTriangle(x, 62, x + 12, 34, x + 24, 62, C_PINE);
                gfx.fillTriangle(x + 4, 62, x + 12, 42, x + 20, 62, C_GRASS);
            }

            // Wooden safe dock on right (x=222..268)
            gfx.fillRect(228, 66, 6, 36, C_WOOD_DARK);
            gfx.fillRect(252, 66, 6, 36, C_WOOD_DARK);
            gfx.fillRect(220, 60, 48, 8, C_WOOD);
            gfx.drawHLine(220, 60, 48, C_AMBER);
            gfx.drawVLine(242, 36, 24, C_CREAM);
            gfx.fillTriangle(242, 36, 260, 42, 242, 48, C_EMERALD);
            gfx.drawTextOutlined(226, 24, "DOCK", C_GOLD, C_OUTLINE, 1);

            // Snapping emerald river crocodile!
            int cx = (int)_m.ex[0];
            int cy = 76;
            int jaw = (int)(fabsf(sinf(_mgTime * 11.0f)) * 7.0f);
            // Scaly ridged tail & back
            gfx.fillTriangle(cx - 26, cy, cx - 10, cy - 5, cx - 10, cy + 4, rgb565BE(28, 124, 52));
            gfx.fillRoundedRect(cx - 12, cy - 5, 22, 10, C_GRASS);
            for (int s = -10; s <= 4; s += 5) {
                gfx.fillTriangle(cx + s, cy - 5, cx + s + 2, cy - 9, cx + s + 4, cy - 5, C_GRASS_HI);
            }
            // Fierce yellow eyes
            gfx.fillCircle(cx + 6, cy - 6, 3, C_GOLD);
            gfx.putPixel(cx + 7, cy - 6, C_BLACK);
            // Snapping upper & lower jaws with white teeth!
            gfx.fillTriangle(cx + 8, cy - 3, cx + 24, cy - 4 - jaw, cx + 22, cy - jaw, C_GRASS_HI);
            gfx.fillTriangle(cx + 8, cy + 2, cx + 24, cy + 3 + jaw / 2, cx + 22, cy + 5 + jaw / 2, C_GRASS);
            gfx.putPixel(cx + 15, cy - 1 - jaw / 2, C_WHITE);
            gfx.putPixel(cx + 19, cy - 1 - jaw / 2, C_WHITE);
            gfx.drawHLine(cx - 24, cy + 6, 34, C_CYAN);

            // Red in wooden rowboat!
            int bx = (int)_m.px;
            int bob = (int)(sinf(_mgTime * 8.0f) * 1.5f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, bx, 72 + bob, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            drawWoodBoat(gfx, bx, 74 + bob, false);
            // Animated wooden oar!
            int oarAng = (_m.actionTimer > 0.0f) ? -12 : 8;
            gfx.drawLine(bx + 2, 71 + bob, bx + oarAng, 84 + bob, C_AMBER, 2);
            gfx.fillCircle(bx + oarAng, 85 + bob, 3, C_WOOD_DARK);
            if (_m.actionTimer > 0.0f) gfx.drawHLine(bx + oarAng - 5, 86, 10, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 165. MG_V_ANCHOR_DROP
        // -----------------------------------------------------------------
        case MG_V_ANCHOR_DROP: {
            // Sky & underwater cutaway!
            gfx.fillGradientV(0, 42, 72, 174, 250, 174, 232, 255);
            gfx.fillCircle(238, 18, 10, C_GOLD);
            gfx.fillGradientV(42, 92, 16, 118, 188, 10, 48, 110);
            // Rippling surface
            for (int x = 0; x < CANVAS_W; x += 18) {
                int wx = x + ((int)(_mgTime * 28.0f) % 18);
                gfx.drawHLine(wx, 42, 10, C_WHITE);
                gfx.drawHLine(wx + 5, 44, 8, C_CYAN);
            }
            // Sandy riverbed + swaying seaweed
            gfx.fillRect(0, 92, CANVAS_W, 14, rgb565BE(182, 142, 78));
            gfx.drawHLine(0, 92, CANVAS_W, C_GOLD);
            for (int i = 0; i < 4; ++i) {
                int sx = 24 + i * 72;
                int sw = (int)(sinf(_mgTime * 4.0f + (float)i) * 3.0f);
                gfx.drawLine(sx, 93, sx + sw, 74, C_EMERALD, 2);
                gfx.drawLine(sx + 5, 93, sx + 5 - sw, 78, C_GRASS, 2);
            }

            // Sunken glowing treasure chest!
            int tx = (int)_m.ex[0];
            bool aligned = (_m.step == 0 && fabsf(_m.px - _m.ex[0]) <= _m.valueA);
            gfx.fillCircleBlend50(tx, 86, aligned ? 20 : 14, C_GOLD);
            gfx.fillRoundedRect(tx - 13, 81, 26, 12, C_WOOD);
            gfx.drawRect(tx - 13, 81, 26, 12, C_GOLD);
            gfx.fillRect(tx - 13, 85, 26, 2, C_AMBER);
            gfx.fillRect(tx - 2, 84, 5, 5, C_GOLD);
            if (_m.flagA) {
                // Burst open with gold coins!
                gfx.fillRoundedRect(tx - 13, 73, 26, 7, C_AMBER);
                for (int c = -8; c <= 8; c += 4) gfx.fillCircle(tx + c, 81, 3, C_GOLD);
            }

            // Dotted plumb aim line under boat!
            if (_m.step == 0) {
                gfx.drawDottedLine((int)_m.px, 46, (int)_m.px, 84, aligned ? C_GOLD : C_CYAN, 4);
                if (aligned && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(tx, 62, "DROP!", C_GOLD, C_OUTLINE, 1);
                }
            }

            // Iron chain & anchor!
            int ax = (int)_m.ex[1];
            int ay = (int)_m.ey[1];
            if (_m.step >= 1) {
                gfx.drawDottedLine((int)_m.px, 42, ax, ay, C_CREAM, 3);
            }
            gfx.fillRect(ax - 1, ay - 6, 3, 12, C_STONE);
            gfx.drawHLine(ax - 5, ay - 3, 11, C_WHITE);
            gfx.drawLine(ax - 7, ay + 2, ax, ay + 6, C_WHITE, 2);
            gfx.drawLine(ax + 7, ay + 2, ax, ay + 6, C_WHITE, 2);
            gfx.fillCircle(ax, ay - 6, 2, C_GOLD);

            // Red's gliding boat at y=40!
            int bx = (int)_m.px;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, bx, 38, 1, _m.pvx < 0.0f);
            drawWoodBoat(gfx, bx, 40, _m.pvx < 0.0f);
            break;
        }

        // -----------------------------------------------------------------
        // 166. MG_V_WAVE_SURF
        // -----------------------------------------------------------------
        case MG_V_WAVE_SURF: {
            // Tropical ocean sky + sun!
            gfx.fillGradientV(0, 44, 52, 166, 250, 162, 232, 255);
            gfx.fillCircleBlend50(232, 18, 16, C_GOLD);
            gfx.fillCircle(232, 18, 9, C_CREAM);

            // Rolling layered cyan ocean wave wall!
            for (int x = 0; x < CANVAS_W; x += 6) {
                int crestY = 26 + (int)(sinf((float)x * 0.038f + _mgTime * 6.5f) * 5.0f);
                gfx.fillRect(x, crestY, 6, 106 - crestY, rgb565BE(22, 162, 212));
                gfx.fillRect(x, crestY + 34, 6, 106 - (crestY + 34), rgb565BE(12, 106, 168));
                gfx.fillRect(x, crestY, 6, 4, C_WHITE);
                gfx.fillRect(x, crestY + 4, 6, 3, C_CYAN);
            }
            // Speed foam streaks
            for (int i = 0; i < 6; ++i) {
                int fx = (int)fmodf(268.0f * 8.0f - _mgTime * 190.0f + (float)i * 53.0f, 268.0f);
                int fy = 40 + (i * 11) % 54;
                gfx.drawHLine(fx, fy, 14, C_CYAN);
            }

            // Approaching floating logs!
            for (int i = 0; i < _m.count; ++i) {
                int lx = (int)_m.ex[i];
                int ly = (int)(_m.ey[i] + sinf(_mgTime * 6.0f + (float)i * 2.1f) * 3.0f);
                if (lx > 268) {
                    // Incoming warning chevron at right edge!
                    if (((int)(_mgTime * 12.0f) & 1) == 0) {
                        gfx.drawTextOutlined(246, ly - 4, "<!", C_GOLD, C_CRIMSON, 1);
                    }
                    continue;
                }
                if (lx < -24) continue;
                gfx.fillRoundedRect(lx - 13, ly - 5, 26, 10, C_WOOD);
                gfx.drawRect(lx - 13, ly - 5, 26, 10, C_WOOD_DARK);
                gfx.drawHLine(lx - 10, ly - 2, 16, C_AMBER);
                gfx.fillCircle(lx - 12, ly, 4, C_CREAM);
                gfx.fillCircle(lx - 12, ly, 2, C_AMBER);
                gfx.drawHLine(lx - 14, ly + 6, 28, C_WHITE);
            }

            // Red surfing on striped surfboard!
            int rx = (int)_m.px;
            int ry = (int)_m.py;
            int tilt = (_m.pvy < -15.0f) ? -3 : ((_m.pvy > 15.0f) ? 3 : 0);
            gfx.drawLine(rx - 14, ry + 5 - tilt, rx + 14, ry + 5 + tilt, C_GOLD, 4);
            gfx.drawLine(rx - 12, ry + 5 - tilt, rx + 12, ry + 5 + tilt, C_RED_BRIGHT, 2);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::LOST) ? ANIM_HIT : ANIM_SPECIAL, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, rx, ry + 4, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 167. MG_V_WHALE_SPOUT
        // -----------------------------------------------------------------
        case MG_V_WHALE_SPOUT: {
            gfx.fillGradientV(0, 82, 54, 152, 246, 166, 226, 255);
            gfx.fillRect(0, 82, CANVAS_W, 24, rgb565BE(14, 96, 168));
            for (int x = 0; x < CANVAS_W; x += 22) {
                int wx = x + ((int)(_mgTime * 34.0f) % 22);
                gfx.drawHLine(wx, 83, 12, C_CYAN);
            }

            // Giant friendly blue whale at bottom!
            int wy = 88 + (int)(sinf(_mgTime * 3.5f) * 1.5f);
            // Tail fluke on left
            gfx.fillTriangle(72, wy, 50, wy - 14, 62, wy + 2, rgb565BE(30, 86, 168));
            gfx.fillTriangle(72, wy, 48, wy + 6,  62, wy + 4, rgb565BE(30, 86, 168));
            // Whale body
            gfx.fillCircle(124, wy - 2, 19, rgb565BE(40, 114, 206));
            gfx.fillCircle(154, wy - 1, 18, rgb565BE(40, 114, 206));
            gfx.fillRoundedRect(82, wy - 16, 94, 28, rgb565BE(40, 114, 206));
            gfx.fillRoundedRect(102, wy + 2, 68, 11, C_CREAM); // whale belly
            // Smiling whale eye & mouth
            gfx.fillCircle(164, wy - 6, 3, C_WHITE);
            gfx.putPixel(165, wy - 6, C_BLACK);
            gfx.drawLine(158, wy + 2, 174, wy + 1, C_OUTLINE, 1);
            // Blowhole rim
            gfx.fillRect(CANVAS_CX - 5, wy - 18, 10, 3, rgb565BE(18, 56, 118));

            // Sparkling water geyser column!
            int topY = (int)_m.py;
            int jetW = _btnDownVisual ? 14 : 8;
            if (wy - 17 > topY) {
                gfx.fillRect(CANVAS_CX - jetW / 2, topY, jetW, (wy - 17) - topY, C_CYAN);
                gfx.fillRect(CANVAS_CX - jetW / 4, topY, jetW / 2, (wy - 17) - topY, C_WHITE);
            }
            // Foam plume under Red's feet
            gfx.fillCircle(CANVAS_CX - 6, topY + 2, 5, C_WHITE);
            gfx.fillCircle(CANVAS_CX + 6, topY + 2, 5, C_WHITE);
            gfx.fillCircle(CANVAS_CX,     topY,     6, C_CYAN);

            // Floating golden royal crown at top!
            if (!_m.flagA) {
                int bob = (int)(sinf(_mgTime * 6.0f) * 2.5f);
                gfx.fillCircleBlend50(CANVAS_CX, 22 + bob, 16, C_GOLD);
                drawSeaCrown(gfx, CANVAS_CX, 22 + bob);
            }

            // Patrol crow(s) sweeping mid-air!
            for (int i = 0; i < _m.count; ++i) {
                int cx = (int)_m.ex[i];
                int cy = (int)(_m.ey[i] + sinf(_mgTime * 8.0f + (float)i) * 2.5f);
                uint8_t cFr = GfxCanvas::animFrame(SPR_CROW, ANIM_RUN, _mgTime * 3.0f);
                gfx.drawSprite(SPR_CROW, cFr, cx, cy, 1, _m.evx[i] < 0.0f);
            }

            // Red riding the geyser!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _btnDownVisual ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 168. MG_V_CLOUD_HOP
        // -----------------------------------------------------------------
        case MG_V_CLOUD_HOP: {
            gfx.fillGradientV(0, 106, 48, 148, 250, 174, 232, 255);
            // Warm glowing sun top-left
            gfx.fillCircleBlend50(26, 20, 18, C_GOLD);
            gfx.fillCircle(26, 20, 10, C_CREAM);

            // Rainbow arch rising behind Cloud 3!
            static const uint16_t RB[5] = { C_RED_BRIGHT, C_ORANGE, C_GOLD, C_EMERALD, C_CYAN };
            for (int b = 0; b < 5; ++b) {
                gfx.drawCircle(224, 58, 30 - b * 2, RB[b]);
            }

            // The 3 fluffy clouds!
            drawFluffyCloud(gfx, (int)_m.ex[0], (int)_m.ey[0], 78, false);
            drawFluffyCloud(gfx, (int)_m.ex[1], (int)_m.ey[1], 66, false);
            drawFluffyCloud(gfx, (int)_m.ex[2], (int)_m.ey[2], 54, true);

            // Subtle jump prompts above cloud edges
            if (_outcome == Outcome::PENDING) {
                int bob = (int)(fabsf(sinf(_mgTime * 10.0f)) * 3.0f);
                if (_m.px < _m.ey[0] + 6.0f) {
                    gfx.drawTextOutlinedCentered((int)_m.ey[0] - 8, 56 - bob, "^", C_GOLD, C_OUTLINE, 1);
                } else if (_m.px < _m.ey[1] + 6.0f) {
                    gfx.drawTextOutlinedCentered((int)_m.ey[1] - 8, 44 - bob, "^", C_GOLD, C_OUTLINE, 1);
                }
                gfx.drawTextOutlinedCentered(224, 24, "GOAL!", C_GOLD, C_OUTLINE, 1);
            }

            // Red leaping from cloud to cloud!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_m.onGround ? ANIM_RUN : ANIM_SPECIAL);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 169. MG_V_KITE_FLY
        // -----------------------------------------------------------------
        case MG_V_KITE_FLY: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Storm cloud ceiling band (y=0..12) so top limit is unmistakably clear!
            for (int x = 14; x < CANVAS_W; x += 28) {
                gfx.fillCircle(x, 4, 10, rgb565BE(58, 66, 94));
                gfx.fillCircle(x + 12, 2, 8, rgb565BE(44, 50, 74));
            }
            if (((int)(_mgTime * 8.0f) & 1) == 0) {
                gfx.drawLine(96, 8, 92, 15, C_GOLD, 1);
                gfx.drawLine(176, 8, 180, 15, C_GOLD, 1);
            }

            // Approaching tall pine treetops!
            for (int i = 0; i < _m.count; ++i) {
                int tx = (int)_m.ex[i];
                int ty = (int)_m.ey[i];
                if (tx > 290 || tx < -30) continue;
                gfx.fillRect(tx - 4, 84, 8, 14, C_WOOD_DARK);
                gfx.fillTriangle(tx, ty,      tx - 16, ty + 24, tx + 16, ty + 24, C_GRASS);
                gfx.fillTriangle(tx, ty + 14, tx - 20, ty + 40, tx + 20, ty + 40, C_PINE);
                gfx.fillTriangle(tx, ty + 28, tx - 24, 92,      tx + 24, 92,      C_PINE_DARK);
                gfx.drawLine(tx, ty, tx - 16, ty + 24, C_GRASS_HI, 1);
            }

            // Red holding the kite string on left meadow!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _btnDownVisual ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 26, 95, 1, false);

            // Curved kite string from Red's hand (32, 82) to kite (px, py)
            int kx = (int)_m.px, ky = (int)_m.py;
            int sag = _btnDownVisual ? 4 : 14;
            int mx = (32 + kx) / 2, my = (82 + ky) / 2 + sag;
            gfx.drawLine(32, 82, mx, my, C_CREAM, 1);
            gfx.drawLine(mx, my, kx, ky, C_CREAM, 1);

            // Fluttering ribbon kite tail!
            int px0 = kx - 8, py0 = ky + 5;
            for (int s = 1; s <= 4; ++s) {
                int nx = kx - 8 - s * 7;
                int ny = ky + 5 + s * 2 + (int)(sinf(_mgTime * 14.0f + (float)s * 1.4f) * 3.5f);
                gfx.drawLine(px0, py0, nx, ny, C_GOLD, 1);
                if ((s & 1) == 0) gfx.fillRect(nx - 1, ny - 1, 3, 3, C_CYAN);
                px0 = nx; py0 = ny;
            }

            // Vibrant crimson diamond kite!
            gfx.fillTriangle(kx, ky - 10, kx - 9, ky, kx, ky + 10, C_CRIMSON);
            gfx.fillTriangle(kx, ky - 10, kx + 9, ky, kx, ky + 10, C_RED_BRIGHT);
            gfx.drawVLine(kx, ky - 9, 19, C_GOLD);
            gfx.drawHLine(kx - 8, ky, 17, C_GOLD);
            gfx.putPixel(kx + 2, ky - 4, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 170. MG_V_BALLOON_RISE
        // -----------------------------------------------------------------
        case MG_V_BALLOON_RISE: {
            MgScenes::drawBg(gfx, BG_SNOWY_PEAK, _mgTime);

            // Prominent foreground snowy peak obstacle!
            int sx = (int)_m.ex[0];
            int sy = (int)_m.ey[0];
            gfx.fillTriangle(sx - 56, 94, sx, sy, sx + 56, 94, rgb565BE(78, 102, 146));
            gfx.fillTriangle(sx, sy, sx + 56, 94, sx + 10, 94, rgb565BE(52, 72, 114));
            // Gleaming snow cap!
            gfx.fillTriangle(sx - 18, sy + 16, sx, sy, sx + 18, sy + 16, C_WHITE);
            // Tiny golden summit flag!
            gfx.drawVLine(sx, sy - 9, 9, C_OUTLINE);
            gfx.fillTriangle(sx, sy - 9, sx + 8, sy - 6, sx, sy - 3, C_GOLD);

            // Propane FUEL meter top-left
            gfx.drawTextOutlined(8, 16, "FUEL", C_GOLD, C_OUTLINE, 1);
            uint16_t fCol = (_m.valueA > 0.30f) ? C_ORANGE : C_RED_BRIGHT;
            MgScenes::drawMeterBar(gfx, 8, 25, 48, 8, _m.valueA, fCol);

            // Hot-air balloon!
            int bx = (int)_m.px;
            int by = (int)_m.py;
            // Rigging ropes & wicker basket
            gfx.drawLine(bx - 5, by - 3, bx - 4, by + 3, C_CREAM, 1);
            gfx.drawLine(bx + 5, by - 3, bx + 4, by + 3, C_CREAM, 1);
            // Roaring burner flame when holding & fuel > 0
            if (_btnDownVisual && _m.valueA > 0.0f && _outcome == Outcome::PENDING) {
                int fl = ((int)(_mgTime * 20.0f) & 1) ? 2 : 0;
                gfx.fillTriangle(bx - 4, by + 2, bx, by - 6 - fl, bx + 4, by + 2, C_ORANGE);
                gfx.fillCircle(bx, by, 2, C_GOLD);
            }
            // Wicker basket + tiny Red head peeking out
            gfx.fillCircle(bx, by + 2, 3, C_CRIMSON);
            gfx.fillRoundedRect(bx - 6, by + 3, 12, 7, C_WOOD);
            gfx.drawRect(bx - 6, by + 3, 12, 7, C_WOOD_DARK);
            // Striped balloon envelope
            gfx.fillCircle(bx, by - 14, 13, C_CRIMSON);
            gfx.fillRect(bx - 4, by - 26, 8, 24, C_GOLD);
            gfx.drawCircle(bx, by - 14, 13, C_OUTLINE);
            gfx.fillCircle(bx - 5, by - 19, 3, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 171. MG_V_CRAB_PINCH
        // -----------------------------------------------------------------
        case MG_V_CRAB_PINCH: {
            // Tropical turquoise sea + sunny beach sand!
            gfx.fillGradientV(0, 50, 48, 178, 232, 112, 224, 240);
            gfx.drawHLine(0, 50, CANVAS_W, C_WHITE);
            gfx.fillGradientV(51, 106, 238, 202, 122, 198, 152, 76);
            // Decorative tiny starfish & shells
            gfx.fillCircle(228, 86, 3, C_PINK);
            gfx.fillCircle(42, 62, 2, C_CREAM);

            // Giant sandy crab at (134, 78)!
            int cx = CANVAS_CX, cy = 78;
            // Scuttling crab legs (3 per side)
            int legBob = (int)(sinf(_mgTime * 10.0f) * 2.0f);
            for (int side = -1; side <= 1; side += 2) {
                for (int l = 0; l < 3; ++l) {
                    int lx0 = cx + side * (20 + l * 3);
                    int ly0 = cy + 2 + l * 4;
                    gfx.drawLine(lx0, ly0, lx0 + side * 14, ly0 + 5 + ((l & 1) ? legBob : -legBob), C_ORANGE, 2);
                }
            }
            // Big glossy crab shell
            gfx.fillRoundedRect(cx - 28, cy - 12, 56, 24, C_RED_BRIGHT);
            gfx.fillRoundedRect(cx - 22, cy - 9, 44, 12, C_ORANGE);
            gfx.drawRect(cx - 28, cy - 12, 56, 24, C_OUTLINE);
            // Goofy stalk eyes!
            gfx.drawVLine(cx - 10, cy - 20, 8, C_RED_BRIGHT);
            gfx.drawVLine(cx + 10, cy - 20, 8, C_RED_BRIGHT);
            gfx.fillCircle(cx - 10, cy - 21, 4, C_WHITE);
            gfx.fillCircle(cx + 10, cy - 21, 4, C_WHITE);
            gfx.fillCircle(cx - 10, cy - 21, 2, C_BLACK);
            gfx.fillCircle(cx + 10, cy - 21, 2, C_BLACK);

            // Shimmering glowing pearl at (134, 48)!
            if (!_m.flagA) {
                bool open = (_m.step == 1);
                gfx.fillCircleBlend50(cx, 48, open ? 18 : 11, open ? C_EMERALD : C_CYAN);
                gfx.fillCircle(cx, 48, 8, C_WHITE);
                gfx.fillCircle(cx - 2, 46, 3, C_CYAN);
                gfx.drawCircle(cx, 48, 8, C_SKY);
                if (open && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(cx, 20, "GRAB!!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Articulated giant pincer claws sweeping wide open vs snapped shut!
            int spread = 13 + (int)(_m.valueA * 32.0f); // 13px (shut) .. 45px (wide open!)
            for (int side = -1; side <= 1; side += 2) {
                int px = cx + side * spread;
                int py = 48;
                gfx.drawLine(cx + side * 22, cy - 8, px, py + 6, C_CRIMSON, 4);
                gfx.fillCircle(px, py, 10, C_RED_BRIGHT);
                gfx.drawCircle(px, py, 10, C_OUTLINE);
                // Pincer jaw cutout
                gfx.fillTriangle(px, py, px - side * 11, py - 5, px - side * 11, py + 5,
                                 (_m.step == 1) ? rgb565BE(112, 224, 240) : C_WHITE);
            }

            // Red waiting on left / lunging in on snatch!
            int rx = _m.flagA ? (cx - 22) : 34;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.flagA ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, rx, 94, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 172. MG_V_BOTTLE_CATCH
        // -----------------------------------------------------------------
        case MG_V_BOTTLE_CATCH: {
            MgScenes::drawBg(gfx, BG_RIVER_BROOK, _mgTime);

            // Sturdy wooden pier extending from left (x=0..108, y=44..54)
            for (int px = 14; px <= 94; px += 40) {
                gfx.fillRect(px, 52, 8, 52, C_WOOD_DARK);
                gfx.drawVLine(px + 2, 52, 52, C_WOOD);
            }
            gfx.fillRect(0, 44, 110, 9, C_WOOD);
            gfx.drawHLine(0, 44, 110, C_AMBER);
            gfx.drawHLine(0, 52, 110, C_WOOD_DARK);

            // Red standing on pier holding long scoop net!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 86, 44, 1, false);

            int nx = (int)_m.ex[1];
            int ny = (int)_m.ey[1] + ((_m.actionTimer > 0.0f) ? 4 : 0);
            int nr = (int)_m.valueA;
            bool inRing = (fabsf(_m.ex[0] - _m.ex[1]) <= _m.valueA + 5.0f);

            // Wooden net pole from Red to scoop ring
            gfx.drawLine(94, 34, nx - nr, ny, C_AMBER, 2);

            // Bobbing corked message-in-a-bottle!
            int bx = (int)_m.ex[0];
            int by = (int)(_m.ey[0] + sinf(_mgTime * 7.0f) * 3.5f);
            if (_m.flagA) { bx = nx; by = ny - 6; }
            if (bx > -14 && bx < 280) {
                gfx.fillRoundedRect(bx - 10, by - 4, 18, 9, C_EMERALD);
                gfx.fillRect(bx - 7, by - 2, 11, 5, C_CREAM); // rolled scroll inside!
                gfx.drawVLine(bx - 2, by - 2, 5, C_CRIMSON);  // crimson ribbon!
                gfx.fillRect(bx + 8, by - 2, 5, 5, C_CYAN);   // bottle neck
                gfx.fillRect(bx + 12, by - 2, 3, 5, C_AMBER); // cork stopper
                gfx.drawRect(bx - 10, by - 4, 18, 9, C_WHITE);
                gfx.drawHLine(bx - 12, by + 6, 26, C_WHITE);
            }

            // Scoop net ring (glows emerald/gold when bottle enters!)
            uint16_t ringCol = inRing ? C_GOLD : C_CREAM;
            if (inRing && _outcome == Outcome::PENDING) {
                gfx.fillCircleBlend50(nx, ny, nr, C_EMERALD);
                gfx.drawTextOutlinedCentered(nx, ny - nr - 12, "SCOOP!", C_GOLD, C_OUTLINE, 1);
            }
            gfx.drawRingThick(nx, ny, nr, 2, ringCol);
            // Criss-cross net mesh
            gfx.drawDottedLine(nx - nr + 4, ny, nx + nr - 4, ny, C_CYAN, 4);
            gfx.drawDottedLine(nx, ny - nr + 4, nx, ny + nr - 4, C_CYAN, 4);
            break;
        }

        // -----------------------------------------------------------------
        // 173. MG_V_LIGHTHOUSE
        // -----------------------------------------------------------------
        case MG_V_LIGHTHOUSE: {
            // Dark stormy midnight sea sky
            gfx.fillGradientV(0, 64, 6, 10, 28, 16, 26, 56);
            for (int i = 0; i < 14; ++i) {
                gfx.putPixel((i * 53 + 19) % CANVAS_W, 6 + ((i * 23) % 44), C_CREAM);
            }
            // Dark churning night sea (y=64..106)
            gfx.fillGradientV(64, 106, 8, 22, 48, 4, 10, 24);
            for (int x = 0; x < CANVAS_W; x += 24) {
                int wx = x + ((int)(_mgTime * 22.0f) % 24);
                gfx.drawHLine(wx, 70 + ((x / 24) & 1) * 12, 10, rgb565BE(26, 56, 98));
            }

            // Sweeping golden lighthouse beam from lantern (34, 28)!
            float ang  = _m.valueA;
            float half = _m.valueC;
            int bx1 = 34 + (int)(cosf(ang - half) * 245.0f);
            int by1 = 28 + (int)(sinf(ang - half) * 245.0f);
            int bx2 = 34 + (int)(cosf(ang + half) * 245.0f);
            int by2 = 28 + (int)(sinf(ang + half) * 245.0f);
            gfx.fillTriangle(34, 28, bx1, by1, bx2, by2, C_GOLD, true);
            gfx.drawLine(34, 28, 34 + (int)(cosf(ang) * 245.0f), 28 + (int)(sinf(ang) * 245.0f), C_CREAM, 1);

            // Approaching wooden ship! Illuminates bright gold/cream inside the beam!
            float shipAng = atan2f(_m.ey[0] - 28.0f, _m.ex[0] - 34.0f);
            bool lit = (_m.flagA || fabsf(_m.valueA - shipAng) <= _m.valueC);
            int sx = (int)_m.ex[0];
            int sy = (int)(_m.ey[0] + sinf(_mgTime * 4.5f) * 2.0f);
            uint16_t hullCol = lit ? C_WOOD : rgb565BE(22, 34, 58);
            uint16_t sailCol = lit ? C_CREAM : rgb565BE(32, 48, 78);
            uint16_t trimCol = lit ? C_GOLD : rgb565BE(46, 66, 102);

            if (lit) {
                gfx.fillCircleBlend50(sx, sy - 6, 22, C_GOLD);
                if (_outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(sx, sy - 34, "LIGHT!", C_GOLD, C_OUTLINE, 1);
                }
            }
            // Mast & billowing sails
            gfx.drawVLine(sx, sy - 24, 22, trimCol);
            gfx.fillTriangle(sx, sy - 23, sx - 13, sy - 8, sx, sy - 6, sailCol);
            gfx.fillTriangle(sx + 1, sy - 20, sx + 11, sy - 9, sx + 1, sy - 7, sailCol);
            // Ship hull
            gfx.fillRoundedRect(sx - 16, sy - 4, 32, 9, hullCol);
            gfx.fillTriangle(sx - 16, sy - 4, sx - 21, sy - 6, sx - 12, sy + 5, hullCol);
            gfx.drawHLine(sx - 16, sy - 4, 32, trimCol);

            // Rocky cliff + red-and-white striped lighthouse on left!
            gfx.fillTriangle(0, 106, 24, 78, 62, 106, C_STONE_DK);
            gfx.fillRect(24, 34, 20, 50, C_WHITE);
            gfx.fillRect(24, 42, 20, 10, C_CRIMSON);
            gfx.fillRect(24, 62, 20, 10, C_CRIMSON);
            gfx.drawRect(24, 34, 20, 50, C_OUTLINE);
            // Gallery & glowing lantern dome
            gfx.fillRect(20, 32, 28, 4, C_STONE);
            gfx.fillCircle(34, 28, 7, C_GOLD);
            gfx.fillCircle(34, 28, 4, C_WHITE);
            gfx.fillTriangle(24, 23, 34, 14, 44, 23, C_CRIMSON);
            break;
        }

        // -----------------------------------------------------------------
        // 174. MG_V_WATERFALL
        // -----------------------------------------------------------------
        case MG_V_WATERFALL: {
            gfx.fillGradientV(0, 60, 56, 148, 222, 144, 212, 246);
            // Fast rushing river water (x=0..220)
            gfx.fillGradientV(60, 106, 18, 114, 192, 10, 62, 134);
            for (int i = 0; i < 8; ++i) {
                int wx = (int)fmodf(_mgTime * 150.0f + (float)i * 31.0f, 214.0f);
                int wy = 66 + (i * 7) % 34;
                gfx.drawHLine(wx, wy, 14, C_CYAN);
            }

            // Roaring Waterfall abyss on right (x=216..268)!
            gfx.fillRect(216, 62, 52, 44, C_CYAN);
            for (int col = 0; col < 5; ++col) {
                int x = 219 + col * 10;
                int yOff = (int)fmodf(_mgTime * 140.0f + (float)col * 17.0f, 22.0f);
                gfx.fillRect(x, 62 + yOff, 5, 16, C_WHITE);
                gfx.fillRect(x, 62 + ((yOff + 11) % 22), 4, 10, rgb565BE(32, 152, 220));
            }
            // Rising mist clouds at waterfall brink!
            int mBob = (int)(sinf(_mgTime * 14.0f) * 2.0f);
            gfx.fillCircle(222, 95 + mBob, 8, C_WHITE);
            gfx.fillCircle(238, 96 - mBob, 8, C_WHITE);
            gfx.fillCircle(256, 95 + mBob, 8, C_CYAN);
            gfx.drawTextOutlined(216, 44, "FALLS!", C_RED_BRIGHT, C_OUTLINE, 1);

            // Safe wooden dock on left (x=0..48)
            gfx.fillRect(10, 64, 6, 38, C_WOOD_DARK);
            gfx.fillRect(36, 64, 6, 38, C_WOOD_DARK);
            gfx.fillRect(0, 58, 50, 8, C_WOOD);
            gfx.drawHLine(0, 58, 50, C_AMBER);
            gfx.drawTextOutlined(6, 44, "SAFE", C_EMERALD, C_OUTLINE, 1);

            // Red paddling birchbark canoe LEFT!
            int bx = (int)_m.px;
            int bob = (int)(sinf(_mgTime * 12.0f) * 1.5f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_RUN, _mgTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, bx, 72 + bob, 1, true,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            drawWoodBoat(gfx, bx, 74 + bob, true);
            int padX = (_m.actionTimer > 0.0f) ? 14 : -6;
            gfx.drawLine(bx - 2, 71 + bob, bx + padX, 84 + bob, C_GOLD, 2);
            gfx.fillCircle(bx + padX, 85 + bob, 3, C_AMBER);
            break;
        }

        // -----------------------------------------------------------------
        // 175. MG_V_RAINBOW_LEAP
        // -----------------------------------------------------------------
        case MG_V_RAINBOW_LEAP: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Vibrant 6-band rainbow arch spanning sky from left hill to Pot of Gold!
            static const uint16_t RB[6] = {
                C_RED_BRIGHT, C_ORANGE, C_GOLD, C_EMERALD, C_CYAN, C_VIOLET
            };
            for (int b = 0; b < 6; ++b) {
                int r = 84 - b * 3;
                for (int deg = 10; deg <= 170; deg += 4) {
                    float a0 = (float)deg * (SEA_PI / 180.0f);
                    float a1 = (float)(deg + 4) * (SEA_PI / 180.0f);
                    int x0 = 130 - (int)(cosf(a0) * (float)r);
                    int y0 = 92  - (int)(sinf(a0) * ((float)r * 0.72f));
                    int x1 = 130 - (int)(cosf(a1) * (float)r);
                    int y1 = 92  - (int)(sinf(a1) * ((float)r * 0.72f));
                    gfx.drawLine(x0, y0, x1, y1, RB[b], 2);
                }
            }

            // Shimmering cast-iron Pot of Gold on right hill (214, 86)!
            gfx.fillCircleBlend50(214, 80, 20, C_GOLD);
            // Overflowing gold coins
            for (int c = -10; c <= 10; c += 5) {
                gfx.fillCircle(214 + c, 74 - ((c == 0) ? 3 : 0), 4, C_GOLD);
                gfx.putPixel(213 + c, 73, C_WHITE);
            }
            gfx.fillRoundedRect(198, 76, 32, 16, C_NIGHT);
            gfx.drawRect(198, 76, 32, 16, C_STONE);
            gfx.fillRect(195, 75, 38, 4, C_STONE_DK);
            gfx.drawHLine(196, 75, 36, C_GOLD);

            // Live dotted trajectory preview while charging!
            if (_m.step == 0 && _m.flagA) {
                float landX = 112.0f + _m.valueA * 150.0f;
                float peakH = 26.0f + _m.valueA * 48.0f;
                bool sweet  = (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD);
                for (int s = 1; s <= 9; ++s) {
                    float t  = (float)s * 0.1f;
                    int tx   = (int)(38.0f + (landX - 38.0f) * t);
                    int ty   = (int)(86.0f - 4.0f * peakH * t * (1.0f - t));
                    gfx.fillCircle(tx, ty, 2, sweet ? C_GOLD : C_WHITE);
                }
            }

            // Power Sweet-Spot Meter top-left!
            MgScenes::drawSweetMeter(gfx, 14, 16, 98, 12, _m.valueA, _m.valueC, _m.valueD);
            gfx.drawTextOutlined(14, 30, _m.flagA ? "RELEASE IN GOLD!" : "HOLD TO CHARGE!", C_GOLD, C_OUTLINE, 1);

            // Red crouching during charge, leaping over rainbow in flight!
            int crouch = (_m.step == 0 && _m.flagA) ? 3 : 0;
            AnimId rAnim = (_m.step == 1) ? ANIM_SPECIAL : ANIM_IDLE;
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py + crouch, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        default: break;
    }
}
