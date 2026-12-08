#include "game.h"
#include "game_colors.h"
#include <Arduino.h>
#include <math.h>

bool RedWareGame::initPack3() {
    switch (_curMg) {
        case MG_WISP_LANTERN: {
            _cmdText    = "WARM UP!";
            _hintText   = "HOLD TO KEEP IN GOLD";
            _mgDuration = 4.4f / _speedMult;
            _m.valueA   = 0.16f; // heat 0..1 (sweet band = 0.48..0.78, boom at 1.0)
            _m.valueB   = 0.0f;  // cumulative time in gold band (need 0.72s)
            _m.valueC   = 0.48f; // band min
            _m.valueD   = 0.78f - (_diffLevel - 1) * 0.04f; // band max
            return true;
        }
        case MG_BRIDGE_DASH: {
            _cmdText    = "BRAKE!";
            _hintText   = "HOLD TO STOP ON PAD";
            _mgDuration = 4.0f / _speedMult;
            _m.px       = 18.0f;
            _m.pvx      = (145.0f + _diffLevel * 18.0f) * _speedMult;
            _m.ex[0]    = 148.0f + (_diffLevel - 1) * 10.0f; // pad start
            _m.ex[1]    = 216.0f;                             // pad end (cliff at 226!)
            _m.flagA    = false; // braking engaged
            return true;
        }
        case MG_STRANGER_DOOR: {
            _cmdText    = "LOCK FOE!";
            _hintText   = "LET FAMILY IN!";
            _mgDuration = 2.95f / _speedMult;
            _m.flagA    = ((esp_random() % 100) < 55); // true = FOE, false = FAMILY
            // Visitor sprite selection
            if (_m.flagA) _m.eType[0] = (esp_random() & 1) ? SPR_STRANGER : SPR_WOLF_DISGUISE;
            else          _m.eType[0] = (esp_random() & 1) ? SPR_MOTHER   : SPR_GRANDMA;
            _m.valueA   = 0.0f; // peephole iris open 0..1
            _m.actionDone = false;
            addShake(3.0f); // KNOCK KNOCK!
            return true;
        }
        case MG_WOLF_TUG: {
            _cmdText    = "PULL!!";
            _hintText   = "MASH TO PULL IN MUD!";
            _mgDuration = 3.8f / _speedMult;
            _m.valueA   = 0.0f; // rope offset (-42 = WIN left, +42 = FAIL right)
            _m.valueB   = (24.0f + _diffLevel * 7.0f) * _speedMult; // wolf pull rightward
            return true;
        }
        case MG_STAR_WISH: {
            _cmdText    = "MAKE A WISH!";
            _hintText   = "TAP STAR IN MOON";
            _mgDuration = 4.0f / _speedMult;
            _m.ex[0]    = 134.0f; // Moon wish ring center X
            _m.ey[0]    = 46.0f;  // Moon wish ring center Y
            _m.valueA   = 0.0f;   // comet parameter t (crosses center at t=0.5)
            _m.valueB   = (0.58f + _diffLevel * 0.11f) * _speedMult; // sweeps/sec
            _m.valueC   = 19.0f - (_diffLevel - 1) * 2.5f; // ring radius
            _m.flagA    = false;
            return true;
        }
        case MG_BELL_RING: {
            _cmdText       = "RING 3X!";
            _hintText      = "TAP IN GOLD CENTER";
            _mgDuration    = 4.6f / _speedMult;
            _m.count       = 0; // clean rings
            _m.targetCount = 3;
            _m.valueA      = -1.0f; // phase radians
            _m.valueB      = (4.0f + _diffLevel * 0.55f) * _speedMult; // swing angular speed
            _m.actionTimer = 0.0f;  // golden soundwave ring timer
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_BASKET_TOSS: {
            _cmdText    = "TOSS APPLE!";
            _hintText   = "AIM INTO WINDOW";
            _mgDuration = 4.0f / _speedMult;
            _m.px       = 44.0f;
            _m.py       = 78.0f;
            _m.step     = 0; // 0=aiming, 1=apple flying
            _m.valueA   = 0.45f; // aim angle radians (0.35 .. 1.25)
            _m.valueB   = (1.45f + _diffLevel * 0.30f) * _speedMult; // oscillation rad/s
            _m.ex[0]    = 222.0f; // Grandma window X
            _m.ey[0]    = 36.0f;  // Grandma window Y
            return true;
        }
        default: return false;
    }
}

// =========================================================================
//               18. MG_WISP_LANTERN (SNOWY CABIN HEARTH PUMP)
// =========================================================================

void RedWareGame::updateMgWispLantern(float dt, const InputState& in) {
    if (in.down) {
        _m.valueA += (0.82f + _diffLevel * 0.08f) * _speedMult * dt;
        if ((esp_random() % 2) == 0) {
            spawnBurst(128.0f, 82.0f, 1, C_GOLD, C_ORANGE, 18.0f, 60.0f, false, 2);
        }
    } else {
        _m.valueA -= (0.48f + _diffLevel * 0.06f) * _speedMult * dt;
    }
    if (_m.valueA < 0.0f) _m.valueA = 0.0f;

    if (_m.valueA >= 1.0f) {
        spawnBurst(128.0f, 76.0f, 34, C_ORANGE, C_CRIMSON, 60.0f, 165.0f, true, 2);
        resolveOutcome(false, "OVERHEATED!");
        return;
    }

    if (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD) {
        _m.valueB += dt;
        if (_m.valueB >= 0.72f / (0.85f + 0.15f * _speedMult)) {
            addHitstop(0.06f);
            spawnBurst(128.0f, 72.0f, 30, C_GOLD, C_CREAM, 45.0f, 140.0f, false, 2);
            resolveOutcome(true, "COZY WARM!");
            return;
        }
    }

    if (_mgTime >= _mgDuration) resolveOutcome(false, "BRRR! COLD!");
}

void RedWareGame::renderMgWispLantern(GfxCanvas& gfx) {
    // Snowy midnight winter birch grove!
    gfx.fillGradientV(0, 92, 10, 22, 46, 26, 48, 86);
    gfx.fillRect(0, 90, CANVAS_W, 18, rgb565BE(204, 228, 248));
    gfx.drawHLine(0, 90, CANVAS_W, C_WHITE);

    // Falling crisp pixel snowflakes!
    for (int i = 0; i < 18; ++i) {
        int sx = (int)(fmodf(i * 37.0f + sinf(_mgTime * 2.0f + i) * 6.0f + 268.0f, 268.0f));
        int sy = (int)(fmodf(i * 19.0f + _mgTime * 28.0f, 92.0f));
        gfx.putPixel(sx, sy, C_WHITE);
    }

    // Warm campfire hearth center!
    int flameH = 6 + (int)(_m.valueA * 34.0f);
    gfx.fillCircleBlend50(128, 82, 12 + flameH, (_m.valueA > _m.valueD) ? C_CRIMSON : C_AMBER);
    gfx.fillRect(114, 86, 28, 6, C_WOOD_DARK);
    gfx.fillTriangle(116, 86, 128, 86 - flameH, 140, 86, (_m.valueA > _m.valueD) ? C_RED_BRIGHT : C_ORANGE);
    gfx.fillTriangle(121, 86, 128, 86 - (flameH * 2 / 3), 135, 86, C_GOLD);

    // Red & Lost Wisp warming up beside the hearth!
    bool warm = (_m.valueA >= _m.valueC && _m.valueA <= _m.valueD);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED,       warm ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
    uint8_t wFr = GfxCanvas::animFrame(SPR_LOST_WISP, warm ? ANIM_RUN     : ANIM_IDLE, _mgTime * 1.5f);
    gfx.drawSpriteFeet(SPR_RED,       rFr, 76,  92, 2, false);
    gfx.drawSpriteFeet(SPR_LOST_WISP, wFr, 174, 90, 1, true, warm ? TINT_GOLD : TINT_CYAN);

    // Warmth progress ring around flame
    float p = clampf(_m.valueB / (0.72f / (0.85f + 0.15f * _speedMult)), 0.0f, 1.0f);
    if (p > 0.02f) {
        gfx.fillRect(94, 16, 68, 8, C_OUTLINE);
        gfx.fillRect(96, 18, (int)(64 * p), 4, C_EMERALD);
        gfx.drawRect(94, 16, 68, 8, C_WHITE);
    }

    // Vertical Heat Thermometer on right (x = 224..242, y = 14..94)
    int tx = 224, ty = 14, th = 80;
    gfx.fillRect(tx, ty, 18, th, C_OUTLINE);
    // Sweet gold zone highlight
    int gy1 = ty + th - (int)(_m.valueD * th);
    int gy0 = ty + th - (int)(_m.valueC * th);
    gfx.fillRect(tx + 2, gy1, 14, gy0 - gy1, C_GOLD);
    // Red danger top
    gfx.fillRect(tx + 2, ty + 2, 14, gy1 - ty - 2, rgb565BE(120, 22, 34));
    // Current heat bar
    int curH = (int)(_m.valueA * (th - 4));
    uint16_t barCol = (_m.valueA > _m.valueD) ? C_RED_BRIGHT : (warm ? C_EMERALD : C_CYAN);
    gfx.fillRect(tx + 5, ty + th - 2 - curH, 8, curH, barCol);
    gfx.drawRect(tx, ty, 18, th, C_WHITE);
}

// =========================================================================
//                19. MG_BRIDGE_DASH (GORGE MINECART BRAKE!)
// =========================================================================

void RedWareGame::updateMgBridgeDash(float dt, const InputState& in) {
    if (in.down && _mgTime > 0.14f) _m.flagA = true;
    if (_m.flagA && in.down) {
        float decel = (255.0f + _diffLevel * 18.0f) * _speedMult;
        _m.pvx -= decel * dt;
        if (_m.pvx < 0.0f) _m.pvx = 0.0f;
        if (_m.pvx > 10.0f) {
            addShake(1.6f);
            spawnBurst(_m.px - 6.0f, 76.0f, 2, C_GOLD, C_WHITE, 25.0f, 80.0f, true, 1);
        }
    }

    _m.px += _m.pvx * dt;

    if (_m.px > 228.0f) {
        // Plunged off the broken bridge!
        resolveOutcome(false, "SPLASH!!");
        return;
    }
    if (_m.flagA && _m.pvx <= 1.0f) {
        if (_m.px >= _m.ex[0] && _m.px <= _m.ex[1] + 6.0f) {
            addHitstop(0.06f);
            spawnBurst(_m.px, 68.0f, 26, C_EMERALD, C_GOLD, 45.0f, 130.0f, true, 2);
            resolveOutcome(true, "NAILED IT!");
        } else {
            resolveOutcome(false, "STOPPED SHORT!");
        }
        return;
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
}

void RedWareGame::renderMgBridgeDash(GfxCanvas& gfx) {
    // Deep cyan-slate mountain river gorge!
    gfx.fillGradientV(0, 88, 22, 42, 68, 42, 92, 126);
    // Rushing foaming rapids below (y = 88..106)
    gfx.fillRect(0, 88, CANVAS_W, 20, rgb565BE(26, 118, 178));
    for (int x = -16; x < CANVAS_W + 16; x += 22) {
        int wx = x + ((int)(_mgTime * 75.0f) % 22);
        gfx.drawHLine(wx, 94, 12, C_CYAN);
        gfx.drawHLine(wx + 6, 100, 10, C_WHITE);
    }

    // Wooden bridge deck & trestle pillars (x = 0..226, broken cliff edge at 226!)
    gfx.fillRect(0, 74, 226, 6, C_WOOD);
    gfx.drawHLine(0, 73, 226, C_STONE);
    for (int x = 20; x < 220; x += 48) {
        gfx.fillRect(x, 80, 8, 28, C_WOOD_DARK);
    }
    // Jagged broken bridge end!
    gfx.fillTriangle(226, 74, 236, 76, 226, 80, C_WOOD_DARK);

    // Emerald-gold STOP PAD!
    int p0 = (int)_m.ex[0], p1 = (int)_m.ex[1];
    gfx.fillRect(p0, 72, p1 - p0, 5, C_EMERALD);
    gfx.drawHLine(p0, 71, p1 - p0, C_GOLD);
    gfx.drawTextOutlinedCentered((p0 + p1) / 2, 54, "STOP", C_EMERALD, C_OUTLINE, 1);

    // Sister Wren waving flag on safe end!
    uint8_t wrFr = GfxCanvas::animFrame(SPR_WREN, ANIM_IDLE, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_WREN, wrFr, p1 + 6, 74, 1, true);

    // Speeding wooden minecart + Red!
    int mx = (int)_m.px;
    int my = (_m.px > 226.0f) ? 74 + (int)((_m.px - 226.0f) * 1.4f) : 72;
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_SPECIAL, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_RED, rFr, mx, my - 4, 1, false);
    gfx.fillRoundedRect(mx - 12, my - 10, 24, 10, C_WOOD);
    gfx.drawRect(mx - 12, my - 10, 24, 10, C_GOLD);
    gfx.fillCircle(mx - 7, my, 3, C_STONE);
    gfx.fillCircle(mx + 7, my, 3, C_STONE);
}

// =========================================================================
//               20. MG_STRANGER_DOOR (MIDNIGHT PEEPHOLE BOUNCER!)
// =========================================================================

void RedWareGame::updateMgStrangerDoor(float dt, const InputState& in) {
    (void)dt;
    _m.valueA = clampf((_mgTime - 0.08f) * 4.0f, 0.0f, 1.0f);

    if (_mgTime > 0.25f && in.justPressed) {
        _m.actionDone = true;
        if (_m.flagA) {
            addHitstop(0.07f);
            addShake(4.0f);
            spawnBurst(CANVAS_CX, 56.0f, 22, C_GOLD, C_WHITE, 40.0f, 125.0f, false, 2);
            resolveOutcome(true, "LOCKED OUT!");
        } else {
            resolveOutcome(false, "THAT'S FAMILY!");
        }
        return;
    }
    if (_mgTime >= _mgDuration) {
        resolveOutcome(!_m.flagA, _m.flagA ? "LET FOE IN!!" : "WELCOME IN!");
    }
}

void RedWareGame::renderMgStrangerDoor(GfxCanvas& gfx) {
    // Heavy dark oak cottage door filling the screen!
    gfx.fillGradientV(0, 106, 48, 28, 22, 32, 18, 14);
    for (int x = 14; x < CANVAS_W; x += 28) gfx.drawVLine(x, 0, 106, C_WOOD_DARK);

    // Circular brass Peephole Viewport centered at (134, 54)!
    int r = (int)(36.0f * _m.valueA);
    if (r > 2) {
        uint16_t bgCol = _m.flagA ? rgb565BE(34, 10, 38) : rgb565BE(46, 36, 22);
        gfx.fillCircle(CANVAS_CX, 54, r, bgCol);
        if (_m.valueA > 0.55f) {
            SpriteId sp = (SpriteId)_m.eType[0];
            uint8_t fr = GfxCanvas::animFrame(sp, _m.flagA ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.5f);
            gfx.drawSprite(sp, fr, CANVAS_CX, 58, 2, false);
        }
        uint16_t rim = _m.flagA ? C_CRIMSON : C_GOLD;
        gfx.drawRingThick(CANVAS_CX, 54, r + 2, 3, rim);
        gfx.drawCircle(CANVAS_CX, 54, r + 4, C_OUTLINE);
    }

    // Iron deadbolt latch slamming shut when locked!
    int boltX = _m.actionDone ? 186 : 226;
    gfx.fillRect(boltX, 46, 46, 14, C_STONE);
    gfx.drawRect(boltX, 46, 46, 14, C_WHITE);
    gfx.fillCircle(boltX + 8, 53, 4, C_GOLD);

    // Comic "KNOCK!" bubble on left during first 0.5s
    if (_mgTime < 0.55f) {
        gfx.drawTextOutlined(16, 42, "KNOCK!", C_CREAM, C_OUTLINE, 1);
    }
}

// =========================================================================
//                   21. MG_WOLF_TUG (MUD PIT TUG-OF-WAR!)
// =========================================================================

void RedWareGame::updateMgWolfTug(float dt, const InputState& in) {
    // Wolf & Boar pull right continuously
    _m.valueA += _m.valueB * dt;

    if (in.justPressed) {
        _m.valueA -= (13.5f - _diffLevel * 1.2f);
        _m.actionTimer = 0.12f;
        addShake(2.2f);
        spawnBurst(78.0f + _m.valueA, 88.0f, 5, C_GRASS_HI, C_DIRT_TOP, 20.0f, 65.0f, true, 1);
    }
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_m.valueA <= -40.0f) {
        addHitstop(0.07f);
        spawnBurst(CANVAS_CX, 90.0f, 34, C_DIRT_TOP, C_AMBER, 55.0f, 160.0f, true, 2);
        resolveOutcome(true, "IN THE MUD!");
        return;
    }
    if (_m.valueA >= 40.0f || _mgTime >= _mgDuration) {
        resolveOutcome(false, "MUDDY RED!");
    }
}

