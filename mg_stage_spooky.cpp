#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//   PACK 14: HAUNTED MIDNIGHT (IDs 128..139 -> 12 Microgames)
// =========================================================================

namespace {
static constexpr float PI_F = 3.14159265f;

static void drawVampireBat(GfxCanvas& gfx, int cx, int cy, float t) {
    int flap = (int)(sinf(t * 26.0f) * 6.0f);
    uint16_t wingCol = rgb565BE(56, 22, 86);
    // Scalloped vampire wings
    gfx.fillTriangle(cx - 4, cy, cx - 18, cy - 6 + flap, cx - 13, cy + 5 + flap / 2, wingCol);
    gfx.fillTriangle(cx + 4, cy, cx + 18, cy - 6 + flap, cx + 13, cy + 5 + flap / 2, wingCol);
    gfx.drawLine(cx - 4, cy, cx - 18, cy - 6 + flap, C_VIOLET, 1);
    gfx.drawLine(cx + 4, cy, cx + 18, cy - 6 + flap, C_VIOLET, 1);
    // Furry body + pointy ears
    gfx.fillCircle(cx, cy, 6, rgb565BE(32, 16, 48));
    gfx.drawCircle(cx, cy, 6, C_OUTLINE);
    gfx.fillTriangle(cx - 5, cy - 4, cx - 3, cy - 10, cx - 1, cy - 5, rgb565BE(32, 16, 48));
    gfx.fillTriangle(cx + 5, cy - 4, cx + 3, cy - 10, cx + 1, cy - 5, rgb565BE(32, 16, 48));
    // Glowing crimson eyes & tiny white fangs!
    gfx.fillRect(cx - 3, cy - 2, 2, 2, C_RED_BRIGHT);
    gfx.fillRect(cx + 1, cy - 2, 2, 2, C_RED_BRIGHT);
    gfx.putPixel(cx - 2, cy + 2, C_WHITE);
    gfx.putPixel(cx + 2, cy + 2, C_WHITE);
}

static void drawCartoonSkull(GfxCanvas& gfx, int cx, int cy, bool glowEyes) {
    // Cranium + blocky jaw
    gfx.fillCircle(cx, cy - 3, 9, C_CREAM);
    gfx.fillRoundedRect(cx - 6, cy + 2, 12, 7, C_CREAM);
    gfx.drawCircle(cx, cy - 3, 9, C_OUTLINE);
    gfx.drawRect(cx - 6, cy + 3, 12, 6, C_OUTLINE);
    gfx.fillRect(cx - 5, cy + 1, 10, 4, C_CREAM); // blend cranium to jaw
    // Eye sockets
    uint16_t eyeCol = glowEyes ? C_EMERALD : C_BLACK;
    gfx.fillCircle(cx - 3, cy - 3, 2, eyeCol);
    gfx.fillCircle(cx + 3, cy - 3, 2, eyeCol);
    // Nose + teeth notches
    gfx.putPixel(cx, cy + 1, C_OUTLINE);
    gfx.drawVLine(cx - 3, cy + 5, 3, C_OUTLINE);
    gfx.drawVLine(cx,     cy + 5, 3, C_OUTLINE);
    gfx.drawVLine(cx + 3, cy + 5, 3, C_OUTLINE);
}

static void drawWitchHat(GfxCanvas& gfx, int cx, int cy) {
    uint16_t hatDark = rgb565BE(44, 18, 76);
    // Wide brim
    gfx.fillRoundedRect(cx - 18, cy + 2, 36, 6, hatDark);
    gfx.drawRect(cx - 18, cy + 2, 36, 6, C_OUTLINE);
    // Tall crooked pointed cone
    gfx.fillTriangle(cx - 11, cy + 3, cx + 11, cy + 3, cx + 4, cy - 17, hatDark);
    gfx.fillTriangle(cx + 4, cy - 17, cx + 13, cy - 12, cx + 6, cy - 8, C_VIOLET);
    gfx.drawLine(cx - 11, cy + 3, cx + 4, cy - 17, C_VIOLET, 1);
    // Gold ribbon band & buckle
    gfx.fillRect(cx - 10, cy - 1, 20, 3, C_GOLD);
    gfx.fillRect(cx - 3, cy - 2, 6, 5, C_AMBER);
    gfx.drawRect(cx - 3, cy - 2, 6, 5, C_OUTLINE);
}

static void drawTombstone(GfxCanvas& gfx, int cx, int baseY) {
    gfx.fillRoundedRect(cx - 16, baseY - 34, 32, 34, C_STONE);
    gfx.fillCircle(cx, baseY - 32, 16, C_STONE);
    gfx.drawCircle(cx, baseY - 32, 16, C_STONE_DK);
    gfx.fillRect(cx - 16, baseY - 32, 32, 32, C_STONE);
    gfx.drawRect(cx - 16, baseY - 32, 32, 32, C_STONE_DK);
    // Carved cross / RIP lines
    gfx.drawVLine(cx, baseY - 36, 12, C_STONE_DK);
    gfx.drawHLine(cx - 4, baseY - 32, 9, C_STONE_DK);
    gfx.drawHLine(cx - 8, baseY - 18, 16, C_STONE_DK);
    gfx.drawHLine(cx - 6, baseY - 13, 12, C_STONE_DK);
    // Base plinth
    gfx.fillRect(cx - 19, baseY - 5, 38, 6, C_STONE_DK);
}

static void drawLightningBolt(GfxCanvas& gfx, int x0, int y0, int x1, int y1) {
    int mx1 = x0 + (x1 - x0) / 3 + 9;
    int my1 = y0 + (y1 - y0) / 3;
    int mx2 = x0 + ((x1 - x0) * 2) / 3 - 8;
    int my2 = y0 + ((y1 - y0) * 2) / 3;
    gfx.drawLine(x0, y0, mx1, my1, C_CYAN, 5);
    gfx.drawLine(mx1, my1, mx2, my2, C_CYAN, 5);
    gfx.drawLine(mx2, my2, x1, y1, C_CYAN, 5);
    gfx.drawLine(x0, y0, mx1, my1, C_WHITE, 2);
    gfx.drawLine(mx1, my1, mx2, my2, C_WHITE, 2);
    gfx.drawLine(mx2, my2, x1, y1, C_WHITE, 2);
}
} // namespace

