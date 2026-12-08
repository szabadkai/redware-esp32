#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//  STAGE 16: 9-BIT RETRO VOL.2 (IDs 176..187 — 12 Neon 8-Bit Microgames!)
// =========================================================================

static constexpr float RETRO2_PI  = 3.14159265f;
static constexpr float RETRO2_TAU = 6.28318530f;

static float wrapAngleRad(float a) {
    while (a >  RETRO2_PI) a -= RETRO2_TAU;
    while (a < -RETRO2_PI) a += RETRO2_TAU;
    return a;
}

// Helper: draw beveled 8-bit Tetris cell (12x12)
static void drawTetrisCell(GfxCanvas& gfx, int x, int y, uint16_t col) {
    gfx.fillRect(x + 1, y + 1, 10, 10, col);
    gfx.drawHLine(x + 1, y + 1, 10, C_WHITE);
    gfx.drawVLine(x + 1, y + 1, 10, C_WHITE);
    gfx.drawRect(x, y, 12, 12, C_OUTLINE);
}

// Helper: draw 8-bit Slot Reel symbol (0=BOMB, 1=SKULL, 2=CROWN) centered at (cx, cy)
static void drawSlotSymbol(GfxCanvas& gfx, int cx, int cy, int sym, float t) {
    if (cy < 28 || cy > 80) return;
    if (sym == 0) {
        // 8-bit BOMB
        gfx.fillCircle(cx, cy + 2, 10, rgb565BE(34, 34, 48));
        gfx.drawCircle(cx, cy + 2, 10, C_RED_BRIGHT);
        gfx.fillRect(cx - 3, cy - 10, 6, 4, C_STONE);
        gfx.drawLine(cx + 2, cy - 10, cx + 8, cy - 13, C_AMBER, 1);
        uint16_t spCol = (((int)(t * 16.0f) & 1) == 0) ? C_GOLD : C_RED_BRIGHT;
        gfx.fillCircle(cx + 9, cy - 13, 2, spCol);
        gfx.fillRect(cx - 5, cy - 2, 3, 3, C_WHITE);
        gfx.drawTextOutlined(cx + 15, cy - 3, "BOMB", C_RED_BRIGHT, C_OUTLINE, 1);
    } else if (sym == 1) {
        // 8-bit SKULL
        gfx.fillRoundedRect(cx - 9, cy - 9, 18, 13, C_CREAM);
        gfx.fillRect(cx - 6, cy + 4, 12, 5, C_CREAM);
        gfx.drawRect(cx - 9, cy - 9, 18, 13, C_VIOLET);
        gfx.fillRect(cx - 6, cy - 4, 4, 4, C_BLACK);
        gfx.fillRect(cx + 2, cy - 4, 4, 4, C_BLACK);
        gfx.putPixel(cx, cy + 1, C_BLACK);
        gfx.drawVLine(cx - 3, cy + 5, 4, C_BLACK);
        gfx.drawVLine(cx,     cy + 5, 4, C_BLACK);
        gfx.drawVLine(cx + 3, cy + 5, 4, C_BLACK);
        gfx.drawTextOutlined(cx + 15, cy - 3, "SKULL", C_VIOLET, C_OUTLINE, 1);
    } else {
        // 8-bit GOLDEN CROWN (JACKPOT!)
        gfx.fillCircleBlend50(cx, cy, 13, C_GOLD);
        gfx.fillRect(cx - 11, cy, 22, 8, C_GOLD);
        gfx.fillTriangle(cx - 11, cy, cx - 12, cy - 9, cx - 4, cy, C_GOLD);
        gfx.fillTriangle(cx - 4,  cy, cx,      cy - 12, cx + 4, cy, C_GOLD);
        gfx.fillTriangle(cx + 4,  cy, cx + 12, cy - 9, cx + 11, cy, C_GOLD);
        gfx.drawRect(cx - 11, cy, 22, 8, C_AMBER);
        gfx.fillCircle(cx,     cy + 4, 2, C_CRIMSON);
        gfx.fillCircle(cx - 6, cy + 4, 1, C_CYAN);
        gfx.fillCircle(cx + 6, cy + 4, 1, C_EMERALD);
        gfx.putPixel(cx, cy - 12, C_WHITE);
        gfx.drawTextOutlined(cx + 15, cy - 3, "CROWN", C_GOLD, C_OUTLINE, 1);
    }
}