void RedWareGame::renderMgWolfTug(GfxCanvas& gfx) {
    // Bright sunny green meadow!
    gfx.fillGradientV(0, 88, 76, 174, 250, 174, 232, 255);
    gfx.fillCircle(42, 22, 12, C_GOLD);
    gfx.fillRect(0, 86, CANVAS_W, 22, C_GRASS);
    gfx.drawHLine(0, 86, CANVAS_W, C_GRASS_HI);

    // Bubbling brown MUD PIT right in the middle (x = 104..164)!
    gfx.fillRoundedRect(104, 84, 60, 22, rgb565BE(78, 48, 26));
    gfx.drawHLine(106, 86, 56, rgb565BE(118, 76, 42));
    // Mud bubbles
    int b1 = ((int)(_mgTime * 10.0f)) % 5;
    gfx.drawCircle(122, 92, 2 + (b1 & 1), rgb565BE(148, 102, 58));
    gfx.drawCircle(146, 94, 2 + ((b1 + 1) & 1), rgb565BE(148, 102, 58));

    int shift = (int)_m.valueA;
    // Taut braided rope spanning between teams!
    gfx.drawLine(34 + shift, 74, 234 + shift, 74, C_CREAM, 3);
    gfx.drawLine(34 + shift, 75, 234 + shift, 75, C_AMBER, 1);
    // Red center ribbon flag on rope
    gfx.fillTriangle(CANVAS_CX + shift, 74, CANVAS_CX + shift - 5, 84, CANVAS_CX + shift + 5, 84, C_CRIMSON);
    // Win marker line on left of pit!
    gfx.drawVLine(94, 62, 26, C_EMERALD);

    // Team Red (left: Red + Woodcutter)
    uint8_t rFr  = GfxCanvas::animFrame(SPR_RED,        _m.actionTimer > 0 ? ANIM_ATTACK : ANIM_RUN, _mgTime * 2.0f);
    uint8_t wcFr = GfxCanvas::animFrame(SPR_WOODCUTTER, _m.actionTimer > 0 ? ANIM_ATTACK : ANIM_RUN, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_WOODCUTTER, wcFr, 40 + shift, 90, 1, true);
    gfx.drawSpriteFeet(SPR_RED,        rFr,  72 + shift, 90, 1, true);

    // Team Wolf (right: Wolf + Wild Boar)
    uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_RUN, _mgTime * 2.0f);
    uint8_t bFr = GfxCanvas::animFrame(SPR_BOAR, ANIM_RUN, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_WOLF, wFr, 194 + shift, 90, 1, false);
    gfx.drawSpriteFeet(SPR_BOAR, bFr, 228 + shift, 90, 1, false);
}