bool RedWareGame::initStageSpooky() {
    switch (_curMg) {
        // ---- 128. MG_G_BAT_SWARM ----
        case MG_G_BAT_SWARM: {
            _cmdText       = "DODGE BATS!";
            _hintText      = "TAP TO LEAP 2!";
            _mgDuration    = 4.0f / _speedMult;
            _m.targetCount = 2;
            _m.count       = 0;
            _m.px          = 54.0f;
            _m.py          = 92.0f; // Red feet Y
            _m.pvy         = 0.0f;
            _m.onGround    = true;
            _m.pvx         = (114.0f + (float)(_diffLevel - 1) * 14.0f) * _speedMult;
            float gap      = 138.0f - (float)(_diffLevel - 1) * 10.0f;
            _m.ex[0]       = 192.0f;
            _m.ex[1]       = 192.0f + gap;
            _m.ey[0]       = 50.0f;
            _m.ey[1]       = 50.0f;
            _m.eType[0]    = 0; // 0=active, 1=dodged
            _m.eType[1]    = 0;
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 129. MG_G_COFFIN_SHUT ----
        case MG_G_COFFIN_SHUT: {
            _cmdText       = "SLAM SHUT!";
            _hintText      = "MASH TO LATCH!";
            float effSpd   = 0.78f + 0.22f * _speedMult;
            _mgDuration    = 4.2f / effSpd;
            _m.valueA      = 0.62f; // openness 0=shut..1=wide open!
            _m.valueB      = (0.24f + (float)(_diffLevel - 1) * 0.07f) * effSpd; // push open rate/s
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 130. MG_G_GHOST_PEEK ----
        case MG_G_GHOST_PEEK: {
            _cmdText       = "SPOT GHOST!";
            _hintText      = "TAP WHEN IT PEEKS!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 3.9f / effSpd;
            _m.step        = 0; // 0=suspense wait, 1=peeking!, 2=caught, 3=vanished
            _m.count       = (int)(esp_random() % 3); // tomb index 0..2
            _m.timerA      = randf(0.68f, 1.58f) / effSpd;
            _m.valueB      = (0.62f - (float)(_diffLevel - 1) * 0.08f) / effSpd; // reaction window
            _m.timerB      = 0.0f;
            _m.valueA      = 0.0f; // ghost pop height 0..1
            return true;
        }

        // ---- 131. MG_G_CANDLE_TRAIL ----
        case MG_G_CANDLE_TRAIL: {
            _cmdText       = "LIGHT ALL 3!";
            _hintText      = "TAP OVER EACH WICK!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 5.0f / effSpd;
            _m.targetCount = 3;
            _m.count       = 0;
            _m.valueA      = randf(-1.2f, -0.4f);
            _m.valueB      = (2.05f + (float)(_diffLevel - 1) * 0.36f) * effSpd;
            _m.valueC      = 18.0f - (float)(_diffLevel - 1) * 2.0f; // wick tolerance px
            _m.px          = (float)CANVAS_CX + sinf(_m.valueA) * 78.0f;
            _m.eAlive[0]   = false;
            _m.eAlive[1]   = false;
            _m.eAlive[2]   = false;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 132. MG_G_ZOMBIE_HAND ----
        case MG_G_ZOMBIE_HAND: {
            _cmdText       = "BONK HAND!";
            _hintText      = "TAP ON [!] FAST!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 3.8f / effSpd;
            _m.step        = 0; // 0=rumble wait, 1=burst !, 2=bonked, 3=grabbed
            _m.timerA      = randf(0.62f, 1.48f) / effSpd;
            _m.valueB      = (0.60f - (float)(_diffLevel - 1) * 0.08f) / effSpd;
            _m.timerB      = 0.0f;
            _m.valueA      = 0.0f; // hand extension 0..1
            return true;
        }

        // ---- 133. MG_G_PUMPKIN_CARVE ----
        case MG_G_PUMPKIN_CARVE: {
            _cmdText       = "CARVE IT!";
            _hintText      = "TAP ALL 3 DOTS!";
            float effSpd   = 0.82f + 0.18f * _speedMult;
            _mgDuration    = 5.1f / effSpd;
            _m.targetCount = 3;
            _m.count       = 0;
            _m.valueA      = randf(0.25f, 0.75f); // loop param 0..3
            _m.valueB      = (1.65f + (float)(_diffLevel - 1) * 0.28f) * effSpd; // seg/s
            _m.valueC      = 14.0f - (float)(_diffLevel - 1) * 1.5f; // dot hit radius
            _m.ex[0]       = (float)(CANVAS_CX - 18); _m.ey[0] = 48.0f; // left eye
            _m.ex[1]       = (float)(CANVAS_CX + 18); _m.ey[1] = 48.0f; // right eye
            _m.ex[2]       = (float)CANVAS_CX;        _m.ey[2] = 70.0f; // grin
            _m.eAlive[0]   = false;
            _m.eAlive[1]   = false;
            _m.eAlive[2]   = false;
            _m.px          = _m.ex[0];
            _m.py          = _m.ey[0];
            _m.cooldown    = 0.0f;
            return true;
        }

        // ---- 134. MG_G_WITCH_HAT ----
        case MG_G_WITCH_HAT: {
            _cmdText       = "CATCH HAT!";
            _hintText      = "TAP OVER WITCH!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.3f / effSpd;
            _m.step        = 0; // 0=drifting, 1=dropping, 2=resolved
            _m.ex[0]       = randf(102.0f, 166.0f); // Witch X
            _m.valueA      = randf(0.8f, 2.2f);     // hat wind sweep phase
            _m.valueB      = (1.85f + (float)(_diffLevel - 1) * 0.30f) * effSpd;
            _m.valueC      = 22.0f - (float)(_diffLevel - 1) * 2.0f; // catch half-width px
            _m.px          = (float)CANVAS_CX + sinf(_m.valueA) * 68.0f;
            _m.py          = 24.0f;
            _m.flagA       = false;
            return true;
        }

        // ---- 135. MG_G_WEB_WALK ----
        case MG_G_WEB_WALK: {
            _cmdText       = "SNEAK PAST!";
            _hintText      = "HOLD WALK, FREEZE!";
            float effSpd   = 0.82f + 0.18f * _speedMult;
            _mgDuration    = 5.0f / effSpd;
            _m.step        = 0; // 0=sleeping, 1=waking ?, 2=GLARING !!
            _m.px          = 34.0f; // Red X along silk thread
            _m.pvx         = (106.0f + (float)(_diffLevel - 1) * 6.0f) * effSpd;
            _m.timerA      = randf(0.85f, 1.30f) / effSpd; // time until next spider state
            _m.timerB      = 0.0f; // time spent in current state
            _m.valueA      = 26.0f; // spider Y
            return true;
        }

        // ---- 136. MG_G_SKULL_STACK ----
        case MG_G_SKULL_STACK: {
            _cmdText       = "STACK SKULLS!";
            _hintText      = "TAP TO DROP 2!";
            float effSpd   = 0.82f + 0.18f * _speedMult;
            _mgDuration    = 5.0f / effSpd;
            _m.targetCount = 2;
            _m.count       = 0;
            _m.step        = 0; // 0=swinging, 1=falling
            _m.valueA      = randf(-1.2f, -0.4f);
            _m.valueB      = (2.15f + (float)(_diffLevel - 1) * 0.36f) * effSpd;
            _m.valueC      = 19.0f - (float)(_diffLevel - 1) * 1.8f; // stack tolerance px
            _m.px          = (float)CANVAS_CX + sinf(_m.valueA) * 48.0f;
            _m.py          = 30.0f;
            _m.ex[0]       = (float)CANVAS_CX;
            _m.ey[0]       = 75.0f;
            _m.ex[1]       = (float)CANVAS_CX;
            _m.ey[1]       = 57.0f;
            return true;
        }

        // ---- 137. MG_G_POTION_COLOR ----
        case MG_G_POTION_COLOR: {
            _cmdText       = "GREEN BREW!";
            _hintText      = "TAP ON EMERALD!";
            float effSpd   = 0.82f + 0.18f * _speedMult;
            _mgDuration    = 4.4f / effSpd;
            // Colors: 0=crimson, 1=violet, 2=gold, 3=EMERALD! Start non-emerald!
            _m.step        = (int)(esp_random() % 3);
            _m.count       = _m.step; // previous color for coyote grace
            _m.valueB      = (0.64f - (float)(_diffLevel - 1) * 0.09f) / effSpd;
            _m.timerA      = _m.valueB;
            _m.timerB      = 0.0f; // elapsed since last color switch
            return true;
        }

        // ---- 138. MG_G_LIGHTNING_ROD ----
        case MG_G_LIGHTNING_ROD: {
            _cmdText       = "CATCH BOLT!";
            _hintText      = "TAP OVER SPIRE!";
            float effSpd   = 0.80f + 0.20f * _speedMult;
            _mgDuration    = 4.3f / effSpd;
            _m.step        = 0; // 0=drifting, 1=struck!
            _m.valueA      = randf(0.8f, 2.2f);
            _m.valueB      = (1.90f + (float)(_diffLevel - 1) * 0.34f) * effSpd;
            _m.valueC      = 23.0f - (float)(_diffLevel - 1) * 2.0f; // alignment half-width px
            _m.px          = (float)CANVAS_CX + sinf(_m.valueA) * 68.0f;
            _m.ex[0]       = _m.px;
            return true;
        }

        // ---- 139. MG_G_VAMPIRE_CURTAIN ----
        case MG_G_VAMPIRE_CURTAIN: {
            _cmdText       = "OPEN CURTAIN!";
            _hintText      = "MASH FOR SUNLIGHT!";
            _mgDuration    = 4.1f / (0.75f + 0.25f * _speedMult);
            _m.targetCount = (_diffLevel == 1) ? 7 : ((_diffLevel == 2) ? 10 : 12);
            _m.count       = 0;
            _m.valueA      = 0.0f; // curtain opening 0..1
            _m.actionTimer = 0.0f;
            return true;
        }

        default: return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCH
// =========================================================================

void RedWareGame::updateStageSpooky(float dt, const InputState& in) {
    switch (_curMg) {
        // ---- 128. MG_G_BAT_SWARM ----
        case MG_G_BAT_SWARM: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            if (in.justPressed)     _m.cooldown  = 0.12f;

            if (_m.onGround && _m.cooldown > 0.0f) {
                _m.onGround = false;
                _m.cooldown = 0.0f;
                _m.pvy      = -196.0f * _speedMult;
                spawnBurst(_m.px, 92.0f, 6, C_VIOLET, C_CYAN, 20.0f, 65.0f, true, 1);
            }

            if (!_m.onGround) {
                float grav = 720.0f * _speedMult * _speedMult;
                _m.pvy += grav * dt;
                _m.py  += _m.pvy * dt;
                if (_m.py >= 92.0f) {
                    _m.py       = 92.0f;
                    _m.pvy      = 0.0f;
                    _m.onGround = true;
                }
            }

            for (int i = 0; i < 2; ++i) {
                _m.ex[i] -= _m.pvx * dt;
                // Swoop gracefully down from y=46 into the low strike lane y=82!
                float swoopU = clampf((176.0f - _m.ex[i]) / 90.0f, 0.0f, 1.0f);
                _m.ey[i] = 46.0f + swoopU * 36.0f + sinf(_mgTime * 12.0f + (float)i * 2.1f) * 3.0f;

                if (_m.eType[i] == 0) {
                    if (fabsf(_m.ex[i] - _m.px) < 8.0f && _m.py > 77.0f) {
                        addShake(5.0f);
                        spawnBurst(_m.px, 80.0f, 18, C_CRIMSON, C_VIOLET, 35.0f, 120.0f, true, 2);
                        resolveOutcome(false, "BITTEN!!");
                        return;
                    }
                    if (_m.ex[i] < _m.px - 12.0f) {
                        _m.eType[i] = 1;
                        _m.count++;
                        addShake(2.0f);
                        spawnBurst(_m.px, _m.py - 10.0f, 12, C_GOLD, C_VIOLET, 30.0f, 95.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.07f);
                            resolveOutcome(true, "BAT DODGER!");
                            return;
                        }
                    }
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "SWARMED!!");
            break;
        }

        // ---- 129. MG_G_COFFIN_SHUT ----
        case MG_G_COFFIN_SHUT: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            _m.valueA += _m.valueB * dt;

            if (in.justPressed && _mgTime > 0.06f) {
                _m.valueA     -= 0.20f;
                _m.actionTimer = 0.14f;
                addShake(2.2f);
                spawnBurst((float)CANVAS_CX, 56.0f, 7, C_AMBER, C_VIOLET, 25.0f, 90.0f, true, 1);
            }

            if (_m.valueA <= 0.0f) {
                _m.valueA = 0.0f;
                addHitstop(0.08f);
                addShake(5.5f);
                addFlash(C_GOLD, 0.07f);
                spawnBurst((float)CANVAS_CX, 66.0f, 28, C_GOLD, C_WHITE, 45.0f, 150.0f, true, 2);
                resolveOutcome(true, "LATCHED SHUT!");
                return;
            }
            if (_m.valueA >= 1.0f) {
                _m.valueA = 1.0f;
                addShake(5.0f);
                spawnBurst((float)CANVAS_CX, 52.0f, 22, C_CRIMSON, C_VIOLET, 40.0f, 135.0f, true, 2);
                resolveOutcome(false, "IT ESCAPED!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "CREAKED OPEN!");
            break;
        }

        // ---- 130. MG_G_GHOST_PEEK ----
        case MG_G_GHOST_PEEK: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                if (in.justPressed && _mgTime > 0.16f) {
                    addShake(3.2f);
                    resolveOutcome(false, "JUST WIND!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.timerB = 0.0f;
                    static const float TX[3] = { 64.0f, 134.0f, 204.0f };
                    spawnBurst(TX[_m.count], 52.0f, 14, C_CYAN, C_WHITE, 25.0f, 95.0f, false, 2);
                }
            } else if (_m.step == 1) {
                _m.timerB += dt;
                _m.valueA  = clampf(_m.timerB * 8.0f, 0.0f, 1.0f);

                if (in.justPressed) {
                    _m.step = 2;
                    static const float TX[3] = { 64.0f, 134.0f, 204.0f };
                    addHitstop(0.08f);
                    addShake(4.8f);
                    addFlash(C_CYAN, 0.08f);
                    spawnBurst(TX[_m.count], 44.0f, 30, C_GOLD, C_CYAN, 45.0f, 155.0f, true, 2);
                    resolveOutcome(true, "CAUGHT GHOST!");
                    return;
                }
                if (_m.timerB >= _m.valueB) {
                    _m.step = 3;
                    addShake(3.0f);
                    resolveOutcome(false, "VANISHED!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "VANISHED!!");
            break;
        }

        // ---- 131. MG_G_CANDLE_TRAIL ----
        case MG_G_CANDLE_TRAIL: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

            _m.valueA += _m.valueB * dt;
            _m.px      = (float)CANVAS_CX + sinf(_m.valueA) * 78.0f;

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                _m.actionTimer = 0.14f;
                static const float CX[3] = { 76.0f, 134.0f, 192.0f };
                int hitIdx = -1;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i] && fabsf(_m.px - CX[i]) <= _m.valueC) {
                        hitIdx = i;
                        break;
                    }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = true;
                    _m.count++;
                    addShake(2.4f);
                    spawnBurst(CX[hitIdx], 48.0f, 16, C_ORANGE, C_GOLD, 30.0f, 105.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.08f);
                        addFlash(C_GOLD, 0.07f);
                        resolveOutcome(true, "ALL 3 LIT!!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.22f / _speedMult;
                    addShake(1.6f);
                    spawnBurst(_m.px, 48.0f, 6, C_STONE, C_AMBER, 15.0f, 55.0f, false, 1);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "STILL DARK!");
            break;
        }

        // ---- 132. MG_G_ZOMBIE_HAND ----
        case MG_G_ZOMBIE_HAND: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                if (in.justPressed && _mgTime > 0.16f) {
                    addShake(3.2f);
                    spawnBurst((float)CANVAS_CX, 84.0f, 10, C_DIRT_TOP, C_STONE, 25.0f, 80.0f, true, 1);
                    resolveOutcome(false, "TOO SOON!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.timerB = 0.0f;
                    addShake(3.0f);
                    spawnBurst((float)CANVAS_CX, 84.0f, 16, C_EMERALD, C_DIRT_TOP, 35.0f, 115.0f, true, 2);
                }
            } else if (_m.step == 1) {
                _m.timerB += dt;
                _m.valueA  = clampf(_m.timerB * 9.0f, 0.0f, 1.0f);

                if (in.justPressed) {
                    _m.step   = 2;
                    _m.valueA = 0.18f;
                    addHitstop(0.08f);
                    addShake(5.5f);
                    addFlash(C_GOLD, 0.07f);
                    spawnBurst((float)CANVAS_CX, 74.0f, 28, C_GOLD, C_EMERALD, 45.0f, 155.0f, true, 2);
                    resolveOutcome(true, "BONKED!!");
                    return;
                }
                if (_m.timerB >= _m.valueB) {
                    _m.step = 3;
                    addShake(5.0f);
                    resolveOutcome(false, "GRABBED!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "GRABBED!!");
            break;
        }

        // ---- 133. MG_G_PUMPKIN_CARVE ----
        case MG_G_PUMPKIN_CARVE: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;

            _m.valueA = fmodf(_m.valueA + _m.valueB * dt, 3.0f);
            int seg   = (int)_m.valueA;
            if (seg < 0) seg = 0;
            if (seg > 2) seg = 2;
            int nxt   = (seg + 1) % 3;
            float u   = _m.valueA - (float)seg;
            _m.px     = _m.ex[seg] + (_m.ex[nxt] - _m.ex[seg]) * u;
            _m.py     = _m.ey[seg] + (_m.ey[nxt] - _m.ey[seg]) * u;

            if (in.justPressed && _mgTime > 0.14f && _m.cooldown <= 0.0f) {
                int hitIdx = -1;
                for (int i = 0; i < 3; ++i) {
                    if (_m.eAlive[i]) continue;
                    float dx = _m.px - _m.ex[i];
                    float dy = _m.py - _m.ey[i];
                    if (sqrtf(dx * dx + dy * dy) <= _m.valueC) {
                        hitIdx = i;
                        break;
                    }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = true;
                    _m.count++;
                    addShake(2.8f);
                    spawnBurst(_m.ex[hitIdx], _m.ey[hitIdx], 18, C_GOLD, C_ORANGE, 35.0f, 115.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.08f);
                        addFlash(C_GOLD, 0.08f);
                        resolveOutcome(true, "SPOOKY GOOD!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.20f / _speedMult;
                    addShake(1.8f);
                    spawnBurst(_m.px, _m.py, 7, C_ORANGE, C_WOOD, 20.0f, 65.0f, true, 1);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "HALF CARVED!");
            break;
        }

        // ---- 134. MG_G_WITCH_HAT ----
        case MG_G_WITCH_HAT: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.px      = (float)CANVAS_CX + sinf(_m.valueA) * 68.0f;
                _m.py      = 24.0f + sinf(_mgTime * 6.5f) * 3.0f;

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step  = 1;
                    _m.flagA = (fabsf(_m.px - _m.ex[0]) <= _m.valueC);
                    addShake(1.6f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "BLEW AWAY!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.py += 260.0f * _speedMult * dt;
                float landY = _m.flagA ? 49.0f : 86.0f;
                if (_m.py >= landY) {
                    _m.py   = landY;
                    _m.step = 2;
                    if (_m.flagA) {
                        _m.px = _m.ex[0];
                        addHitstop(0.08f);
                        addShake(3.8f);
                        addFlash(C_VIOLET, 0.07f);
                        spawnBurst(_m.ex[0], 50.0f, 28, C_VIOLET, C_GOLD, 45.0f, 150.0f, true, 2);
                        resolveOutcome(true, "MAGIC FIT!!");
                    } else {
                        addShake(2.8f);
                        spawnBurst(_m.px, 86.0f, 12, C_VIOLET, C_STONE, 25.0f, 85.0f, true, 1);
                        resolveOutcome(false, "MISSED HAT!");
                    }
                    return;
                }
            }
            break;
        }

        // ---- 135. MG_G_WEB_WALK ----
        case MG_G_WEB_WALK: {
            float effSpd = 0.82f + 0.18f * _speedMult;
            _m.timerA -= dt;
            _m.timerB += dt;

            if (_m.timerA <= 0.0f) {
                if (_m.step == 0) {
                    _m.step   = 1; // warning twitch!
                    _m.timerB = 0.0f;
                    _m.timerA = (0.44f - (float)(_diffLevel - 1) * 0.05f) / effSpd;
                } else if (_m.step == 1) {
                    _m.step   = 2; // GLARING!
                    _m.timerB = 0.0f;
                    _m.timerA = randf(0.55f, 0.82f) / effSpd;
                    addShake(2.2f);
                } else {
                    _m.step   = 0; // back to sleep!
                    _m.timerB = 0.0f;
                    _m.timerA = randf(0.80f, 1.25f) / effSpd;
                }
            }

            float targetSpY = (_m.step == 0) ? 24.0f : ((_m.step == 1) ? 34.0f : 44.0f);
            _m.valueA += (targetSpY - _m.valueA) * clampf(16.0f * dt, 0.0f, 1.0f);

            if (in.down && _mgTime > 0.10f) {
                if (_m.step == 2 && _m.timerB > 0.10f) {
                    _m.valueA = 74.0f;
                    addShake(5.5f);
                    spawnBurst(_m.px, 78.0f, 22, C_CRIMSON, C_VIOLET, 40.0f, 130.0f, true, 2);
                    resolveOutcome(false, "CAUGHT IN WEB!");
                    return;
                }
                _m.px += _m.pvx * dt;
                if ((esp_random() % 5) == 0) {
                    spawnBurst(_m.px - 4.0f, 90.0f, 1, C_CYAN, C_WHITE, 8.0f, 28.0f, false, 1);
                }
                if (_m.px >= 224.0f) {
                    _m.px = 224.0f;
                    addHitstop(0.07f);
                    spawnBurst(224.0f, 76.0f, 28, C_GOLD, C_EMERALD, 45.0f, 145.0f, true, 2);
                    resolveOutcome(true, "SNEAKY WIN!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "WEB TRAPPED!");
            break;
        }

        // ---- 136. MG_G_SKULL_STACK ----
        case MG_G_SKULL_STACK: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.px      = (float)CANVAS_CX + sinf(_m.valueA) * 48.0f;
                _m.py      = 30.0f;

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step = 1;
                    addShake(1.5f);
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO STACK!");
                    return;
                }
            } else if (_m.step == 1) {
                _m.py += 290.0f * _speedMult * dt;
                float landY  = 75.0f - (float)_m.count * 18.0f;
                float stackX = (_m.count == 0) ? (float)CANVAS_CX : _m.ex[0];

                if (_m.py >= landY) {
                    _m.py = landY;
                    if (fabsf(_m.px - stackX) <= _m.valueC) {
                        _m.ex[_m.count] = _m.px;
                        _m.ey[_m.count] = landY;
                        _m.count++;
                        addShake(3.0f);
                        spawnBurst(_m.px, landY, 16, C_CREAM, C_EMERALD, 30.0f, 100.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.08f);
                            addFlash(C_EMERALD, 0.07f);
                            resolveOutcome(true, "BONE TOWER!!");
                            return;
                        }
                        _m.step    = 0;
                        _m.valueA += 1.4f;
                        _m.py      = 30.0f;
                    } else {
                        addShake(4.8f);
                        spawnBurst(_m.px, landY, 20, C_CREAM, C_CRIMSON, 35.0f, 120.0f, true, 2);
                        resolveOutcome(false, "TOPPLED!!");
                        return;
                    }
                }
            }
            break;
        }

        // ---- 137. MG_G_POTION_COLOR ----
        case MG_G_POTION_COLOR: {
            _m.timerA -= dt;
            _m.timerB += dt;
            if (_m.timerA <= 0.0f) {
                _m.count  = _m.step;
                _m.step   = (_m.step + 1) % 4;
                _m.timerA = _m.valueB;
                _m.timerB = 0.0f;
                static const uint16_t COLS[4] = { C_CRIMSON, C_VIOLET, C_GOLD, C_EMERALD };
                spawnBurst((float)CANVAS_CX, 60.0f, 7, COLS[_m.step], C_WHITE, 18.0f, 65.0f, false, 1);
            }

            if (in.justPressed && _mgTime > 0.14f) {
                bool isEmerald = (_m.step == 3) || (_m.count == 3 && _m.timerB < 0.06f);
                if (isEmerald) {
                    _m.step = 3;
                    addHitstop(0.08f);
                    addShake(4.5f);
                    addFlash(C_EMERALD, 0.08f);
                    spawnBurst((float)CANVAS_CX, 62.0f, 32, C_EMERALD, C_GOLD, 45.0f, 155.0f, true, 2);
                    resolveOutcome(true, "PERFECT BREW!");
                } else {
                    addShake(5.5f);
                    spawnBurst((float)CANVAS_CX, 62.0f, 24, C_CRIMSON, C_VIOLET, 40.0f, 140.0f, true, 2);
                    resolveOutcome(false, "WRONG BREW!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "BOILED DRY!");
            break;
        }

        // ---- 138. MG_G_LIGHTNING_ROD ----
        case MG_G_LIGHTNING_ROD: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.px      = (float)CANVAS_CX + sinf(_m.valueA) * 68.0f;

                if (in.justPressed && _mgTime > 0.14f) {
                    _m.step  = 1;
                    _m.ex[0] = _m.px;
                    if (fabsf(_m.px - (float)CANVAS_CX) <= _m.valueC) {
                        _m.flagA = true;
                        addHitstop(0.08f);
                        addShake(6.0f);
                        addFlash(C_CYAN, 0.10f);
                        spawnBurst((float)CANVAS_CX, 46.0f, 32, C_CYAN, C_GOLD, 50.0f, 165.0f, true, 2);
                        resolveOutcome(true, "HIGH VOLTAGE!");
                    } else {
                        _m.flagA = false;
                        addShake(4.2f);
                        spawnBurst(_m.px, 90.0f, 20, C_CYAN, C_STONE, 35.0f, 120.0f, true, 2);
                        resolveOutcome(false, "MISSED ROD!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "NO SPARK!");
                    return;
                }
            }
            break;
        }

        // ---- 139. MG_G_VAMPIRE_CURTAIN ----
        case MG_G_VAMPIRE_CURTAIN: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            float target = clampf((float)_m.count / (float)_m.targetCount, 0.0f, 1.0f);
            _m.valueA += (target - _m.valueA) * clampf(18.0f * dt, 0.0f, 1.0f);

            if (in.justPressed && _mgTime > 0.06f) {
                _m.count++;
                _m.actionTimer = 0.12f;
                addShake(2.0f);
                spawnBurst((float)CANVAS_CX, 66.0f, 8, C_GOLD, C_WHITE, 25.0f, 95.0f, false, 1);

                if (_m.count >= _m.targetCount) {
                    _m.valueA = 1.0f;
                    addHitstop(0.08f);
                    addShake(5.8f);
                    addFlash(C_GOLD, 0.11f);
                    spawnBurst((float)CANVAS_CX, 64.0f, 32, C_GOLD, C_WHITE, 55.0f, 165.0f, true, 2);
                    resolveOutcome(true, "SUNBLASTED!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO DARK!!");
            break;
        }

        default: break;
    }
}

// =========================================================================
//                             RENDER DISPATCH
// =========================================================================

void RedWareGame::renderStageSpooky(GfxCanvas& gfx) {
    switch (_curMg) {
        // ---- 128. MG_G_BAT_SWARM ----
        case MG_G_BAT_SWARM: {
            // Dark gothic vampire cavern!
            gfx.fillGradientV(0, 92, 10, 6, 24, 28, 12, 48);
            // Jagged hanging stone stalactites
            for (int x = 6; x < CANVAS_W; x += 34) {
                int sh = 14 + ((x * 5) % 14);
                gfx.fillTriangle(x, 0, x + 22, 0, x + 11, sh, C_STONE_DK);
            }
            // Glowing violet cavern crystals on background walls
            gfx.fillTriangle(16, 92, 22, 70, 28, 92, C_VIOLET);
            gfx.fillTriangle(238, 92, 245, 68, 252, 92, C_CYAN);
            // Cobblestone cavern floor (y=92..104)
            gfx.fillRect(0, 92, CANVAS_W, 12, C_STONE_DK);
            gfx.drawHLine(0, 92, CANVAS_W, C_VIOLET);

            // Red running & leaping through cave!
            gfx.fillEllipseShadow((int)_m.px, 94, _m.onGround ? 14 : 9, 3);
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((!_m.onGround || _outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_RUN);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _globalTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // 2 Swooping Pixel Vampire Bats!
            for (int i = 0; i < 2; ++i) {
                int bx = (int)_m.ex[i], by = (int)_m.ey[i];
                if (bx < -24 || bx > CANVAS_W + 24) continue;
                if (_m.eType[i] == 0 && bx > 60 && bx < 160) {
                    gfx.drawDottedLine(bx - 12, by, 54, 82, C_CRIMSON, 6);
                }
                drawVampireBat(gfx, bx, by, _globalTime + (float)i * 0.7f);
            }

            // Bat dodge counter pips top-right
            for (int i = 0; i < 2; ++i) {
                int cx = 222 + i * 16;
                gfx.fillCircle(cx, 12, 5, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(cx, 12, 5, C_WHITE);
            }
            break;
        }

        // ---- 129. MG_G_COFFIN_SHUT ----
        case MG_G_COFFIN_SHUT: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            // Red straining to hold coffin closed on left!
            int pushOff = (_m.actionTimer > 0.0f) ? 3 : 0;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_ATTACK, _globalTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 64 + pushOff, 94, 2, false);

            // Heavy gothic coffin box base (x=96..180, y=54..96)
            gfx.fillRoundedRect(96, 54, 84, 42, C_WOOD_DARK);
            gfx.drawRect(96, 54, 84, 42, C_OUTLINE);
            // Dark spooky interior revealed as lid rises!
            int openPx = (int)(clampf(_m.valueA, 0.0f, 1.0f) * 26.0f);
            gfx.fillRect(102, 56, 72, 24, C_BLACK);

            if (openPx > 2) {
                // Spooky glowing vampire eyes & bony fingers pushing lid!
                int ey = 66 - openPx / 3;
                gfx.fillCircleBlend50(138, ey, 14, C_CRIMSON);
                gfx.fillRect(126, ey - 2, 6, 4, C_RED_BRIGHT);
                gfx.fillRect(144, ey - 2, 6, 4, C_RED_BRIGHT);
                gfx.putPixel(129, ey - 1, C_GOLD);
                gfx.putPixel(147, ey - 1, C_GOLD);
                // Bony fingers gripping coffin rim
                gfx.fillRect(110, 54 - openPx / 2, 4, 8, C_CREAM);
                gfx.fillRect(162, 54 - openPx / 2, 4, 8, C_CREAM);
            }

            // Creaky wooden coffin lid rising upward proportional to openPx!
            int lidY = 48 - openPx;
            gfx.fillRoundedRect(92, lidY, 92, 16, C_WOOD);
            gfx.drawRect(92, lidY, 92, 16, C_OUTLINE);
            gfx.drawHLine(96, lidY + 3, 84, C_AMBER);
            // Ornate brass cross on coffin lid
            gfx.fillRect(136, lidY + 3, 4, 10, C_GOLD);
            gfx.fillRect(131, lidY + 6, 14, 3, C_GOLD);

            // Shiny gold padlock snapping shut on win!
            if (_outcome == Outcome::WON) {
                gfx.drawCircle(138, 56, 6, C_GOLD);
                gfx.fillRoundedRect(130, 58, 16, 13, C_GOLD);
                gfx.drawRect(130, 58, 16, 13, C_OUTLINE);
                gfx.fillCircle(138, 64, 2, C_OUTLINE);
            }

            // Shut progress meter across top!
            float shut01 = clampf(1.0f - _m.valueA, 0.0f, 1.0f);
            MgScenes::drawMeterBar(gfx, 74, 11, 120, 9, shut01, (shut01 > 0.7f) ? C_EMERALD : C_GOLD);
            break;
        }

        // ---- 130. MG_G_GHOST_PEEK ----
        case MG_G_GHOST_PEEK: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            static const int TX[3] = { 64, 134, 204 };

            // Draw peeking Ghost Hunter BEHIND chosen tombstone so it genuinely peeks out!
            if (_m.step == 1 || _m.step == 2) {
                int gx = TX[_m.count];
                int gy = 76 - (int)(_m.valueA * 32.0f);
                gfx.fillCircleBlend50(gx, gy, 20, (_m.step == 2) ? C_GOLD : C_CYAN);
                uint8_t gFr = GfxCanvas::animFrame(SPR_GHOST_HUNTER, (_m.step == 2) ? ANIM_HIT : ANIM_SPECIAL, _globalTime * 2.2f);
                gfx.drawSprite(SPR_GHOST_HUNTER, gFr, gx, gy, 2, false,
                               (_m.step == 2) ? TINT_GOLD : TINT_CYAN);
            }

            // 3 Moonlit Graveyard Tombstones!
            for (int i = 0; i < 3; ++i) {
                drawTombstone(gfx, TX[i], 96);
            }

            // Golden lantern beam trapping ghost on win, or urgent [!] cue during peek!
            if (_m.step == 1) {
                int gx = TX[_m.count];
                gfx.drawTextOutlinedCentered(gx, 14, "BOO!", C_CYAN, C_OUTLINE, 2);
            } else if (_m.step == 2) {
                int gx = TX[_m.count];
                gfx.fillTriangle(CANVAS_CX, 102, gx - 24, 18, gx + 24, 18, C_GOLD, true);
            }

            // Drifting foreground mist strip above bomb fuse
            int mOff = ((int)(_globalTime * 18.0f)) % 40;
            for (int x = -40; x < CANVAS_W + 40; x += 40) {
                gfx.fillCircleBlend50(x + mOff, 94, 8, C_TEAL);
            }
            break;
        }

        // ---- 131. MG_G_CANDLE_TRAIL ----
        case MG_G_CANDLE_TRAIL: {
            MgScenes::drawBg(gfx, BG_CHAPEL_GLASS, _mgTime);

            // Warm candlelight glow expanding as candles light up!
            if (_m.count > 0) {
                gfx.fillCircleBlend50(CANVAS_CX, 54, 24 + _m.count * 22, C_AMBER);
            }

            // Ornate draped chapel altar (x=42..226, y=76..98)
            gfx.fillRect(42, 76, 184, 22, C_STONE);
            gfx.drawRect(42, 76, 184, 22, C_STONE_DK);
            gfx.fillRect(48, 76, 172, 8, C_CRIMSON);
            gfx.drawHLine(48, 84, 172, C_GOLD);

            // 3 Altar Candles via MgScenes::drawCandle!
            static const int CX[3] = { 76, 134, 192 };
            for (int i = 0; i < 3; ++i) {
                MgScenes::drawCandle(gfx, CX[i], 54, _m.eAlive[i], _globalTime + (float)i * 0.4f);
                if (!_m.eAlive[i] && _outcome == Outcome::PENDING) {
                    bool aligned = (fabsf(_m.px - (float)CX[i]) <= _m.valueC);
                    gfx.drawCircle(CX[i], 50, aligned ? 8 : 6, aligned ? C_EMERALD : C_STONE);
                }
            }

            // Floating flaming wooden matchstick zipping over wicks!
            int mx = (int)_m.px;
            int my = (_m.actionTimer > 0.0f) ? 49 : 36;
            gfx.drawLine(mx, my, mx + 14, my - 12, C_AMBER, 3);
            gfx.fillCircle(mx, my, 3, C_CRIMSON);
            int fl = ((int)(_globalTime * 18.0f) & 1) ? 1 : -1;
            gfx.fillCircleBlend50(mx, my - 4, 8, C_ORANGE);
            gfx.fillTriangle(mx - 3, my - 1, mx + fl, my - 11, mx + 3, my - 1, C_GOLD);
            gfx.putPixel(mx, my - 4, C_WHITE);

            // Lit counter pips top-right
            for (int i = 0; i < 3; ++i) {
                int px = 212 + i * 14;
                gfx.fillCircle(px, 12, 4, _m.eAlive[i] ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(px, 12, 4, C_WHITE);
            }
            break;
        }

        // ---- 132. MG_G_ZOMBIE_HAND ----
        case MG_G_ZOMBIE_HAND: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            // Tilted crooked gravestone behind soil mound
            drawTombstone(gfx, 184, 92);

            // Green bony zombie hand bursting up from graveyard soil!
            if (_m.step >= 1) {
                int ext = (int)(_m.valueA * 38.0f);
                int topY = 86 - ext;
                uint16_t zSkin = rgb565BE(74, 198, 92);
                uint16_t zDark = rgb565BE(34, 114, 52);
                // Bony forearm & gnarled palm
                gfx.fillRect(CANVAS_CX - 6, topY + 12, 12, ext, zSkin);
                gfx.drawRect(CANVAS_CX - 6, topY + 12, 12, ext, zDark);
                gfx.fillRoundedRect(CANVAS_CX - 11, topY + 4, 22, 14, zSkin);
                gfx.drawRect(CANVAS_CX - 11, topY + 4, 22, 14, zDark);
                // 4 splayed bony fingers + thumb!
                gfx.fillRect(CANVAS_CX - 11, topY - 7, 4, 12, zSkin);
                gfx.fillRect(CANVAS_CX - 5,  topY - 10, 4, 15, zSkin);
                gfx.fillRect(CANVAS_CX + 1,  topY - 10, 4, 15, zSkin);
                gfx.fillRect(CANVAS_CX + 7,  topY - 6, 4, 11, zSkin);
                gfx.fillRect(CANVAS_CX - 16, topY + 4, 6, 4, zSkin);
                // Pale bony knuckles
                gfx.drawHLine(CANVAS_CX - 9, topY + 6, 18, C_CREAM);
            }

            // Rumbling graveyard dirt mound (foreground, strictly above y=104)
            int rumb = (_m.step == 0 && _m.timerA < 0.35f) ? ((((int)(_globalTime * 40.0f)) & 1) ? 2 : -2) : 0;
            gfx.fillCircle(CANVAS_CX + rumb, 86, 12, C_DIRT);
            gfx.fillCircle(CANVAS_CX - 13 + rumb, 90, 9, C_DIRT_TOP);
            gfx.fillCircle(CANVAS_CX + 13 + rumb, 90, 9, C_DIRT_TOP);
            gfx.fillRect(0, 92, CANVAS_W, 12, C_DIRT);
            gfx.drawHLine(0, 92, CANVAS_W, C_DIRT_TOP);

            // Red ready with giant wooden mallet!
            bool bonked = (_m.step == 2);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, bonked ? ANIM_ATTACK : ANIM_IDLE, _globalTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 74, 94, 2, false);
            MgScenes::drawHammer(gfx, CANVAS_CX - 4, bonked ? 76 : 58, bonked);

            // Giant [!] reaction cue on burst!
            if (_m.step == 1) {
                gfx.fillCircleBlend50(CANVAS_CX, 24, 16, C_RED_BRIGHT);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 14, "!", C_GOLD, C_CRIMSON, 3);
            } else if (_m.step == 2) {
                // Dizzy bonk stars!
                gfx.drawCircle(CANVAS_CX - 10, 64, 3, C_GOLD);
                gfx.drawCircle(CANVAS_CX + 12, 62, 3, C_WHITE);
            }
            break;
        }

        // ---- 133. MG_G_PUMPKIN_CARVE ----
        case MG_G_PUMPKIN_CARVE: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            // Wooden porch bench (y=88..102)
            gfx.fillRect(28, 88, 212, 14, C_WOOD);
            gfx.drawRect(28, 88, 212, 14, C_WOOD_DARK);

            // Curly green pumpkin stem on top
            gfx.fillRect(CANVAS_CX - 5, 16, 10, 14, C_GRASS);
            gfx.drawRect(CANVAS_CX - 5, 16, 10, 14, C_PINE);
            gfx.drawLine(CANVAS_CX + 5, 22, CANVAS_CX + 14, 18, C_GRASS_HI, 2);

            // Giant plump ribbed orange pumpkin (centered at 134, 58)!
            gfx.fillCircle(CANVAS_CX - 22, 58, 28, C_ORANGE);
            gfx.drawCircle(CANVAS_CX - 22, 58, 28, C_WOOD_DARK);
            gfx.fillCircle(CANVAS_CX + 22, 58, 28, C_ORANGE);
            gfx.drawCircle(CANVAS_CX + 22, 58, 28, C_WOOD_DARK);
            gfx.fillCircle(CANVAS_CX,      58, 32, rgb565BE(255, 128, 28));
            gfx.drawCircle(CANVAS_CX,      58, 32, C_WOOD_DARK);

            // Dashed carving loop path connecting the 3 glowing dots
            if (_outcome == Outcome::PENDING) {
                gfx.drawDottedLine((int)_m.ex[0], (int)_m.ey[0], (int)_m.ex[1], (int)_m.ey[1], C_AMBER, 5);
                gfx.drawDottedLine((int)_m.ex[1], (int)_m.ey[1], (int)_m.ex[2], (int)_m.ey[2], C_AMBER, 5);
                gfx.drawDottedLine((int)_m.ex[2], (int)_m.ey[2], (int)_m.ex[0], (int)_m.ey[0], C_AMBER, 5);
            }

            // 3 Carve features: 2 triangular eyes + jagged Jack-o'-Lantern grin!
            uint16_t glowCol = (((int)(_globalTime * 16.0f)) & 1) ? C_GOLD : C_CREAM;
            for (int i = 0; i < 3; ++i) {
                int dx = (int)_m.ex[i], dy = (int)_m.ey[i];
                if (_m.eAlive[i]) {
                    if (i < 2) {
                        gfx.fillTriangle(dx - 9, dy + 6, dx + 9, dy + 6, dx, dy - 8, C_OUTLINE);
                        gfx.fillTriangle(dx - 6, dy + 4, dx + 6, dy + 4, dx, dy - 5, glowCol);
                    } else {
                        // Jagged toothy grin!
                        gfx.fillRoundedRect(dx - 22, dy - 6, 44, 13, C_OUTLINE);
                        gfx.fillRect(dx - 19, dy - 4, 38, 9, glowCol);
                        gfx.fillRect(dx - 10, dy - 5, 5, 5, C_ORANGE);
                        gfx.fillRect(dx + 5,  dy - 5, 5, 5, C_ORANGE);
                        gfx.fillRect(dx - 2,  dy + 1, 5, 5, C_ORANGE);
                    }
                } else {
                    float dist = sqrtf((_m.px - _m.ex[i]) * (_m.px - _m.ex[i]) + (_m.py - _m.ey[i]) * (_m.py - _m.ey[i]));
                    bool near = (dist <= _m.valueC);
                    gfx.fillCircleBlend50(dx, dy, near ? 10 : 7, near ? C_EMERALD : C_CYAN);
                    gfx.fillCircle(dx, dy, 4, near ? C_WHITE : C_GOLD);
                    gfx.drawCircle(dx, dy, near ? 9 : 6, near ? C_EMERALD : C_WHITE);
                }
            }

            // Pixel carving knife cursor sweeping around the dots!
            if (_outcome == Outcome::PENDING) {
                int kx = (int)_m.px, ky = (int)_m.py;
                gfx.fillTriangle(kx, ky, kx + 10, ky - 5, kx + 7, ky - 11, C_WHITE);
                gfx.drawLine(kx + 8, ky - 8, kx + 17, ky - 16, C_WOOD, 4);
                gfx.fillCircle(kx, ky, 2, C_RED_BRIGHT);
            }

            // Carve progress pips top-right
            for (int i = 0; i < 3; ++i) {
                int px = 212 + i * 14;
                gfx.fillCircle(px, 12, 4, _m.eAlive[i] ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(px, 12, 4, C_WHITE);
            }
            break;
        }

        // ---- 134. MG_G_WITCH_HAT ----
        case MG_G_WITCH_HAT: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Animated swirling night wind ribbons!
            for (int i = 0; i < 5; ++i) {
                int wx = (int)fmodf(i * 58.0f + _globalTime * 88.0f, 268.0f);
                int wy = 16 + i * 14;
                gfx.drawHLine(wx, wy, 18, C_CYAN);
            }

            // Witch standing on moonlit rooftop!
            int wx = (int)_m.ex[0];
            bool aligned = (_m.step == 0 && fabsf(_m.px - _m.ex[0]) <= _m.valueC);
            if (_m.step == 0) {
                gfx.drawDottedLine(wx, 34, wx, 64, aligned ? C_EMERALD : C_VIOLET, 5);
                if (aligned) {
                    gfx.drawTextOutlinedCentered(wx, 44, "CATCH!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            AnimId wAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE;
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, wAnim, _globalTime * 1.8f);
            gfx.fillEllipseShadow(wx, 94, 15, 4);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, wx, 94, 2, false);

            // Drifting / Dropping Pointed Witch Hat!
            drawWitchHat(gfx, (int)_m.px, (int)_m.py);
            break;
        }

        // ---- 135. MG_G_WEB_WALK ----
        case MG_G_WEB_WALK: {
            // Spooky moonlit night background
            gfx.fillGradientV(0, 104, 8, 6, 22, 22, 12, 42);

            // Giant glowing concentric spiderweb spanning screen (strictly above y=104)!
            int cx = CANVAS_CX, cy = 50;
            uint16_t webCol = rgb565BE(88, 132, 166);
            for (int i = 0; i < 10; ++i) {
                float a = (float)i * (PI_F / 5.0f);
                int ex = cx + (int)(cosf(a) * 126.0f);
                int ey = cy + (int)(sinf(a) * 48.0f);
                gfx.drawLine(cx, cy, ex, ey, webCol, 1);
            }
            gfx.drawCircle(cx, cy, 18, webCol);
            gfx.drawCircle(cx, cy, 34, webCol);
            gfx.drawCircle(cx, cy, 50, webCol);

            // Taut glowing silk walkway thread (y=90) + EXIT lantern on right!
            gfx.drawHLine(16, 90, 236, (_m.step == 2) ? C_CRIMSON : C_CYAN);
            gfx.drawHLine(16, 91, 236, C_WHITE);
            gfx.fillCircleBlend50(234, 72, 14, C_EMERALD);
            gfx.fillRoundedRect(228, 64, 12, 16, C_GOLD);
            gfx.drawTextOutlined(218, 48, "EXIT", C_EMERALD, C_OUTLINE, 1);

            // Giant Spider glaring down via MgScenes::drawSpider!
            int spY = (int)_m.valueA;
            if (_m.step == 2) {
                // Blazing red glare searchlight cone!
                gfx.fillTriangle(cx, spY + 6, cx - 78, 94, cx + 78, 94, C_CRIMSON, true);
            }
            MgScenes::drawSpider(gfx, cx, spY, 4);
            // Extra big expressive spider status & glare eyes!
            if (_m.step == 0) {
                gfx.drawTextOutlined(cx + 14, spY - 6, "ZZZ", C_SKY, C_OUTLINE, 1);
            } else if (_m.step == 1) {
                gfx.drawTextOutlined(cx + 14, spY - 8, "?", C_GOLD, C_OUTLINE, 2);
            } else {
                gfx.fillCircle(cx - 3, spY - 1, 2, C_RED_BRIGHT);
                gfx.fillCircle(cx + 3, spY - 1, 2, C_RED_BRIGHT);
                gfx.drawTextOutlinedCentered(cx, spY + 12, "FREEZE!", C_RED_BRIGHT, C_OUTLINE, 1);
            }

            // Red tiptoeing or frozen still on the silk thread!
            bool moving = (_btnDownVisual && _outcome == Outcome::PENDING);
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           (moving ? ANIM_RUN : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _globalTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 90, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON :
                               (!moving && _m.step == 2 ? TINT_CYAN : TINT_NONE));
            break;
        }

        // ---- 136. MG_G_SKULL_STACK ----
        case MG_G_SKULL_STACK: {
            MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);

            // Haunted carved stone pedestal at center (x=108..160, y=84..98)
            gfx.fillRoundedRect(108, 84, 52, 14, C_STONE);
            gfx.drawRect(108, 84, 52, 14, C_OUTLINE);
            gfx.fillRect(114, 86, 40, 4, C_STONE_DK);
            gfx.drawHLine(112, 84, 44, C_VIOLET);

            // Vertical dotted alignment guide line!
            int targetX = (_m.count == 0) ? CANVAS_CX : (int)_m.ex[0];
            bool aligned = (_m.step == 0 && fabsf(_m.px - (float)targetX) <= _m.valueC);
            if (_outcome == Outcome::PENDING) {
                gfx.drawDottedLine(targetX, 34, targetX, 82, aligned ? C_EMERALD : C_STONE, 5);
            }

            // Already stacked cartoon skulls!
            for (int i = 0; i < _m.count; ++i) {
                drawCartoonSkull(gfx, (int)_m.ex[i], (int)_m.ey[i], _outcome == Outcome::WON);
            }

            // Active swinging / falling cartoon skull!
            if (_m.count < _m.targetCount) {
                int sx = (int)_m.px, sy = (int)_m.py;
                if (_m.step == 0) {
                    // Iron chain hanging from top center!
                    gfx.drawLine(CANVAS_CX, 4, sx, sy - 10, C_STONE, 2);
                    gfx.fillCircle(CANVAS_CX, 6, 3, C_GOLD);
                }
                drawCartoonSkull(gfx, sx, sy, aligned);
            }

            // Stack pips top-right
            for (int i = 0; i < 2; ++i) {
                int px = 222 + i * 16;
                gfx.fillCircle(px, 12, 5, (i < _m.count) ? C_EMERALD : C_STONE_DK);
                gfx.drawCircle(px, 12, 5, C_WHITE);
            }
            break;
        }

        // ---- 137. MG_G_POTION_COLOR ----
        case MG_G_POTION_COLOR: {
            MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);

            static const uint16_t BREW_COLS[4] = { C_CRIMSON, C_VIOLET, C_GOLD, C_EMERALD };
            static const char*    BREW_TXT[4]  = { "CRIMSON", "VIOLET", "GOLD", "EMERALD!" };
            uint16_t brewCol = BREW_COLS[_m.step & 3];

            // Witch stirring cauldron on left!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_ATTACK, _globalTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WITCH, wFr, 64, 94, 2, false);
            // Wooden stirring spoon
            int stir = (int)(sinf(_globalTime * 9.0f) * 6.0f);
            gfx.drawLine(82, 62, CANVAS_CX + stir, 60, C_WOOD, 2);

            // Crackling hearth fire under cauldron + Giant MgScenes::drawCauldron!
            int fl = ((int)(_globalTime * 18.0f) & 1) ? 2 : -2;
            gfx.fillTriangle(CANVAS_CX - 14, 94, CANVAS_CX, 80 + fl, CANVAS_CX + 14, 94, C_ORANGE);
            gfx.fillTriangle(CANVAS_CX - 8,  94, CANVAS_CX, 85 + fl, CANVAS_CX + 8,  94, C_GOLD);
            MgScenes::drawCauldron(gfx, CANVAS_CX, 74, _globalTime, brewCol);

            // Current brew color name above cauldron!
            gfx.drawTextOutlinedCentered(CANVAS_CX, 30, BREW_TXT[_m.step & 3], brewCol, C_OUTLINE, 1);

            // Crystal-clear Target Potion Swatch card on right (always EMERALD!)
            gfx.fillRoundedRect(190, 32, 64, 52, rgb565BE(18, 14, 34));
            gfx.drawRect(190, 32, 64, 52, (_m.step == 3) ? C_EMERALD : C_WHITE);
            gfx.drawTextCentered(222, 37, "MATCH!", C_CREAM, 1, false);
            // Glowing emerald target flask icon
            gfx.fillCircleBlend50(222, 60, 12, C_EMERALD);
            gfx.fillCircle(222, 61, 8, C_EMERALD);
            gfx.fillRect(219, 48, 6, 6, C_WHITE);
            gfx.drawCircle(222, 61, 8, C_WHITE);
            gfx.drawTextOutlinedCentered(222, 73, "GREEN", C_EMERALD, C_OUTLINE, 1);
            break;
        }

        // ---- 138. MG_G_LIGHTNING_ROD ----
        case MG_G_LIGHTNING_ROD: {
            MgScenes::drawBg(gfx, BG_STORM_CLIFF, _mgTime);

            // Gothic stone tower base & tapered iron Lightning Spire at center!
            gfx.fillRoundedRect(CANVAS_CX - 18, 80, 36, 16, C_STONE);
            gfx.drawRect(CANVAS_CX - 18, 80, 36, 16, C_OUTLINE);
            gfx.fillTriangle(CANVAS_CX - 10, 82, CANVAS_CX + 10, 82, CANVAS_CX, 46, C_STONE);
            gfx.drawLine(CANVAS_CX - 10, 82, CANVAS_CX, 46, C_WHITE, 1);
            gfx.drawLine(CANVAS_CX + 10, 82, CANVAS_CX, 46, C_OUTLINE, 1);
            // Tesla copper induction rings
            gfx.drawHLine(CANVAS_CX - 9, 64, 18, C_AMBER);
            gfx.drawHLine(CANVAS_CX - 7, 56, 14, C_GOLD);

            bool aligned = (_m.step == 0 && fabsf(_m.px - (float)CANVAS_CX) <= _m.valueC);
            // Gleaming brass spire orb at (CANVAS_CX, 46)!
            if (aligned || (_m.step == 1 && _m.flagA)) {
                gfx.fillCircleBlend50(CANVAS_CX, 46, 16, C_CYAN);
            }
            gfx.fillCircle(CANVAS_CX, 46, 6, (_m.step == 1 && _m.flagA) ? C_WHITE : C_GOLD);
            gfx.drawCircle(CANVAS_CX, 46, 6, C_OUTLINE);

            // Drifting dark rumbling thundercloud overhead!
            int cx = (int)_m.px;
            uint16_t clDark = rgb565BE(34, 40, 68);
            uint16_t clMid  = rgb565BE(54, 62, 98);
            gfx.fillCircle(cx - 16, 22, 10, clDark);
            gfx.fillCircle(cx + 16, 22, 10, clDark);
            gfx.fillCircle(cx,      18, 13, clMid);
            gfx.fillRoundedRect(cx - 22, 20, 44, 10, clDark);
            // Crackling static belly sparks
            gfx.drawHLine(cx - 12, 28, 24, aligned ? C_CYAN : C_GOLD);

            if (aligned && _outcome == Outcome::PENDING) {
                gfx.drawDottedLine(cx, 30, CANVAS_CX, 42, C_CYAN, 4);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 34, "ZAP!", C_CYAN, C_OUTLINE, 1);
            }

            // Dramatic jagged lightning bolt on tap!
            if (_m.step == 1) {
                int bx = (int)_m.ex[0];
                if (_m.flagA) {
                    drawLightningBolt(gfx, bx, 26, CANVAS_CX, 46);
                } else {
                    drawLightningBolt(gfx, bx, 26, bx, 90);
                }
            }
            break;
        }

        // ---- 139. MG_G_VAMPIRE_CURTAIN ----
        case MG_G_VAMPIRE_CURTAIN: {
            // Dark gothic parlor backdrop
            gfx.fillGradientV(0, 92, 20, 10, 26, 36, 14, 34);
            for (int x = 8; x < CANVAS_W; x += 24) {
                gfx.drawVLine(x, 0, 92, rgb565BE(44, 18, 42));
            }
            gfx.fillRect(0, 90, CANVAS_W, 14, C_WOOD_DARK);
            gfx.drawHLine(0, 90, CANVAS_W, C_WOOD);

            // Towering Gothic Castle Window (x=62..206, y=14..88) revealing bright sunny sky!
            gfx.fillRect(62, 14, 144, 74, C_SKY);
            gfx.fillCircleBlend50(CANVAS_CX, 38, 24, C_GOLD);
            gfx.fillCircle(CANVAS_CX, 38, 14, C_CREAM);
            // Window mullions
            gfx.drawVLine(CANVAS_CX, 14, 74, C_WOOD_DARK);
            gfx.drawHLine(62, 48, 144, C_WOOD_DARK);

            // Expanding dazzling golden sunbeam pouring through opening!
            int openHalf = (int)(clampf(_m.valueA, 0.0f, 1.0f) * 68.0f);
            if (openHalf > 2) {
                gfx.fillTriangle(CANVAS_CX - openHalf, 16, CANVAS_CX + openHalf, 16,
                                 CANVAS_CX, 98, C_GOLD, true);
                gfx.fillRectBlend50(CANVAS_CX - openHalf, 16, openHalf * 2, 74, C_GOLD);
            }

            // Heavy pleated crimson velvet curtains parting left & right!
            int curtW = 74 - openHalf;
            if (curtW < 10) curtW = 10;
            // Left curtain panel
            gfx.fillRect(60, 14, curtW, 76, C_CRIMSON);
            for (int x = 64; x < 60 + curtW - 2; x += 8) {
                gfx.drawVLine(x, 14, 76, rgb565BE(154, 16, 36));
            }
            gfx.drawVLine(60 + curtW - 1, 14, 76, C_GOLD);
            // Right curtain panel
            int rx0 = 208 - curtW;
            gfx.fillRect(rx0, 14, curtW, 76, C_CRIMSON);
            for (int x = rx0 + 4; x < 206; x += 8) {
                gfx.drawVLine(x, 14, 76, rgb565BE(154, 16, 36));
            }
            gfx.drawVLine(rx0, 14, 76, C_GOLD);
            // Brass curtain rod across top
            gfx.fillRect(54, 12, 160, 4, C_GOLD);
            gfx.fillCircle(54, 14, 3, C_GOLD);
            gfx.fillCircle(214, 14, 3, C_GOLD);

            // Red yanking the golden curtain pull-cord on left!
            int tug = (_m.actionTimer > 0.0f) ? 3 : 0;
            gfx.drawLine(56, 16, 42, 66 + tug, C_GOLD, 2);
            gfx.fillCircle(42, 68 + tug, 3, C_GOLD);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _globalTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 32, 94, 2, false);

            // Vampire Wolf hissing in center parlor (sizzling in sunlight!)
            int shakeW = (_m.valueA > 0.35f) ? ((((int)(_globalTime * 36.0f)) & 1) ? 2 : -2) : 0;
            // Dramatic flared vampire collar cape behind Wolf!
            gfx.fillTriangle(CANVAS_CX - 22 + shakeW, 92, CANVAS_CX + 22 + shakeW, 92, CANVAS_CX + shakeW, 44, C_NIGHT);
            gfx.fillTriangle(CANVAS_CX - 15 + shakeW, 56, CANVAS_CX - 10 + shakeW, 42, CANVAS_CX - 4 + shakeW, 56, C_CRIMSON);
            gfx.fillTriangle(CANVAS_CX + 15 + shakeW, 56, CANVAS_CX + 10 + shakeW, 42, CANVAS_CX + 4 + shakeW, 56, C_CRIMSON);

            AnimId vAnim = (_outcome == Outcome::WON) ? ANIM_DEATH :
                           ((_m.valueA > 0.4f) ? ANIM_HIT : ANIM_ATTACK);
            SpriteTint vTint = (_outcome == Outcome::WON) ? TINT_WHITE :
                               ((_m.actionTimer > 0.0f) ? TINT_GOLD : TINT_NONE);
            uint8_t vFr = GfxCanvas::animFrame(SPR_WOLF, vAnim, _globalTime * 2.2f, _outcome != Outcome::WON);
            gfx.drawSpriteFeet(SPR_WOLF, vFr, CANVAS_CX + shakeW, 94, 2, true, vTint);

            // Sunlight curtain progress bar across top (clear of top-left command text)!
            MgScenes::drawMeterBar(gfx, 92, 3, 114, 8, _m.valueA, (_m.valueA > 0.7f) ? C_GOLD : C_AMBER);
            break;
        }

        default: break;
    }
}