bool RedWareGame::initStageRetro2() {
    switch (_curMg) {
        // 176. MG_E_TETRIS_SLOT
        case MG_E_TETRIS_SLOT: {
            _cmdText    = "SLOT BLOCK!";
            _hintText   = "TAP ABOVE T-GAP!";
            _mgDuration = 4.3f / _speedMult;
            // Well: x=74..194 (10 cols * 12px). T-slot center col in [2..7]
            int slotCol = 2 + (int)(esp_random() % 6u);
            _m.count    = slotCol;
            float tgtX  = 74.0f + (float)slotCol * 12.0f + 6.0f;
            bool startL = (slotCol >= 5);
            _m.px       = startL ? 92.0f : 176.0f; // Center of T-piece
            _m.py       = 24.0f;
            float spd   = (112.0f + _diffLevel * 20.0f) * _speedMult;
            _m.pvx      = startL ? spd : -spd;
            _m.valueA   = tgtX;
            _m.valueB   = 10.5f - (_diffLevel - 1) * 1.5f; // Alignment tol
            _m.step     = 0; // 0=gliding, 1=slam-dropping
            _m.flagA    = false; // aligned win lock
            return true;
        }
        // 177. MG_E_ASTEROID_ZAP
        case MG_E_ASTEROID_ZAP: {
            _cmdText    = "ZAP ROCK!";
            _hintText   = "TAP WHEN AIMED AT ROCK!";
            _mgDuration = 4.3f / _speedMult;
            // Spawn pixel asteroid at crisp visible perimeter spot!
            bool right  = (esp_random() & 1u) == 0u;
            _m.ex[0]    = right ? randf(212.0f, 240.0f) : randf(28.0f, 56.0f);
            _m.ey[0]    = randf(20.0f, 88.0f);
            float dx    = (float)CANVAS_CX - _m.ex[0];
            float dy    = 54.0f - _m.ey[0];
            float dist  = sqrtf(dx * dx + dy * dy);
            float spd   = (20.0f + _diffLevel * 4.0f) * _speedMult;
            _m.evx[0]   = (dx / dist) * spd;
            _m.evy[0]   = (dy / dist) * spd;

            float rockAng = atan2f(_m.ey[0] - 54.0f, _m.ex[0] - (float)CANVAS_CX);
            _m.valueA   = wrapAngleRad(rockAng + 2.4f); // Ship angle starts away from rock!
            float rotSp = (2.55f + _diffLevel * 0.42f) * _speedMult;
            _m.valueB   = ((esp_random() & 1u) ? rotSp : -rotSp);
            _m.valueC   = 0.27f - (_diffLevel - 1) * 0.038f; // Aim angle tol (rad)
            _m.count    = 2; // 2 laser bolts
            _m.cooldown = 0.0f;
            _m.actionTimer = 0.0f;
            _m.flagA    = false; // Asteroid destroyed
            return true;
        }
        // 178. MG_E_SNAKE_APPLE
        case MG_E_SNAKE_APPLE: {
            _cmdText    = "TURN UP!";
            _hintText   = "TAP UNDER THE APPLE!";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 28.0f;
            _m.py       = 82.0f;
            _m.pvx      = (86.0f + _diffLevel * 18.0f) * _speedMult;
            _m.pvy      = 0.0f;
            _m.ex[0]    = randf(124.0f, 206.0f); // Glowing red apple X
            _m.ey[0]    = 24.0f;
            for (int i = 1; i < 8; ++i) {
                _m.ex[i] = _m.px - (float)i * 7.0f;
                _m.ey[i] = _m.py;
            }
            _m.valueA   = 13.5f - (_diffLevel - 1) * 2.0f; // Turn alignment tol
            _m.timerA   = 0.0f; // Segment trail spacing accumulator
            _m.step     = 0;    // 0=moving right, 1=turned up
            _m.flagA    = false; // Apple eaten
            return true;
        }
        // 179. MG_E_MISSILE_SAVE
        case MG_E_MISSILE_SAVE: {
            _cmdText    = "INTERCEPT!";
            _hintText   = "TAP WHEN CROSSHAIR LOCKS!";
            _mgDuration = 4.3f / _speedMult;
            _m.valueB   = 0.02f; // Enemy missile progress 0..1 along (22,14)->(214,84)
            _m.valueD   = (0.28f + _diffLevel * 0.035f) * _speedMult; // Missile progress/s
            _m.valueA   = 0.86f; // Sweeping crosshair progress 0.12..0.90
            _m.valueC   = -(0.84f + _diffLevel * 0.18f) * _speedMult; // Crosshair sweep/s
            _m.count    = 2;     // 2 interceptor blasts
            _m.cooldown = 0.0f;
            _m.actionTimer = 0.0f;
            _m.flagA    = false; // Missile destroyed
            return true;
        }
        // 180. MG_E_MOTO_WHEELIE
        case MG_E_MOTO_WHEELIE: {
            _cmdText    = "RAMP JUMP!";
            _hintText   = "TAP ON LAUNCH RAMP!";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 18.0f;
            _m.py       = 84.0f;
            _m.pvx      = 92.0f + _diffLevel * 14.0f; // Simulated with dtSim
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.step     = 0; // 0=driving, 1=launched over canyon, 2=canyon fall
            _m.valueA   = 90.0f + (_diffLevel - 1) * 6.0f; // Sweet ramp start X (90,96,102)
            _m.flagA    = false; // Boosted good jump
            return true;
        }
        // 181. MG_E_DIG_TUNNEL
        case MG_E_DIG_TUNNEL: {
            _cmdText       = "DIG FAST!";
            _hintText      = "MASH TO TUNNEL SAFE!";
            _mgDuration    = 4.3f / (0.72f + 0.28f * _speedMult);
            _m.px          = 78.0f;
            _m.pvx         = 0.0f;
            _m.ex[0]       = 14.0f; // Chasing pixel boulder X
            _m.evx[0]      = (34.0f + _diffLevel * 6.5f) * (0.76f + 0.24f * _speedMult);
            _m.targetCount = 7 + (_diffLevel - 1) * 2; // 7, 9, 11 taps
            _m.count       = 0;
            _m.valueA      = 0.0f; // Boulder spin angle
            _m.actionTimer = 0.0f;
            return true;
        }
        // 182. MG_E_PUNCH_OUT
        case MG_E_PUNCH_OUT: {
            _cmdText    = "KO COUNTER!";
            _hintText   = "WAIT FOR GOLD FLASH -> TAP";
            _mgDuration = 4.4f / _speedMult;
            _m.step     = 0; // 0=bobbing guard, 1=GOLD FLASH!, 2=KO!, 3=WOLF PUNCHED!
            _m.timerA   = randf(0.85f, 1.80f) / _speedMult;
            _m.timerB   = (0.76f - (_diffLevel - 1) * 0.14f) / (0.82f + 0.18f * _speedMult);
            return true;
        }
        // 183. MG_E_GALAGA_SWOOP
        case MG_E_GALAGA_SWOOP: {
            _cmdText    = "VAPORIZE!";
            _hintText   = "TAP IN TARGET ZONE!";
            _mgDuration = 4.3f / _speedMult;
            bool left   = (esp_random() & 1u) == 0u;
            _m.valueA   = left ? -1.65f : 1.65f; // Parametric figure-8 phase
            float spd   = (1.16f + _diffLevel * 0.22f) * _speedMult;
            _m.valueB   = left ? spd : -spd;
            _m.valueC   = 23.0f - (_diffLevel - 1) * 2.8f; // Target half-width
            _m.step     = 0; // 0=ready, 1=twin lasers firing
            _m.ey[1]    = 80.0f;
            _m.cooldown = 0.0f;
            _m.flagA    = false; // Bug vaporized
            return true;
        }
        // 184. MG_E_ELEVATOR_STOP
        case MG_E_ELEVATOR_STOP: {
            _cmdText    = "FLOOR 3!!";
            _hintText   = "TAP AT GLOWING FL 3!";
            _mgDuration = 4.3f / _speedMult;
            _m.py       = 90.0f; // Starts at Floor 1 (y=90); Floor 3 is y=54; Floor 5 is y=18
            _m.pvy      = -(82.0f + _diffLevel * 20.0f) * _speedMult;
            _m.valueA   = 11.5f - (_diffLevel - 1) * 1.8f; // Floor 3 tol
            _m.flagA    = false; // Stopped
            return true;
        }
        // 185. MG_E_COIN_BLOCK
        case MG_E_COIN_BLOCK: {
            _cmdText    = "BONK ? BOX!";
            _hintText   = "TAP RIGHT UNDER ? BLOCK!";
            _mgDuration = 4.3f / _speedMult;
            _m.px       = 22.0f;
            _m.py       = 90.0f;
            _m.pvx      = 80.0f + _diffLevel * 14.0f; // Simulated with dtSim
            _m.pvy      = 0.0f;
            _m.onGround = true;
            _m.ex[0]    = 158.0f; // ? block center X
            _m.ey[0]    = 46.0f;  // ? block center Y
            _m.valueA   = 19.0f - (_diffLevel - 1) * 2.2f; // Bonk X tol
            _m.flagA    = false;  // Coin popped out!
            _m.actionTimer = 0.0f; // Block bounce timer
            return true;
        }
        // 186. MG_E_LASER_GATE
        case MG_E_LASER_GATE: {
            _cmdText    = "CROSS GATE!";
            _hintText   = "HOLD WHEN LASER IS OFF!";
            _mgDuration = 4.5f / _speedMult;
            _m.px       = 34.0f;
            _m.step     = 1; // 1=LASER ON, 0=LASER OFF
            _m.timerA   = randf(0.58f, 0.98f) / _speedMult;
            _m.flagA    = false; // Warning flicker right before ON
            return true;
        }
        // 187. MG_E_BONUS_CHEST
        case MG_E_BONUS_CHEST: {
            _cmdText    = "STOP CROWN!";
            _hintText   = "TAP ON GOLDEN CROWN!";
            _mgDuration = 4.3f / _speedMult;
            _m.valueA   = randf(0.15f, 1.15f); // 0=BOMB, 1=SKULL, 2=CROWN
            _m.valueB   = (1.55f + (_diffLevel - 1) * 0.32f) * (0.78f + 0.22f * _speedMult);
            _m.valueC   = 0.42f - (_diffLevel - 1) * 0.035f; // Crown stop tol
            _m.flagA    = false; // Lever pulled / stopped
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateStageRetro2(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 176. MG_E_TETRIS_SLOT
        // -----------------------------------------------------------------
        case MG_E_TETRIS_SLOT: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (_m.px < 92.0f)  { _m.px = 92.0f;  _m.pvx =  fabsf(_m.pvx); }
                if (_m.px > 176.0f) { _m.px = 176.0f; _m.pvx = -fabsf(_m.pvx); }

                if (_mgTime > 0.16f && in.justPressed) {
                    _m.step = 1;
                    if (fabsf(_m.px - _m.valueA) <= _m.valueB) {
                        _m.px    = _m.valueA;
                        _m.flagA = true;
                    } else {
                        _m.flagA = false;
                    }
                    addShake(2.0f);
                }
            } else if (_m.step == 1) {
                _m.py += 470.0f * _speedMult * dt;
                float stopY = _m.flagA ? 72.0f : 56.0f;
                if (_m.py >= stopY) {
                    _m.py = stopY;
                    if (_m.flagA) {
                        addHitstop(0.07f);
                        addShake(4.5f);
                        addFlash(C_CYAN, 0.07f);
                        spawnBurst(_m.valueA, 84.0f, 36, C_VIOLET, C_GOLD, 55.0f, 165.0f, true, 2);
                        resolveOutcome(true, "LINE CLEAR!");
                    } else {
                        addShake(4.5f);
                        spawnBurst(_m.px, 64.0f, 20, C_CRIMSON, C_VIOLET, 35.0f, 110.0f, true, 2);
                        resolveOutcome(false, "MISALIGNED!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOP OUT!");
            break;
        }

        // -----------------------------------------------------------------
        // 177. MG_E_ASTEROID_ZAP
        // -----------------------------------------------------------------
        case MG_E_ASTEROID_ZAP: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            _m.valueA = wrapAngleRad(_m.valueA + _m.valueB * dt);
            _m.ex[0] += _m.evx[0] * dt;
            _m.ey[0] += _m.evy[0] * dt;

            float dx   = _m.ex[0] - (float)CANVAS_CX;
            float dy   = _m.ey[0] - 54.0f;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist <= 15.0f) {
                spawnBurst((float)CANVAS_CX, 54.0f, 32, C_ORANGE, C_RED_BRIGHT, 50.0f, 150.0f, false, 2);
                resolveOutcome(false, "SHIP HIT!!");
                return;
            }

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && _m.count > 0 && in.justPressed) {
                _m.count--;
                _m.actionTimer = 0.18f;
                _m.valueD      = _m.valueA; // Fired laser angle snapshot
                _m.cooldown    = 0.22f / _speedMult;
                addShake(2.2f);
                float rockAng = atan2f(dy, dx);
                if (fabsf(wrapAngleRad(_m.valueA - rockAng)) <= _m.valueC) {
                    _m.flagA = true;
                    addHitstop(0.07f);
                    addShake(4.5f);
                    spawnBurst(_m.ex[0], _m.ey[0], 36, C_GOLD, C_CYAN, 55.0f, 165.0f, false, 2);
                    resolveOutcome(true, "BLASTED!!");
                    return;
                }
                if (_m.count <= 0) {
                    resolveOutcome(false, "OUT OF SHOTS!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 178. MG_E_SNAKE_APPLE
        // -----------------------------------------------------------------
        case MG_E_SNAKE_APPLE: {
            float prevX = _m.px, prevY = _m.py;
            _m.px += _m.pvx * dt;
            _m.py += _m.pvy * dt;

            _m.timerA += fabsf(_m.px - prevX) + fabsf(_m.py - prevY);
            if (_m.timerA >= 7.0f) {
                _m.timerA -= 7.0f;
                for (int i = 7; i > 1; --i) {
                    _m.ex[i] = _m.ex[i - 1];
                    _m.ey[i] = _m.ey[i - 1];
                }
                _m.ex[1] = prevX;
                _m.ey[1] = prevY;
            }

            if (_m.step == 0) {
                if (_mgTime > 0.14f && in.justPressed) {
                    _m.step = 1;
                    if (fabsf(_m.px - _m.ex[0]) <= _m.valueA) {
                        _m.px = _m.ex[0]; // Crisp corner snap when inside turn window!
                    }
                    _m.pvx = 0.0f;
                    _m.pvy = -(136.0f + _diffLevel * 18.0f) * _speedMult;
                    spawnBurst(_m.px, _m.py, 8, C_EMERALD, C_GOLD, 20.0f, 65.0f, false, 1);
                }
                if (_m.px >= 254.0f) {
                    spawnBurst(254.0f, _m.py, 22, C_CRIMSON, C_EMERALD, 35.0f, 110.0f, false, 2);
                    resolveOutcome(false, "WALL BONK!");
                    return;
                }
            } else if (_m.step == 1) {
                if (fabsf(_m.px - _m.ex[0]) <= _m.valueA && _m.py <= _m.ey[0] + 7.0f) {
                    _m.flagA = true;
                    addHitstop(0.07f);
                    spawnBurst(_m.ex[0], _m.ey[0], 30, C_RED_BRIGHT, C_GOLD, 45.0f, 140.0f, false, 2);
                    resolveOutcome(true, "YUM! +100");
                    return;
                }
                if (_m.py <= 11.0f) {
                    spawnBurst(_m.px, 11.0f, 22, C_CRIMSON, C_EMERALD, 35.0f, 110.0f, false, 2);
                    resolveOutcome(false, "MISSED APPLE!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // -----------------------------------------------------------------
        // 179. MG_E_MISSILE_SAVE
        // -----------------------------------------------------------------
        case MG_E_MISSILE_SAVE: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            _m.valueB += _m.valueD * dt;
            _m.valueA += _m.valueC * dt;
            if (_m.valueA < 0.12f) { _m.valueA = 0.12f; _m.valueC =  fabsf(_m.valueC); }
            if (_m.valueA > 0.90f) { _m.valueA = 0.90f; _m.valueC = -fabsf(_m.valueC); }

            float mx = 22.0f + _m.valueB * 192.0f;
            float my = 14.0f + _m.valueB * 70.0f;
            float cx = 22.0f + _m.valueA * 192.0f;
            float cy = 14.0f + _m.valueA * 70.0f;

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && _m.count > 0 && in.justPressed) {
                _m.count--;
                _m.ex[1]       = cx;
                _m.ey[1]       = cy;
                _m.actionTimer = 0.24f;
                _m.cooldown    = 0.22f / _speedMult;
                addShake(3.0f);
                float dx  = cx - mx;
                float dy  = cy - my;
                float tol = 18.0f - (_diffLevel - 1) * 2.5f;
                if (sqrtf(dx * dx + dy * dy) <= tol) {
                    _m.flagA = true;
                    addHitstop(0.08f);
                    addFlash(C_GOLD, 0.07f);
                    spawnBurst(mx, my, 36, C_CYAN, C_GOLD, 55.0f, 165.0f, false, 2);
                    resolveOutcome(true, "SAVED HOME!");
                    return;
                }
                if (_m.count <= 0) {
                    resolveOutcome(false, "NO MISSILES!");
                    return;
                }
            }

            if (_m.valueB >= 0.96f) {
                spawnBurst(214.0f, 82.0f, 38, C_RED_BRIGHT, C_ORANGE, 55.0f, 165.0f, true, 2);
                resolveOutcome(false, "COTTAGE HIT!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 180. MG_E_MOTO_WHEELIE
        // -----------------------------------------------------------------
        case MG_E_MOTO_WHEELIE: {
            float dtSim = dt * _speedMult;
            _m.px += _m.pvx * dtSim;

            if (_m.step == 0) {
                // Track & ramp floor height
                if (_m.onGround) {
                    if (_m.px < 92.0f) {
                        _m.py = 84.0f;
                    } else if (_m.px <= 132.0f) {
                        _m.py = 84.0f - (_m.px - 92.0f) * 0.5f; // Slopes up to y=64
                    } else {
                        // Drove off ramp without jumping!
                        _m.step     = 2;
                        _m.onGround = false;
                        _m.pvy      = -18.0f;
                        _m.pvx      = 72.0f;
                    }
                } else {
                    // Premature early track hop
                    _m.pvy += 580.0f * dtSim;
                    _m.py  += _m.pvy * dtSim;
                    float floorY = (_m.px < 92.0f) ? 84.0f : ((_m.px <= 132.0f) ? (84.0f - (_m.px - 92.0f) * 0.5f) : 112.0f);
                    if (_m.py >= floorY && _m.px <= 132.0f) {
                        _m.py = floorY; _m.pvy = 0.0f; _m.onGround = true;
                    } else if (_m.px > 132.0f) {
                        _m.step = 2;
                    }
                }

                if (_mgTime > 0.14f && in.justPressed && _m.onGround) {
                    if (_m.px >= _m.valueA && _m.px <= 134.0f) {
                        // EPIC RAMP WHEELIE LAUNCH!
                        _m.step     = 1;
                        _m.flagA    = true;
                        _m.onGround = false;
                        _m.pvx      = 128.0f;
                        _m.pvy      = -168.0f;
                        addShake(2.6f);
                        spawnBurst(_m.px - 8.0f, _m.py, 16, C_GOLD, C_CYAN, 30.0f, 95.0f, true, 2);
                    } else {
                        // Early hop before the launch ramp!
                        _m.onGround = false;
                        _m.pvy      = -112.0f;
                        spawnBurst(_m.px, _m.py, 6, C_CYAN, C_WHITE, 18.0f, 52.0f, true, 1);
                    }
                }
            } else if (_m.step == 1) {
                _m.pvy += 400.0f * dtSim;
                _m.py  += _m.pvy * dtSim;
                if ((esp_random() % 2u) == 0u) {
                    spawnBurst(_m.px - 10.0f, _m.py, 1, C_CYAN, C_GOLD, 12.0f, 34.0f, false, 1);
                }
                if (_m.px >= 192.0f && _m.py >= 82.0f) {
                    _m.py = 84.0f;
                    addHitstop(0.06f);
                    addShake(3.5f);
                    spawnBurst(_m.px, 84.0f, 30, C_EMERALD, C_GOLD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "RAD JUMP!!");
                    return;
                }
            } else {
                // Falling into neon canyon pit!
                _m.pvy += 520.0f * dtSim;
                _m.py  += _m.pvy * dtSim;
                if (_m.py >= 98.0f) {
                    spawnBurst(_m.px, 98.0f, 28, C_RED_BRIGHT, C_ORANGE, 45.0f, 135.0f, true, 2);
                    resolveOutcome(false, "CANYON WIPE!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 181. MG_E_DIG_TUNNEL
        // -----------------------------------------------------------------
        case MG_E_DIG_TUNNEL: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.count++;
                float impulse = (148.0f / (float)_m.targetCount) * 4.5f;
                _m.pvx = clampf(_m.pvx + impulse, 0.0f, 250.0f);
                _m.actionTimer = 0.16f;
                addShake(1.4f);
                spawnBurst(_m.px + 8.0f, 60.0f, 7, C_ORANGE, C_GOLD, 24.0f, 74.0f, true, 2);
            }

            float drag = clampf(4.5f * dt, 0.0f, 0.9f);
            _m.pvx -= _m.pvx * drag;
            _m.px  += _m.pvx * dt;

            // Rolling pixel boulder chases behind!
            _m.ex[0]  += _m.evx[0] * dt;
            _m.valueA += _m.evx[0] * 0.11f * dt;

            if (_m.ex[0] + 12.0f >= _m.px - 7.0f) {
                spawnBurst(_m.px, 60.0f, 28, C_STONE, C_CRIMSON, 45.0f, 140.0f, true, 2);
                resolveOutcome(false, "SQUASHED!!");
                return;
            }
            if (_m.px >= 214.0f) {
                _m.px = 218.0f;
                addHitstop(0.06f);
                spawnBurst(230.0f, 60.0f, 32, C_EMERALD, C_GOLD, 50.0f, 145.0f, true, 2);
                resolveOutcome(true, "SAFE EXIT!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "BURIED!!");
            break;
        }

        // -----------------------------------------------------------------
        // 182. MG_E_PUNCH_OUT
        // -----------------------------------------------------------------
        case MG_E_PUNCH_OUT: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                if (_mgTime > 0.16f && in.justPressed) {
                    addShake(4.5f);
                    resolveOutcome(false, "BLOCKED!!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step = 1; // BRIGHT GOLD FLASH TELEGRAPH!
                    addFlash(C_GOLD, 0.06f);
                    spawnBurst((float)CANVAS_CX, 34.0f, 16, C_GOLD, C_WHITE, 35.0f, 110.0f, false, 2);
                }
            } else if (_m.step == 1) {
                _m.timerB -= dt;
                if (in.justPressed) {
                    _m.step = 2; // KO UPPERCUT!
                    addHitstop(0.09f);
                    addShake(6.0f);
                    addFlash(C_WHITE, 0.08f);
                    spawnBurst((float)CANVAS_CX, 44.0f, 38, C_GOLD, C_CYAN, 60.0f, 175.0f, true, 2);
                    resolveOutcome(true, "KO UPPERCUT!");
                    return;
                }
                if (_m.timerB <= 0.0f) {
                    _m.step = 3; // WOLF SMASH!
                    addShake(7.0f);
                    spawnBurst((float)CANVAS_CX, 64.0f, 30, C_CRIMSON, C_ORANGE, 50.0f, 155.0f, true, 2);
                    resolveOutcome(false, "KNOCKED OUT!");
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "BELL RANG!");
            break;
        }

        // -----------------------------------------------------------------
        // 183. MG_E_GALAGA_SWOOP
        // -----------------------------------------------------------------
        case MG_E_GALAGA_SWOOP: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            _m.valueA += _m.valueB * dt;

            float bx = (float)CANVAS_CX + sinf(_m.valueA) * 100.0f;
            float by = 44.0f + sinf(_m.valueA * 2.0f) * 18.0f;

            if (_m.step == 0) {
                if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                    _m.step  = 1;
                    _m.ey[1] = 80.0f;
                    addShake(1.8f);
                    spawnBurst((float)CANVAS_CX, 80.0f, 8, C_CYAN, C_WHITE, 25.0f, 70.0f, false, 1);
                }
            } else if (_m.step == 1) {
                _m.ey[1] -= 760.0f * _speedMult * dt;
                if (_m.ey[1] <= by + 11.0f && _m.ey[1] >= by - 14.0f) {
                    if (fabsf(bx - (float)CANVAS_CX) <= _m.valueC + 4.0f) {
                        _m.flagA = true;
                        addHitstop(0.07f);
                        addShake(4.2f);
                        spawnBurst(bx, by, 36, C_CYAN, C_GOLD, 55.0f, 165.0f, false, 2);
                        resolveOutcome(true, "VAPORIZED!");
                        return;
                    }
                }
                if (_m.ey[1] < 4.0f) {
                    _m.step     = 0;
                    _m.cooldown = 0.25f / _speedMult;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "BUG ESCAPED!");
            break;
        }

        // -----------------------------------------------------------------
        // 184. MG_E_ELEVATOR_STOP
        // -----------------------------------------------------------------
        case MG_E_ELEVATOR_STOP: {
            if (!_m.flagA) {
                _m.py += _m.pvy * dt;
                if (_m.py < 18.0f) { _m.py = 18.0f; _m.pvy =  fabsf(_m.pvy); }
                if (_m.py > 90.0f) { _m.py = 90.0f; _m.pvy = -fabsf(_m.pvy); }

                if (_mgTime > 0.16f && in.justPressed) {
                    _m.flagA = true;
                    addShake(2.5f);
                    if (fabsf(_m.py - 54.0f) <= _m.valueA) {
                        _m.py = 54.0f;
                        addHitstop(0.06f);
                        spawnBurst((float)CANVAS_CX, 54.0f, 30, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                        resolveOutcome(true, "DING! FL 3!");
                    } else {
                        spawnBurst((float)CANVAS_CX, _m.py, 20, C_CRIMSON, C_AMBER, 35.0f, 105.0f, true, 2);
                        resolveOutcome(false, "WRONG FLOOR!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "MISSED STOP!");
            break;
        }

        // -----------------------------------------------------------------
        // 185. MG_E_COIN_BLOCK
        // -----------------------------------------------------------------
        case MG_E_COIN_BLOCK: {
            float dtSim = dt * _speedMult;
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            _m.px += _m.pvx * dtSim;

            if (_mgTime > 0.14f && in.justPressed && _m.onGround) {
                _m.onGround = false;
                _m.pvy      = -255.0f;
                spawnBurst(_m.px, 90.0f, 8, C_GOLD, C_WHITE, 20.0f, 65.0f, true, 1);
            }

            if (!_m.onGround) {
                _m.pvy += 760.0f * dtSim;
                _m.py  += _m.pvy * dtSim;

                // Head-bonk check against bottom of ? block (ey[0] = 46, bottom = 56)
                if (!_m.flagA && _m.pvy < 0.0f && _m.py <= 74.0f && _m.py >= 52.0f) {
                    if (fabsf(_m.px - _m.ex[0]) <= _m.valueA) {
                        _m.flagA       = true;
                        _m.actionTimer = 0.24f;
                        _m.pvy         = 65.0f; // Crisp rebound off block!
                        addHitstop(0.07f);
                        addShake(3.8f);
                        spawnBurst(_m.ex[0], 28.0f, 34, C_GOLD, C_AMBER, 50.0f, 155.0f, true, 2);
                        resolveOutcome(true, "COIN +1UP!");
                        return;
                    }
                }

                if (_m.py >= 90.0f) {
                    _m.py       = 90.0f;
                    _m.pvy      = 0.0f;
                    _m.onGround = true;
                }
            }

            if (_m.px >= 236.0f) {
                resolveOutcome(false, "MISSED ? BOX!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 186. MG_E_LASER_GATE
        // -----------------------------------------------------------------
        case MG_E_LASER_GATE: {
            _m.timerA -= dt;
            _m.flagA   = (_m.step == 0 && _m.timerA < 0.22f / _speedMult);

            if (_m.timerA <= 0.0f) {
                if (_m.step == 1) {
                    _m.step   = 0; // LASER OFF! SAFE!
                    _m.timerA = (0.94f - (_diffLevel - 1) * 0.14f) / _speedMult;
                } else {
                    _m.step   = 1; // LASER ON! DANGER!
                    _m.timerA = (0.72f + (_diffLevel - 1) * 0.08f) / _speedMult;
                    addShake(1.6f);
                }
            }

            if (in.down) {
                _m.px += 112.0f * _speedMult * dt;
            }

            if (_m.step == 1 && fabsf(_m.px - (float)CANVAS_CX) < 12.0f) {
                spawnBurst((float)CANVAS_CX, 74.0f, 30, C_RED_BRIGHT, C_WHITE, 50.0f, 150.0f, false, 2);
                resolveOutcome(false, "ZAPPED!!");
                return;
            }
            if (_m.px >= 210.0f) {
                addHitstop(0.06f);
                spawnBurst(226.0f, 74.0f, 30, C_EMERALD, C_CYAN, 45.0f, 140.0f, true, 2);
                resolveOutcome(true, "GATE CLEAR!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        // -----------------------------------------------------------------
        // 187. MG_E_BONUS_CHEST
        // -----------------------------------------------------------------
        case MG_E_BONUS_CHEST: {
            if (!_m.flagA) {
                _m.valueA = fmodf(_m.valueA + _m.valueB * dt, 3.0f);

                if (_mgTime > 0.16f && in.justPressed) {
                    _m.flagA = true;
                    float distCrown = fabsf(fmodf(_m.valueA - 2.0f + 4.5f, 3.0f) - 1.5f);
                    if (distCrown <= _m.valueC) {
                        _m.valueA = 2.0f; // Lock CROWN dead center!
                        addHitstop(0.08f);
                        addShake(4.2f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst((float)CANVAS_CX, 54.0f, 38, C_GOLD, C_CYAN, 55.0f, 170.0f, true, 2);
                        resolveOutcome(true, "JACKPOT!!");
                    } else {
                        int landed = ((int)floorf(_m.valueA + 0.5f)) % 3;
                        if (landed == 2) landed = 0; // Guard edge case
                        _m.valueA = (float)landed;
                        addShake(5.5f);
                        spawnBurst((float)CANVAS_CX, 54.0f, 26, C_CRIMSON, C_VIOLET, 45.0f, 140.0f, true, 2);
                        resolveOutcome(false, (landed == 0) ? "KABOOM!!" : "SKULL BOO!");
                    }
                    return;
                }
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageRetro2(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 176. MG_E_TETRIS_SLOT
        // -----------------------------------------------------------------
        case MG_E_TETRIS_SLOT: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Neon cyan Tetris playfield walls (well x=74..194, y=10..96)
            gfx.fillRect(72, 10, 2, 88, C_CYAN);
            gfx.fillRect(194, 10, 2, 88, C_CYAN);
            gfx.fillRect(72, 96, 124, 3, C_CYAN);
            // Retro side score readouts
            gfx.drawText(12, 22, "LEVEL", C_CYAN, 1, false);
            char lvBuf[16];
            snprintf(lvBuf, sizeof(lvBuf), "0%d", _diffLevel);
            gfx.drawText(20, 33, lvBuf, C_GOLD, 2, false);
            gfx.drawText(204, 22, "LINES", C_CYAN, 1, false);
            gfx.drawText(208, 33, (_outcome == Outcome::WON) ? "02" : "00", C_EMERALD, 2, false);

            // Bottom 2 packed rows with matching T-shaped gap at slotCol!
            static const uint16_t ROW_COLS[5] = { C_CYAN, C_EMERALD, C_GOLD, C_RED_BRIGHT, C_AMBER };
            int sc = _m.count;
            bool cleared = (_outcome == Outcome::WON);
            if (!cleared) {
                for (int c = 0; c < 10; ++c) {
                    int cx = 74 + c * 12;
                    // Bottom row (y=84): missing only c == sc
                    if (c != sc) drawTetrisCell(gfx, cx, 84, ROW_COLS[c % 5]);
                    // Second row (y=72): missing sc-1, sc, sc+1
                    if (c < sc - 1 || c > sc + 1) drawTetrisCell(gfx, cx, 72, ROW_COLS[(c + 2) % 5]);
                }
            } else {
                // Flashing clear line beams!
                gfx.fillRect(74, 72, 120, 24, (((int)(_outcomeTime * 20.0f) & 1) == 0) ? C_WHITE : C_GOLD);
            }

            // Glowing dashed guide highlighting the T-gap!
            int gx = 74 + sc * 12;
            bool aligned = (_m.step == 0 && fabsf(_m.px - _m.valueA) <= _m.valueB);
            gfx.drawRect(gx - 12, 72, 36, 12, aligned ? C_EMERALD : rgb565BE(44, 74, 96));
            gfx.drawRect(gx,      84, 12, 12, aligned ? C_EMERALD : rgb565BE(44, 74, 96));

            // Ghost drop laser lines below gliding T-block
            int px = (int)_m.px;
            int py = (int)_m.py;
            if (_m.step == 0) {
                gfx.drawDottedLine(px, py + 12, px, 94, aligned ? C_GOLD : rgb565BE(46, 70, 92), 4);
                if (aligned && _outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(px, 54, "DROP!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Bright Neon Violet T-block (3 top cells + 1 bottom center stem)!
            if (!cleared) {
                drawTetrisCell(gfx, px - 18, py,      C_VIOLET);
                drawTetrisCell(gfx, px - 6,  py,      C_VIOLET);
                drawTetrisCell(gfx, px + 6,  py,      C_VIOLET);
                drawTetrisCell(gfx, px - 6,  py + 12, C_VIOLET);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 177. MG_E_ASTEROID_ZAP
        // -----------------------------------------------------------------
        case MG_E_ASTEROID_ZAP: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            float ang = _m.valueA;
            float dx  = _m.ex[0] - (float)CANVAS_CX;
            float dy  = _m.ey[0] - 54.0f;
            float rockAng = atan2f(dy, dx);
            bool locked   = (!_m.flagA && fabsf(wrapAngleRad(ang - rockAng)) <= _m.valueC);

            // Dotted aim laser extending from ship nose
            int aimX = CANVAS_CX + (int)(cosf(ang) * 112.0f);
            int aimY = 54 + (int)(sinf(ang) * 112.0f);
            gfx.drawDottedLine(CANVAS_CX, 54, aimX, aimY, locked ? C_GOLD : rgb565BE(32, 74, 88), 5);

            // Fired blazing cyan laser ray!
            if (_m.actionTimer > 0.0f) {
                int lx = CANVAS_CX + (int)(cosf(_m.valueD) * 124.0f);
                int ly = 54 + (int)(sinf(_m.valueD) * 124.0f);
                gfx.drawLine(CANVAS_CX, 54, lx, ly, C_CYAN, 3);
                gfx.drawLine(CANVAS_CX, 54, lx, ly, C_WHITE, 1);
            }

            // Approaching jagged pixel asteroid!
            if (!_m.flagA) {
                int ax = (int)_m.ex[0];
                int ay = (int)_m.ey[0];
                if (locked && _outcome == Outcome::PENDING) {
                    gfx.drawRingThick(ax, ay, 16, 1, C_GOLD);
                    gfx.drawTextOutlinedCentered(ax, ay - 22, "ZAP!", C_GOLD, C_OUTLINE, 1);
                }
                gfx.fillCircle(ax, ay, 11, rgb565BE(74, 58, 46));
                // Vector-arcade jagged octagon rim
                static const int8_t RX[8] = { 12, 8, 1, -9, -12, -7, 2, 10 };
                static const int8_t RY[8] = { -2, -10, -12, -8, 1, 10, 11, 7 };
                uint16_t rimCol = locked ? C_GOLD : C_AMBER;
                for (int i = 0; i < 8; ++i) {
                    int j = (i + 1) & 7;
                    gfx.drawLine(ax + RX[i], ay + RY[i], ax + RX[j], ay + RY[j], rimCol, 1);
                }
                gfx.drawCircle(ax - 3, ay - 2, 3, C_STONE);
                gfx.fillCircle(ax + 4, ay + 3, 2, C_STONE_DK);
            }

            // Center rotating retro vector triangle ship at (134, 54)!
            int nx = CANVAS_CX + (int)(cosf(ang) * 13.0f);
            int ny = 54        + (int)(sinf(ang) * 13.0f);
            int lx = CANVAS_CX + (int)(cosf(ang + 2.45f) * 10.0f);
            int ly = 54        + (int)(sinf(ang + 2.45f) * 10.0f);
            int rx = CANVAS_CX + (int)(cosf(ang - 2.45f) * 10.0f);
            int ry = 54        + (int)(sinf(ang - 2.45f) * 10.0f);
            gfx.fillTriangle(nx, ny, lx, ly, rx, ry, rgb565BE(22, 62, 92));
            gfx.drawLine(nx, ny, lx, ly, C_CYAN, 2);
            gfx.drawLine(nx, ny, rx, ry, C_CYAN, 2);
            gfx.drawLine(lx, ly, rx, ry, C_WHITE, 1);
            gfx.fillCircle(nx, ny, 2, locked ? C_GOLD : C_WHITE);

            // Ammo pips bottom-left
            gfx.drawText(10, 92, "LASER:", C_CYAN, 1, false);
            for (int i = 0; i < 2; ++i) {
                gfx.fillRect(50 + i * 10, 92, 6, 6, (i < _m.count) ? C_CYAN : C_STONE_DK);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 178. MG_E_SNAKE_APPLE
        // -----------------------------------------------------------------
        case MG_E_SNAKE_APPLE: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Subtle 8-bit green arcade grid
            uint16_t gridCol = rgb565BE(12, 26, 20);
            for (int x = 14; x < 260; x += 16) gfx.drawVLine(x, 8, 92, gridCol);
            for (int y = 14; y < 96; y += 16)  gfx.drawHLine(8, y, 252, gridCol);

            // Vertical dashed turn guide under the apple!
            int ax = (int)_m.ex[0];
            int ay = (int)_m.ey[0];
            bool atCorner = (_m.step == 0 && fabsf(_m.px - _m.ex[0]) <= _m.valueA);
            gfx.drawDottedLine(ax, ay + 10, ax, 82, atCorner ? C_GOLD : rgb565BE(26, 72, 46), 4);
            gfx.drawRect(ax - 8, 74, 16, 16, atCorner ? C_GOLD : rgb565BE(34, 96, 56));
            if (atCorner && _outcome == Outcome::PENDING) {
                gfx.fillRectBlend50(ax - 8, 74, 16, 16, C_GOLD);
                gfx.drawTextOutlinedCentered(ax, 54, "TURN!", C_GOLD, C_OUTLINE, 1);
            }

            // Glowing red pixel apple!
            if (!_m.flagA) {
                gfx.fillCircleBlend50(ax, ay, 10, C_RED_BRIGHT);
                MgScenes::drawApple(gfx, ax, ay, 6);
            }

            // Trailing neon emerald snake body segments!
            for (int i = 7; i >= 1; --i) {
                int sx = (int)_m.ex[i], sy = (int)_m.ey[i];
                if (sx < 6 || sx > 262) continue;
                uint16_t bCol = (i & 1) ? C_EMERALD : C_GRASS;
                gfx.fillRect(sx - 4, sy - 4, 9, 9, bCol);
                gfx.drawRect(sx - 4, sy - 4, 9, 9, C_OUTLINE);
            }

            // Snake head with pixel eyes & flicking red tongue!
            int hx = (int)_m.px, hy = (int)_m.py;
            gfx.fillRect(hx - 5, hy - 5, 11, 11, C_EMERALD);
            gfx.drawRect(hx - 5, hy - 5, 11, 11, C_WHITE);
            if (_m.step == 0) {
                gfx.fillRect(hx + 1, hy - 3, 2, 2, C_WHITE);
                gfx.fillRect(hx + 1, hy + 2, 2, 2, C_WHITE);
                if (((int)(_mgTime * 10.0f) & 1) == 0) gfx.drawHLine(hx + 6, hy, 4, C_RED_BRIGHT);
            } else {
                gfx.fillRect(hx - 3, hy - 3, 2, 2, C_WHITE);
                gfx.fillRect(hx + 2, hy - 3, 2, 2, C_WHITE);
                if (((int)(_mgTime * 10.0f) & 1) == 0) gfx.drawVLine(hx, hy - 9, 4, C_RED_BRIGHT);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 179. MG_E_MISSILE_SAVE
        // -----------------------------------------------------------------
        case MG_E_MISSILE_SAVE: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Neon green retro ground line
            gfx.fillRect(6, 92, 256, 10, rgb565BE(18, 66, 36));
            gfx.drawHLine(6, 92, 256, C_EMERALD);

            // Cozy 8-bit pixel cottage on bottom-right (x=198..236)!
            gfx.fillRect(202, 74, 30, 18, C_AMBER);
            gfx.fillTriangle(196, 74, 217, 58, 238, 74, C_CRIMSON);
            gfx.drawRect(202, 74, 30, 18, C_WHITE);
            gfx.fillRect(207, 80, 6, 6, C_GOLD);
            gfx.fillRect(220, 80, 7, 12, C_WOOD_DARK);

            // Defender missile turret bottom-left (34, 92)
            gfx.fillTriangle(20, 92, 34, 78, 48, 92, C_CYAN);
            gfx.fillRect(30, 76, 8, 5, C_WHITE);

            // Dotted flight line & enemy red diagonal missile trail!
            float mx = 22.0f + _m.valueB * 192.0f;
            float my = 14.0f + _m.valueB * 70.0f;
            float cx = 22.0f + _m.valueA * 192.0f;
            float cy = 14.0f + _m.valueA * 70.0f;
            gfx.drawDottedLine(22, 14, 214, 84, rgb565BE(44, 44, 76), 6);

            if (!_m.flagA) {
                gfx.drawLine(22, 14, (int)mx, (int)my, C_RED_BRIGHT, 2);
                gfx.fillCircle((int)mx, (int)my, 4, C_WHITE);
                gfx.drawCircle((int)mx, (int)my, 5, C_RED_BRIGHT);
            }

            // Interceptor laser & concentric retro explosion blast!
            if (_m.actionTimer > 0.0f) {
                int bx = (int)_m.ex[1], by = (int)_m.ey[1];
                gfx.drawLine(34, 78, bx, by, C_CYAN, 2);
                int rad = 6 + (int)((0.24f - _m.actionTimer) * 70.0f);
                gfx.fillCircleBlend50(bx, by, rad, C_GOLD);
                gfx.drawRingThick(bx, by, rad, 2, C_WHITE);
            }

            // Sweeping neon crosshair!
            float dx  = cx - mx, dy = cy - my;
            float tol = 18.0f - (_diffLevel - 1) * 2.5f;
            bool lock = (!_m.flagA && sqrtf(dx * dx + dy * dy) <= tol);
            uint16_t retCol = lock ? C_EMERALD : C_CYAN;
            int icx = (int)cx, icy = (int)cy;
            gfx.drawRingThick(icx, icy, 11, lock ? 2 : 1, retCol);
            gfx.drawHLine(icx - 16, icy, 8, retCol);
            gfx.drawHLine(icx + 9,  icy, 8, retCol);
            gfx.drawVLine(icx, icy - 16, 8, retCol);
            gfx.drawVLine(icx, icy + 9,  8, retCol);
            if (lock && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(icx, icy - 22, "LOCK!", C_EMERALD, C_OUTLINE, 1);
            }

            // Remaining interceptor shells
            for (int i = 0; i < 2; ++i) {
                gfx.fillRect(58 + i * 10, 94, 6, 6, (i < _m.count) ? C_CYAN : C_STONE_DK);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 180. MG_E_MOTO_WHEELIE
        // -----------------------------------------------------------------
        case MG_E_MOTO_WHEELIE: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Neon canyon danger chasm (x=132..192)
            gfx.fillRect(132, 86, 60, 16, rgb565BE(44, 8, 22));
            for (int x = 136; x < 190; x += 10) {
                gfx.fillTriangle(x, 102, x + 5, 92, x + 10, 102, C_RED_BRIGHT);
            }

            // Left road & right landing road
            gfx.fillRect(6, 84, 86, 18, rgb565BE(28, 24, 56));
            gfx.drawHLine(6, 84, 86, C_CYAN);
            gfx.fillRect(192, 84, 70, 18, rgb565BE(28, 24, 56));
            gfx.drawHLine(192, 84, 70, C_EMERALD);
            // Checkered finish flag on landing strip!
            gfx.drawVLine(240, 56, 28, C_WHITE);
            gfx.fillRect(241, 56, 14, 10, C_WHITE);
            gfx.fillRect(241, 56, 7, 5, C_BLACK);
            gfx.fillRect(248, 61, 7, 5, C_BLACK);

            // Neon angled launch ramp (x=92..132, y=84..64)!
            bool onRamp = (_m.step == 0 && _m.px >= _m.valueA && _m.px <= 134.0f);
            uint16_t rampCol = onRamp ? C_EMERALD : C_GOLD;
            gfx.fillTriangle(92, 84, 132, 64, 132, 102, rgb565BE(48, 24, 78));
            gfx.fillRect(92, 84, 40, 18, rgb565BE(48, 24, 78));
            gfx.drawLine(92, 84, 132, 64, rampCol, 3);
            gfx.drawVLine(132, 64, 38, C_PINK);
            if (onRamp && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(114, 48, "JUMP!", C_EMERALD, C_OUTLINE, 1);
            }

            // 8-bit Neon Pixel Motorcycle + Red rider!
            int mx = (int)_m.px;
            int my = (int)_m.py;
            bool wheelie = (_m.step == 1 || onRamp);
            int frontLift = wheelie ? -6 : 0;
            // Rear & front spoked wheels
            gfx.fillCircle(mx - 8, my - 3, 5, C_NIGHT);
            gfx.drawCircle(mx - 8, my - 3, 5, C_CYAN);
            gfx.fillCircle(mx + 9, my - 3 + frontLift, 5, C_NIGHT);
            gfx.drawCircle(mx + 9, my - 3 + frontLift, 5, C_CYAN);
            // Exhaust flame!
            gfx.fillTriangle(mx - 13, my - 4, mx - 22, my - 2, mx - 13, my - 1,
                             (((int)(_mgTime * 20.0f) & 1) == 0) ? C_GOLD : C_ORANGE);
            // Crimson pixel moto chassis
            gfx.drawLine(mx - 8, my - 4, mx + 9, my - 7 + frontLift, C_RED_BRIGHT, 4);
            gfx.drawLine(mx + 5, my - 11 + frontLift, mx + 9, my - 4 + frontLift, C_WHITE, 2);
            // Red riding!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, wheelie ? ANIM_SPECIAL : ANIM_RUN, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, mx - 2, my - 4, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 181. MG_E_DIG_TUNNEL
        // -----------------------------------------------------------------
        case MG_E_DIG_TUNNEL: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Iconic Dig Dug 4 colorful subterranean earth strata (y=16..102)!
            gfx.fillRect(6, 16, 256, 22, rgb565BE(204, 152, 36)); // Gold sand
            gfx.fillRect(6, 38, 256, 22, rgb565BE(186, 86, 28));  // Orange clay
            gfx.fillRect(6, 60, 256, 22, rgb565BE(142, 34, 42));  // Crimson earth
            gfx.fillRect(6, 82, 256, 20, rgb565BE(78, 28, 96));   // Purple bedrock
            // Retro earth pixel speckles
            for (int i = 0; i < 18; ++i) {
                int dx = 14 + (i * 37) % 240;
                int dy = 20 + (i * 19) % 76;
                gfx.fillRect(dx, dy, 3, 2, C_OUTLINE);
            }

            // Glowing safe emerald exit cavern on right (x=216..260)!
            gfx.fillRoundedRect(214, 44, 46, 32, C_BLACK);
            gfx.drawRect(214, 44, 46, 32, C_EMERALD);
            gfx.drawTextOutlinedCentered(237, 50, "EXIT", C_EMERALD, C_OUTLINE, 1);
            gfx.fillCircle(237, 66, 4, C_GOLD);

            // Carved pitch-black tunnel behind & up to Red!
            int tunW = (int)_m.px + 6;
            if (tunW > 218) tunW = 218;
            gfx.fillRect(6, 48, tunW, 24, C_BLACK);
            gfx.drawHLine(6, 48, tunW, C_AMBER);
            gfx.drawHLine(6, 72, tunW, C_AMBER);

            // Chasing spinning Dig Dug pixel boulder!
            int bx = (int)_m.ex[0], by = 60;
            gfx.fillCircle(bx, by, 10, C_STONE);
            gfx.drawCircle(bx, by, 10, C_WHITE);
            int rx = (int)(cosf(_m.valueA) * 6.0f);
            int ry = (int)(sinf(_m.valueA) * 6.0f);
            gfx.drawLine(bx - rx, by - ry, bx + rx, by + ry, C_STONE_DK, 2);
            gfx.fillCircle(bx - 3, by - 3, 2, C_CREAM);

            // Red frantically tunneling right with glowing pickaxe!
            int px = (int)_m.px;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_RUN, _mgTime * 2.5f);
            gfx.drawSpriteFeet(SPR_RED, rFr, px, 71, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            int swing = (_m.actionTimer > 0.0f) ? 6 : 0;
            gfx.drawLine(px + 6, 58, px + 14 + swing, 54 + swing, C_GOLD, 2);
            gfx.drawLine(px + 13 + swing, 50 + swing, px + 15 + swing, 59 + swing, C_CYAN, 2);
            break;
        }

        // -----------------------------------------------------------------
        // 182. MG_E_PUNCH_OUT
        // -----------------------------------------------------------------
        case MG_E_PUNCH_OUT: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Classic NES Punch-Out!! boxing ring ropes & corner posts!
            gfx.fillRect(6, 66, 256, 36, rgb565BE(18, 48, 92)); // Blue ring canvas
            gfx.drawHLine(6, 36, 256, C_RED_BRIGHT);
            gfx.drawHLine(6, 50, 256, C_WHITE);
            gfx.drawHLine(6, 64, 256, C_CYAN);
            gfx.fillRect(10, 28, 6, 44, C_GOLD);
            gfx.fillRect(252, 28, 6, 44, C_GOLD);

            // Giant Wireframe Neon Wolf Boxer!
            bool flashing = (_m.step == 1);
            bool ko       = (_m.step == 2);
            bool punched  = (_m.step == 3);
            int sway = ko ? 0 : (int)(sinf(_mgTime * 7.5f) * 14.0f);
            int wx   = CANVAS_CX + sway;
            int wy   = ko ? 24 : 44;
            uint16_t wfCol = flashing ? ((((int)(_mgTime * 24.0f) & 1) == 0) ? C_GOLD : C_WHITE)
                                      : (ko ? C_CYAN : C_VIOLET);

            if (flashing) {
                gfx.fillCircleBlend50(wx, wy, 36, C_GOLD);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 10, "! COUNTER !", C_GOLD, C_CRIMSON, 1);
            }

            // Broad wireframe shoulders & torso
            gfx.drawRect(wx - 26, wy + 2, 52, 24, wfCol);
            gfx.drawLine(wx - 26, wy + 2, wx + 26, wy + 26, wfCol, 1);
            gfx.drawLine(wx + 26, wy + 2, wx - 26, wy + 26, wfCol, 1);
            // Pointed wireframe Wolf head & ears!
            gfx.drawRect(wx - 16, wy - 20, 32, 22, wfCol);
            gfx.drawLine(wx - 16, wy - 20, wx - 12, wy - 31, wfCol, 2);
            gfx.drawLine(wx - 12, wy - 31, wx - 5,  wy - 20, wfCol, 2);
            gfx.drawLine(wx + 16, wy - 20, wx + 12, wy - 31, wfCol, 2);
            gfx.drawLine(wx + 12, wy - 31, wx + 5,  wy - 20, wfCol, 2);
            // Glowing fierce eyes (or dizzy X eyes on KO!)
            if (ko) {
                gfx.drawTextOutlinedCentered(wx, wy - 14, "X  X", C_GOLD, C_OUTLINE, 1);
                gfx.drawTextOutlinedCentered(wx, wy - 28, "* * *", C_GOLD, C_OUTLINE, 1);
            } else {
                uint16_t eyeCol = flashing ? C_WHITE : C_RED_BRIGHT;
                gfx.fillRect(wx - 10, wy - 13, 6, 4, eyeCol);
                gfx.fillRect(wx + 4,  wy - 13, 6, 4, eyeCol);
                gfx.drawHLine(wx - 8, wy - 4, 16, wfCol);
            }
            // Giant boxing gloves!
            int lgx = wx - 32, lgy = wy + 10;
            int rgx = wx + 32, rgy = flashing ? (wy - 4) : (wy + 10);
            if (punched) {
                // Huge screen-filling right hook!
                gfx.fillCircle(CANVAS_CX, 62, 24, C_CRIMSON);
                gfx.drawCircle(CANVAS_CX, 62, 24, C_GOLD);
            } else {
                gfx.fillCircle(lgx, lgy, 10, flashing ? C_GOLD : C_CRIMSON);
                gfx.drawCircle(lgx, lgy, 10, C_WHITE);
                gfx.fillCircle(rgx, rgy, flashing ? 12 : 10, flashing ? C_GOLD : C_CRIMSON);
                gfx.drawCircle(rgx, rgy, flashing ? 12 : 10, C_WHITE);
            }

            // Foreground Little Red Boxer!
            int ry = ko ? 74 : 96;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ko ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX, ry, 1, false,
                               punched ? TINT_CRIMSON : TINT_NONE);
            // Red's neon emerald boxing gloves!
            gfx.fillCircle(CANVAS_CX - 14, ry - 14, 5, C_EMERALD);
            gfx.fillCircle(CANVAS_CX + 14, ko ? (ry - 26) : (ry - 14), 6, C_EMERALD);
            break;
        }

        // -----------------------------------------------------------------
        // 183. MG_E_GALAGA_SWOOP
        // -----------------------------------------------------------------
        case MG_E_GALAGA_SWOOP: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Scrolling multi-color Galaga starfield!
            static const uint16_t ST[4] = { C_WHITE, C_CYAN, C_GOLD, C_PINK };
            for (int i = 0; i < 16; ++i) {
                int sx = (i * 53 + 17) % 256 + 6;
                int sy = (int)fmodf((float)(i * 29) + _mgTime * (42.0f + (float)(i % 3) * 18.0f), 94.0f) + 6;
                gfx.putPixel(sx, sy, ST[i & 3]);
            }

            float bx = (float)CANVAS_CX + sinf(_m.valueA) * 100.0f;
            float by = 44.0f + sinf(_m.valueA * 2.0f) * 18.0f;
            bool inZone = (!_m.flagA && fabsf(bx - (float)CANVAS_CX) <= _m.valueC + 4.0f);

            // Center Target Zone brackets + twin laser sight rails!
            int hw = (int)_m.valueC;
            uint16_t zCol = inZone ? C_GOLD : rgb565BE(32, 74, 96);
            gfx.drawDottedLine(CANVAS_CX - 7, 16, CANVAS_CX - 7, 80, zCol, 5);
            gfx.drawDottedLine(CANVAS_CX + 7, 16, CANVAS_CX + 7, 80, zCol, 5);
            gfx.drawRect(CANVAS_CX - hw, 24, hw * 2, 40, zCol);
            if (inZone && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 12, "FIRE!", C_GOLD, C_OUTLINE, 1);
            }

            // Diving Neon Pixel Galaga Bug Alien!
            if (!_m.flagA) {
                int ix = (int)bx, iy = (int)by;
                int flap = (((int)(_mgTime * 14.0f) & 1) == 0) ? 3 : -2;
                gfx.fillTriangle(ix - 4, iy, ix - 15, iy - 6 + flap, ix - 13, iy + 6, C_VIOLET);
                gfx.fillTriangle(ix + 4, iy, ix + 15, iy - 6 + flap, ix + 13, iy + 6, C_VIOLET);
                gfx.fillRoundedRect(ix - 7, iy - 7, 14, 14, C_EMERALD);
                gfx.fillRect(ix - 4, iy - 4, 8, 5, C_GOLD);
                gfx.fillRect(ix - 4, iy + 2, 3, 3, C_RED_BRIGHT);
                gfx.fillRect(ix + 1, iy + 2, 3, 3, C_RED_BRIGHT);
            } else {
                gfx.drawTextOutlinedCentered((int)bx, (int)by - 4, "400!", C_GOLD, C_OUTLINE, 1);
            }

            // Twin blazing cyan laser bolts!
            if (_m.step == 1) {
                int ly = (int)_m.ey[1];
                gfx.fillRect(CANVAS_CX - 9, ly, 4, 16, C_CYAN);
                gfx.fillRect(CANVAS_CX - 8, ly, 2, 14, C_WHITE);
                gfx.fillRect(CANVAS_CX + 5, ly, 4, 16, C_CYAN);
                gfx.fillRect(CANVAS_CX + 6, ly, 2, 14, C_WHITE);
            }

            // Classic white-red-cyan Galaga Starfighter at (134, 88)!
            gfx.fillTriangle(CANVAS_CX, 76, CANVAS_CX - 13, 94, CANVAS_CX + 13, 94, C_WHITE);
            gfx.fillRect(CANVAS_CX - 8, 84, 3, 10, C_RED_BRIGHT);
            gfx.fillRect(CANVAS_CX + 5, 84, 3, 10, C_RED_BRIGHT);
            gfx.fillRect(CANVAS_CX - 2, 82, 4, 8,  C_CYAN);
            break;
        }

        // -----------------------------------------------------------------
        // 184. MG_E_ELEVATOR_STOP
        // -----------------------------------------------------------------
        case MG_E_ELEVATOR_STOP: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // 5 Skyscraper floors (F5=18, F4=36, F3=54, F2=72, F1=90)!
            static const int FLOOR_Y[5] = { 90, 72, 54, 36, 18 };
            for (int f = 0; f < 5; ++f) {
                int fy = FLOOR_Y[f];
                bool isF3 = (f == 2);
                uint16_t barCol = isF3 ? C_GOLD : rgb565BE(34, 46, 72);
                gfx.drawHLine(12, fy + 8, 92, barCol);
                gfx.drawHLine(164, fy + 8, 92, barCol);

                if (isF3) {
                    // Glowing golden FLOOR 3 doorway!
                    bool at3 = (fabsf(_m.py - 54.0f) <= _m.valueA);
                    gfx.fillRect(166, fy - 8, 86, 16, at3 ? rgb565BE(26, 98, 52) : rgb565BE(44, 36, 16));
                    gfx.drawRect(166, fy - 8, 86, 16, at3 ? C_EMERALD : C_GOLD);
                    gfx.drawTextOutlined(174, fy - 4, ">> FLOOR 3", at3 ? C_WHITE : C_GOLD, C_OUTLINE, 1);
                    gfx.fillRect(20, fy - 8, 82, 16, at3 ? rgb565BE(26, 98, 52) : rgb565BE(44, 36, 16));
                    gfx.drawRect(20, fy - 8, 82, 16, at3 ? C_EMERALD : C_GOLD);
                    gfx.drawTextOutlined(34, fy - 4, "FLOOR 3 <<", at3 ? C_WHITE : C_GOLD, C_OUTLINE, 1);
                } else {
                    char fBuf[16];
                    snprintf(fBuf, sizeof(fBuf), "FL %d", f + 1);
                    gfx.drawText(64, fy - 3, fBuf, rgb565BE(74, 88, 122), 1, false);
                    gfx.drawText(176, fy - 3, fBuf, rgb565BE(74, 88, 122), 1, false);
                }
            }

            // Center elevator shaft & vertical cables!
            gfx.fillRect(106, 8, 56, 92, rgb565BE(12, 14, 24));
            gfx.drawRect(106, 8, 56, 92, C_CYAN);
            gfx.drawVLine(126, 8, 92, C_STONE_DK);
            gfx.drawVLine(142, 8, 92, C_STONE_DK);

            // Live 8-bit Floor Indicator LED top-left!
            int curFl = (int)clampf(5.5f - (_m.py - 18.0f) / 18.0f, 1.0f, 5.0f);
            char ledBuf[16];
            snprintf(ledBuf, sizeof(ledBuf), "F%d", curFl);
            gfx.fillRect(14, 14, 28, 18, C_BLACK);
            gfx.drawRect(14, 14, 28, 18, (curFl == 3) ? C_EMERALD : C_RED_BRIGHT);
            gfx.drawTextCentered(28, 17, ledBuf, (curFl == 3) ? C_EMERALD : C_RED_BRIGHT, 2, false);

            // Zipping 8-bit Elevator Cab with Red inside!
            int cy = (int)_m.py;
            bool inF3 = (fabsf(_m.py - 54.0f) <= _m.valueA);
            gfx.fillRoundedRect(112, cy - 8, 44, 17, inF3 ? C_EMERALD : C_GOLD);
            gfx.fillRect(116, cy - 6, 36, 12, rgb565BE(22, 34, 56));
            gfx.drawRect(112, cy - 8, 44, 17, C_WHITE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSprite(SPR_RED, rFr, CANVAS_CX, cy, 1, false);
            break;
        }

        // -----------------------------------------------------------------
        // 185. MG_E_COIN_BLOCK
        // -----------------------------------------------------------------
        case MG_E_COIN_BLOCK: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Retro brick ground floor (y=90..102)
            gfx.fillRect(6, 90, 256, 12, C_BRICK);
            gfx.drawHLine(6, 90, 256, C_AMBER);
            for (int x = 14; x < 260; x += 14) gfx.drawVLine(x, 90, 12, C_WOOD_DARK);

            // Iconic green retro warp pipe on far right
            gfx.fillRect(230, 68, 26, 22, C_GRASS);
            gfx.fillRect(226, 62, 34, 8, C_EMERALD);
            gfx.drawRect(226, 62, 34, 8, C_OUTLINE);
            gfx.drawRect(230, 70, 26, 20, C_OUTLINE);

            // Glowing jump-zone strip on floor directly beneath ? block!
            int bx = (int)_m.ex[0];
            bool under = (!_m.flagA && fabsf(_m.px - _m.ex[0]) <= _m.valueA + 14.0f);
            gfx.fillRect(bx - 16, 89, 32, 3, under ? C_EMERALD : C_GOLD);
            if (under && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(bx, 68, "JUMP!", C_EMERALD, C_OUTLINE, 1);
            }

            // Classic floating Golden '?' Block!
            int bump = (_m.actionTimer > 0.0f) ? (int)(sinf((_m.actionTimer / 0.24f) * RETRO2_PI) * 7.0f) : 0;
            int by   = (int)_m.ey[0] - bump;
            if (!_m.flagA) {
                bool shimmer = (((int)(_mgTime * 8.0f) & 1) == 0);
                gfx.fillRect(bx - 10, by - 10, 20, 20, shimmer ? C_GOLD : C_AMBER);
                gfx.drawRect(bx - 10, by - 10, 20, 20, C_WHITE);
                gfx.putPixel(bx - 8, by - 8, C_WOOD_DARK);
                gfx.putPixel(bx + 7, by - 8, C_WOOD_DARK);
                gfx.putPixel(bx - 8, by + 7, C_WOOD_DARK);
                gfx.putPixel(bx + 7, by + 7, C_WOOD_DARK);
                gfx.drawTextOutlinedCentered(bx, by - 6, "?", C_WHITE, C_WOOD_DARK, 2);
            } else {
                // Used bronze block + GIANT spinning golden coin popping out!
                gfx.fillRect(bx - 10, by - 10, 20, 20, C_WOOD);
                gfx.drawRect(bx - 10, by - 10, 20, 20, C_WOOD_DARK);
                int coinY = 20 - (int)(sinf(clampf(_outcomeTime * 4.5f, 0.0f, RETRO2_PI)) * 6.0f);
                int spinW = 4 + (int)(fabsf(cosf(_outcomeTime * 18.0f)) * 8.0f);
                gfx.fillCircleBlend50(bx, coinY, 14, C_GOLD);
                gfx.fillRoundedRect(bx - spinW, coinY - 10, spinW * 2, 20, C_GOLD);
                gfx.drawRect(bx - spinW, coinY - 10, spinW * 2, 20, C_WHITE);
                gfx.drawVLine(bx, coinY - 6, 12, C_AMBER);
            }

            // Red sprinting & jump-bonking!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_m.onGround ? ANIM_RUN : ANIM_SPECIAL);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 186. MG_E_LASER_GATE
        // -----------------------------------------------------------------
        case MG_E_LASER_GATE: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // High-tech neon deck floor (y=88..102)
            gfx.fillRect(6, 88, 256, 14, rgb565BE(24, 30, 48));
            gfx.drawHLine(6, 88, 256, C_CYAN);
            // Hazard stripes around gate center
            for (int x = 114; x < 154; x += 8) {
                gfx.fillRect(x, 89, 4, 4, C_GOLD);
            }

            // Glowing emerald GOAL portal on right!
            gfx.fillRoundedRect(214, 52, 36, 36, rgb565BE(14, 62, 38));
            gfx.drawRect(214, 52, 36, 36, C_EMERALD);
            gfx.drawTextOutlinedCentered(232, 66, "GOAL", C_EMERALD, C_OUTLINE, 1);

            // Laser ceiling emitter & floor pad at x=134!
            bool laserOn = (_m.step == 1);
            bool warn    = _m.flagA;
            uint16_t ledCol = laserOn ? C_RED_BRIGHT : (warn ? C_GOLD : C_EMERALD);
            gfx.fillRect(CANVAS_CX - 14, 10, 28, 12, C_STONE_DK);
            gfx.drawRect(CANVAS_CX - 14, 10, 28, 12, C_CYAN);
            gfx.fillCircle(CANVAS_CX, 16, 4, ledCol);
            gfx.fillRect(CANVAS_CX - 14, 82, 28, 7, C_STONE_DK);
            gfx.drawRect(CANVAS_CX - 14, 82, 28, 7, C_CYAN);

            // Neon red laser beam wall (ON vs OFF)!
            if (laserOn) {
                gfx.fillRectBlend50(CANVAS_CX - 9, 22, 18, 60, C_CRIMSON);
                gfx.fillRect(CANVAS_CX - 4, 22, 8, 60, C_RED_BRIGHT);
                gfx.fillRect(CANVAS_CX - 1, 22, 2, 60, C_WHITE);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 38, "STOP!", C_RED_BRIGHT, C_OUTLINE, 1);
            } else {
                uint16_t offCol = (warn && (((int)(_mgTime * 22.0f) & 1) == 0)) ? C_GOLD : rgb565BE(26, 76, 56);
                gfx.drawDottedLine(CANVAS_CX, 22, CANVAS_CX, 82, offCol, 5);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 38, warn ? "SOON!" : "GO!!", warn ? C_GOLD : C_EMERALD, C_OUTLINE, 1);
            }

            // Red sprinting on hold!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT : (_btnDownVisual ? ANIM_RUN : ANIM_IDLE);
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 88, 1, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // -----------------------------------------------------------------
        // 187. MG_E_BONUS_CHEST
        // -----------------------------------------------------------------
        case MG_E_BONUS_CHEST: {
            MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);

            // Ornate neon-gold 8-bit Bonus Slot Cabinet (x=66..202, y=12..96)!
            gfx.fillRoundedRect(66, 12, 136, 84, rgb565BE(34, 18, 56));
            gfx.drawRect(66, 12, 136, 84, C_GOLD);
            // Chasing marquee lights around cabinet frame
            int phase = (int)(_mgTime * 10.0f);
            for (int x = 74; x <= 194; x += 15) {
                uint16_t bCol = (((x / 15 + phase) & 1) == 0) ? C_GOLD : C_PINK;
                gfx.fillCircle(x, 16, 2, bCol);
                gfx.fillCircle(x, 92, 2, bCol);
            }

            // Pull-lever on right side of cabinet
            int knobY = _m.flagA ? 76 : 30;
            gfx.fillRect(202, 48, 8, 12, C_STONE);
            gfx.drawLine(208, 54, 218, knobY, C_WHITE, 2);
            gfx.fillCircle(218, knobY, 6, C_RED_BRIGHT);
            gfx.putPixel(216, knobY - 2, C_WHITE);

            // Reel viewport window (x=78..190, y=22..86)
            gfx.fillRect(78, 22, 112, 64, C_BLACK);

            // Draw cycling vertical reel symbols (0=BOMB, 1=SKULL, 2=CROWN)
            for (int sym = 0; sym < 3; ++sym) {
                float diff = fmodf((float)sym - _m.valueA + 4.5f, 3.0f) - 1.5f; // [-1.5 .. +1.5]
                int sy     = 54 + (int)(diff * 36.0f);
                drawSlotSymbol(gfx, 108, sy, sym, _mgTime);
            }

            // Mask top & bottom lips of reel window cleanly
            gfx.fillRect(74, 18, 120, 6, rgb565BE(34, 18, 56));
            gfx.fillRect(74, 84, 120, 6, rgb565BE(34, 18, 56));
            gfx.drawRect(78, 22, 112, 64, C_CYAN);

            // Center payline arrows + glowing jackpot bracket when CROWN is centered!
            float distCrown = fabsf(fmodf(_m.valueA - 2.0f + 4.5f, 3.0f) - 1.5f);
            bool onCrown    = (distCrown <= _m.valueC);
            uint16_t payCol = onCrown ? C_GOLD : C_CYAN;
            gfx.drawRect(79, 41, 110, 26, payCol);
            gfx.fillTriangle(68, 49, 77, 54, 68, 59, payCol);
            gfx.fillTriangle(200, 49, 191, 54, 200, 59, payCol);

            // Left reminder tag
            gfx.drawTextOutlined(10, 42, "STOP ON", C_CREAM, C_OUTLINE, 1);
            gfx.drawTextOutlined(12, 54, "CROWN!",  C_GOLD,  C_OUTLINE, 1);
            break;
        }

        default: break;
    }
}