// =========================================================================
//                 22. MG_STAR_WISH (SHOOTING STAR ALIGNMENT!)
// =========================================================================

void RedWareGame::updateMgStarWish(float dt, const InputState& in) {
    _m.valueA += _m.valueB * dt;
    if (_m.valueA > 1.15f) _m.valueA -= 1.25f; // Second comet pass if still pending!

    // Comet diagonal path passes straight through (134, 46) at valueA == 0.5!
    float sx = 14.0f + _m.valueA * 240.0f;
    float sy = 16.0f + _m.valueA * 60.0f;
    _m.ex[1] = sx;
    _m.ey[1] = sy;

    if ((esp_random() % 2) == 0) {
        spawnBurst(sx, sy, 1, C_GOLD, C_CYAN, 6.0f, 22.0f, false, 1);
    }

    if (_mgTime > 0.22f && in.justPressed) {
        float dx = sx - _m.ex[0], dy = sy - _m.ey[0];
        if (sqrtf(dx * dx + dy * dy) <= _m.valueC + 7.0f) {
            addHitstop(0.08f);
            spawnBurst(_m.ex[0], _m.ey[0], 42, C_GOLD, C_CYAN, 55.0f, 170.0f, false, 2);
            resolveOutcome(true, "WISH GRANTED!");
        } else {
            resolveOutcome(false, "MISSED STAR!");
        }
        return;
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "FADED AWAY!");
}

void RedWareGame::renderMgStarWish(GfxCanvas& gfx) {
    // Deep starry indigo hill + shimmering reflected lake!
    gfx.fillGradientV(0, 76, 6, 8, 28, 22, 18, 56);
    gfx.fillGradientV(76, 106, 16, 26, 58, 8, 12, 34); // Shimmering lake!

    // Aurora glow on win!
    if (_outcome == Outcome::WON) {
        gfx.fillRectBlend50(0, 14, CANVAS_W, 24, C_EMERALD);
        gfx.fillRectBlend50(0, 32, CANVAS_W, 22, C_CYAN);
    }

    // Twinkling constellations
    for (int i = 0; i < 24; ++i) {
        int x = (i * 43 + 11) % CANVAS_W;
        int y = 6 + ((i * 23) % 64);
        gfx.putPixel(x, y, (((int)(_mgTime * 5.0f) + i) & 3) == 0 ? C_WHITE : C_SKY);
    }

    // Hilltop silhouette left-bottom with Red & Sister Wren watching!
    gfx.fillTriangle(0, 106, 0, 74, 110, 106, C_NIGHT);
    uint8_t rFr  = GfxCanvas::animFrame(SPR_RED,  ANIM_IDLE, _mgTime);
    uint8_t wrFr = GfxCanvas::animFrame(SPR_WREN, ANIM_IDLE, _mgTime);
    gfx.drawSpriteFeet(SPR_RED,  rFr,  34, 92, 1, false);
    gfx.drawSpriteFeet(SPR_WREN, wrFr, 56, 96, 1, false);

    // Sparkling Crescent Moon Wish Ring at (134, 46)!
    float dx = _m.ex[1] - _m.ex[0], dy = _m.ey[1] - _m.ey[0];
    bool inRing = (sqrtf(dx * dx + dy * dy) <= _m.valueC + 7.0f);
    gfx.drawRingThick((int)_m.ex[0], (int)_m.ey[0], (int)_m.valueC, 2, inRing ? C_EMERALD : C_GOLD);
    gfx.fillCircle((int)_m.ex[0] - 5, (int)_m.ey[0] - 4, 5, C_CREAM);
    gfx.fillCircle((int)_m.ex[0] - 2, (int)_m.ey[0] - 6, 4, rgb565BE(16, 14, 44));

    // Blazing Shooting Star Comet + Stardust Tail!
    int cx = (int)_m.ex[1], cy = (int)_m.ey[1];
    gfx.drawLine(cx, cy, cx - 32, cy - 8, C_GOLD, 2);
    gfx.drawLine(cx, cy, cx - 18, cy - 4, C_WHITE, 2);
    gfx.fillCircleBlend50(cx, cy, 8, C_GOLD);
    gfx.fillCircle(cx, cy, 4, C_WHITE);
    // Shimmer reflection in the lake below!
    gfx.drawHLine(cx - 8, 86, 16, C_GOLD);
}

// =========================================================================
//                   23. MG_BELL_RING (CHAPEL 3-BEAT RHYTHM!)
// =========================================================================

void RedWareGame::updateMgBellRing(float dt, const InputState& in) {
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

    _m.valueA += _m.valueB * dt;
    float swing = sinf(_m.valueA); // -1 .. +1, center gold band is |swing| <= 0.42

    if (_mgTime > 0.22f && _m.cooldown <= 0.0f && in.justPressed) {
        if (fabsf(swing) <= 0.44f) {
            _m.count++;
            _m.actionTimer = 0.30f;
            _m.cooldown    = 0.24f;
            addShake(3.2f);
            addFlash(C_GOLD, 0.05f);
            spawnBurst(CANVAS_CX, 44.0f, 20, C_GOLD, C_WHITE, 50.0f, 145.0f, false, 2);
            if (_m.count >= _m.targetCount) {
                addHitstop(0.07f);
                resolveOutcome(true, "DONG!! DONG!!");
                return;
            }
        } else {
            resolveOutcome(false, "CLANK!");
            return;
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "OFF BEAT!");
}

void RedWareGame::renderMgBellRing(GfxCanvas& gfx) {
    // Gothic stained-glass chapel interior!
    gfx.fillGradientV(0, 106, 22, 10, 42, 46, 20, 62);
    // Stained-glass lancet windows left & right
    gfx.fillRoundedRect(24, 16, 28, 62, rgb565BE(44, 96, 178));
    gfx.fillRoundedRect(216, 16, 28, 62, rgb565BE(152, 42, 98));
    gfx.drawRect(24, 16, 28, 62, C_GOLD);
    gfx.drawRect(216, 16, 28, 62, C_GOLD);

    // Center gold hit zone bar behind pendulum!
    float swing = sinf(_m.valueA);
    bool inCenter = (fabsf(swing) <= 0.44f);
    gfx.fillRectBlend50(CANVAS_CX - 18, 22, 36, 48, inCenter ? C_EMERALD : C_GOLD);
    gfx.drawVLine(CANVAS_CX, 16, 56, C_WHITE);

    // Swinging Golden Chapel Bell!
    float ang = swing * 0.72f;
    int bx = CANVAS_CX + (int)(sinf(ang) * 44.0f);
    int by = 8 + (int)(cosf(ang) * 40.0f);
    gfx.drawLine(CANVAS_CX, 8, bx, by, C_WOOD, 3);
    gfx.fillCircle(bx, by, 13, C_GOLD);
    gfx.fillRect(bx - 15, by + 4, 30, 8, C_AMBER);
    gfx.drawCircle(bx, by, 13, C_WOOD_DARK);
    gfx.fillCircle(bx, by + 13, 4, C_WHITE); // clapper!

    // Expanding golden soundwave rings on clean ring!
    if (_m.actionTimer > 0.0f) {
        int rr = 18 + (int)((0.30f - _m.actionTimer) * 200.0f);
        gfx.drawRingThick(CANVAS_CX, 46, rr, 2, C_GOLD);
        gfx.drawRingThick(CANVAS_CX, 46, rr - 8, 1, C_WHITE);
    }

    // 3 Beat Progress Bells top-right
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 16, 10, 5, (i < _m.count) ? C_GOLD : C_STONE_DK);
        gfx.drawCircle(206 + i * 16, 10, 5, C_WHITE);
    }

    // Red pulling bell rope + Pip hopping!
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
    uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_RUN, _mgTime * 2.0f);
    gfx.drawLine(CANVAS_CX, 54, CANVAS_CX, 96, C_CRIMSON, 2);
    gfx.drawSpriteFeet(SPR_RED, rFr, CANVAS_CX - 14, 100, 1, false);
    gfx.drawSpriteFeet(SPR_PIP, pFr, CANVAS_CX + 26, 100 - (int)(fabsf(swing) * 8.0f), 1, true);
}

// =========================================================================
//                 24. MG_BASKET_TOSS (ORCHARD APPLE CANNON!)
// =========================================================================

void RedWareGame::updateMgBasketToss(float dt, const InputState& in) {
    if (_m.step == 0) {
        _m.valueA += _m.valueB * dt;
        if (_m.valueA > 1.24f) { _m.valueA = 1.24f; _m.valueB = -fabsf(_m.valueB); }
        if (_m.valueA < 0.34f) { _m.valueA = 0.34f; _m.valueB =  fabsf(_m.valueB); }

        if (_mgTime > 0.20f && in.justPressed) {
            _m.step   = 1; // Launch shiny red apple!
            _m.ex[1]  = 52.0f;
            _m.ey[1]  = 78.0f;
            float spd = 258.0f;
            _m.evx[1] = cosf(_m.valueA) * spd;
            _m.evy[1] = -sinf(_m.valueA) * spd;
            addShake(2.0f);
        }
        if (_mgTime >= _mgDuration) resolveOutcome(false, "DIDN'T TOSS!");
    } else if (_m.step == 1) {
        _m.evy[1] += 265.0f * dt;
        _m.ex[1]  += _m.evx[1] * dt;
        _m.ey[1]  += _m.evy[1] * dt;

        // Check Grandma's open tower window (222, 36, radius 22)!
        float dx = _m.ex[1] - _m.ex[0];
        float dy = _m.ey[1] - _m.ey[0];
        if (sqrtf(dx * dx + dy * dy) <= 22.0f) {
            addHitstop(0.07f);
            spawnBurst(_m.ex[0], _m.ey[0], 28, C_GOLD, C_RED_BRIGHT, 45.0f, 135.0f, true, 2);
            resolveOutcome(true, "CAUGHT IT!");
            return;
        }
        if (_m.ex[1] > 268.0f || _m.ey[1] > 104.0f || _m.ey[1] < -16.0f || (_m.ex[1] > 198.0f && _m.ey[1] > 56.0f)) {
            spawnBurst(_m.ex[1], _m.ey[1], 14, C_CRIMSON, C_CREAM, 30.0f, 95.0f, true, 2);
            resolveOutcome(false, "BONK!");
            return;
        }
    }
}

void RedWareGame::renderMgBasketToss(GfxCanvas& gfx) {
    // Bright sunlit orchard sky + Grandma's ivy cottage tower on right!
    gfx.fillGradientV(0, 94, 86, 178, 250, 186, 232, 255);
    gfx.fillRect(0, 92, CANVAS_W, 16, C_GRASS);
    gfx.drawHLine(0, 92, CANVAS_W, C_GRASS_HI);

    // Tall stone tower on right (x = 198..268)
    gfx.fillRect(198, 12, 70, 84, C_STONE);
    gfx.fillTriangle(192, 12, 233, -6, 274, 12, C_BRICK);
    // Open arched tower window (x = 204..242, y = 20..52)
    gfx.fillRoundedRect(204, 20, 38, 32, rgb565BE(34, 20, 18));
    gfx.drawRect(204, 20, 38, 32, C_GOLD);

    // Grandma waving from the window!
    uint8_t gFr = GfxCanvas::animFrame(SPR_GRANDMA, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
    gfx.drawSpriteFeet(SPR_GRANDMA, gFr, 223, 52, 1, true);

    // Red Riding Hood ready in orchard bottom-left!
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 1) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.6f);
    gfx.fillEllipseShadow(44, 94, 12, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, 44, 94, 1, false);

    // Oscillating aim guide arrow!
    if (_m.step == 0) {
        int tx = 52 + (int)(cosf(_m.valueA) * 58.0f);
        int ty = 78 - (int)(sinf(_m.valueA) * 58.0f);
        // Sweet launch angle for (52,78)->(222,36) at v=258, g=265 is ~0.64..0.82 rad
        bool goodAngle = (_m.valueA >= 0.60f && _m.valueA <= 0.86f);
        uint16_t aCol = goodAngle ? C_EMERALD : C_GOLD;
        gfx.drawDottedLine(52, 78, tx, ty, aCol, 4);
        gfx.fillCircle(tx, ty, 3, aCol);
    } else {
        // Flying shiny red apple!
        int ax = (int)_m.ex[1], ay = (int)_m.ey[1];
        gfx.fillCircle(ax, ay, 5, C_RED_BRIGHT);
        gfx.putPixel(ax - 2, ay - 2, C_WHITE);
        gfx.drawVLine(ax, ay - 7, 3, C_GRASS_HI);
    }
}
