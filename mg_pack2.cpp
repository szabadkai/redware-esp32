#include "game.h"
#include "game_colors.h"
#include <Arduino.h>
#include <math.h>

bool RedWareGame::initPack2() {
    switch (_curMg) {
        case MG_STAG_LEAP: {
            _cmdText    = "STAG JUMP!";
            _hintText   = "HOLD POWER -> RELEASE";
            _mgDuration = 4.0f / _speedMult;
            _m.px       = 44.0f;
            _m.py       = 82.0f;
            _m.step     = 0; // 0=idle/charging, 1=leaping
            _m.valueA   = 0.0f; // power 0..1
            _m.valueB   = 1.0f; // charge direction (+1/-1)
            // Far landing cliff X range varies slightly by difficulty
            _m.ex[0]    = 172.0f + (_diffLevel - 1) * 10.0f; // cliff left edge
            _m.ex[1]    = 252.0f - (_diffLevel - 1) * 6.0f;  // cliff right safe edge
            return true;
        }
        case MG_HUNTER_DODGE: {
            _cmdText    = "DUCK!";
            _hintText   = "TAP UNDER ARROWS";
            _mgDuration = 4.2f / _speedMult;
            _m.px       = 56.0f;
            _m.py       = 92.0f;
            _m.count    = (_diffLevel == 1) ? 2 : 3; // arrows to dodge
            _m.targetCount = 0;                      // dodged count
            _m.step     = 0; // 0=aiming, 1=arrow flying
            _m.timerA   = 0.65f / _speedMult;
            _m.actionTimer = 0.0f; // >0 = ducking!
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_GHOST_LANTERN: {
            _cmdText    = "FLASH GHOST!";
            _hintText   = "TAP IN LANTERN BEAM";
            _mgDuration = 4.4f / _speedMult;
            _m.count    = (_diffLevel == 1) ? 2 : 3;
            _m.targetCount = _m.count;
            _m.valueA   = 0.0f; // beam angle radians
            _m.valueB   = (2.35f + _diffLevel * 0.35f) * _speedMult; // rad/s
            float baseAng = randf(0.9f, 2.2f);
            for (int i = 0; i < _m.count; ++i) {
                float a = baseAng + i * (6.283185f / (float)_m.count) + randf(-0.25f, 0.25f);
                _m.ex[i]     = a;     // ghost polar angle
                _m.ey[i]     = 42.0f; // ghost radius (horizontal oval)
                _m.eAlive[i] = true;
            }
            _m.actionTimer = 0.0f; // lantern flash bloom
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_CAKE_STACK: {
            _cmdText    = "STACK PIES!";
            _hintText   = "TAP TO DROP";
            _mgDuration = 4.5f / _speedMult;
            _m.targetCount = (_diffLevel == 1) ? 2 : 3;
            _m.count    = 0; // stacked count
            _m.valueA   = 134.0f; // basket center X (and current stack top X)
            _m.ex[0]    = 70.0f;  // swinging pie X
            _m.ey[0]    = 24.0f;  // swinging pie Y
            _m.evx[0]   = (125.0f + _diffLevel * 28.0f) * _speedMult;
            _m.step     = 0; // 0=swinging, 1=falling
            return true;
        }
        case MG_RAVEN_STEAL: {
            _cmdText    = "SHOO RAVEN!";
            _hintText   = "TAP TO SWAT!";
            _mgDuration = 4.4f / _speedMult;
            _m.count    = (_diffLevel == 1) ? 2 : 3;
            _m.targetCount = 0; // swatted
            _m.step     = 0; // 0=circling/telegraph, 1=diving
            _m.timerA   = 0.62f / _speedMult;
            _m.flagA    = (esp_random() & 1) == 0; // left vs right dive
            _m.ex[0]    = _m.flagA ? 30.0f : 238.0f;
            _m.ey[0]    = 24.0f;
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            return true;
        }
        case MG_CAT_BALANCE: {
            _cmdText    = "BALANCE!";
            _hintText   = "HOLD=RIGHT  LET GO=LEFT";
            _mgDuration = 3.9f / _speedMult;
            _m.valueA   = 0.0f; // tilt angle in degrees (-45..+45, fail at |a| > 36)
            _m.valueB   = randf(-12.0f, 12.0f); // angular velocity
            _m.valueC   = -48.0f - _diffLevel * 8.0f; // base leftward gravity/breeze
            _m.timerA   = 0.9f;
            return true;
        }
        case MG_PIP_FIND: {
            _cmdText    = "FIND PIP!";
            _hintText   = "TRACK & TAP BASKET";
            _mgDuration = 5.2f / (0.85f + 0.15f * _speedMult);
            // 3 baskets at slots 0,1,2 -> X = 58, 134, 210
            for (int i = 0; i < 3; ++i) {
                _m.ex[i] = 58.0f + i * 76.0f;
                _m.ey[i] = 0.0f; // lift height
            }
            _m.count    = (int)(esp_random() % 3); // Which basket index holds Pip!
            _m.step     = 0; // 0=peek open, 1=swapping, 2=pick cursor!
            _m.timerA   = 0.92f;
            _m.targetCount = _diffLevel; // 1, 2, or 3 swaps
            _m.valueA   = 0.0f; // swap progress 0..1
            _m.valueB   = 0.0f; // cursor index (0..2)
            _m.timerB   = 0.0f; // cursor hop timer
            return true;
        }
        default: return false;
    }
}

// =========================================================================
//                   11. MG_STAG_LEAP (DAWN CANYON JUMP)
// =========================================================================

void RedWareGame::updateMgStagLeap(float dt, const InputState& in) {
    if (_m.step == 0) {
        if (in.down && _mgTime > 0.12f) {
            _m.flagA = true; // started charging!
            _m.valueA += _m.valueB * (1.05f + 0.15f * _diffLevel) * _speedMult * dt;
            if (_m.valueA >= 1.0f) { _m.valueA = 1.0f; _m.valueB = -1.0f; }
            if (_m.valueA <= 0.05f){ _m.valueA = 0.05f; _m.valueB = 1.0f; }
        } else if (_m.flagA && !in.down) {
            // Launch! Horizontal velocity maps power 0..1 -> landing X ~ 88..276
            _m.step = 1;
            float dist = 48.0f + _m.valueA * 224.0f;
            float flightT = 0.62f;
            _m.pvx = dist / flightT;
            _m.pvy = -155.0f;
            _m.timerA = 0.0f;
            addShake(2.2f);
            spawnBurst(_m.px, _m.py, 14, C_GOLD, C_EMERALD, 30.0f, 95.0f, true, 2);
        }
        if (_mgTime >= _mgDuration) resolveOutcome(false, "DIDN'T JUMP!");
    } else if (_m.step == 1) {
        _m.pvy += 500.0f * dt;
        _m.px  += _m.pvx * dt;
        _m.py  += _m.pvy * dt;
        if ((esp_random() % 2) == 0) spawnBurst(_m.px - 6.0f, _m.py, 1, C_GOLD, C_AMBER, 5.0f, 20.0f, false, 1);

        if (_m.py >= 82.0f && _m.pvy > 0.0f) {
            if (_m.px >= _m.ex[0] - 4.0f && _m.px <= _m.ex[1] + 6.0f) {
                _m.py = 82.0f;
                addHitstop(0.06f);
                spawnBurst(_m.px, 82.0f, 26, C_GOLD, C_GRASS_HI, 40.0f, 130.0f, true, 2);
                resolveOutcome(true, "MAJESTIC!");
            } else if (_m.py > 106.0f) {
                resolveOutcome(false, _m.px < _m.ex[0] ? "TOO SHORT!" : "TOO FAR!");
            }
        }
        if (_m.px > 274.0f || _m.py > 108.0f) {
            resolveOutcome(false, _m.px < _m.ex[0] ? "TOO SHORT!" : "TOO FAR!");
        }
    }
}

void RedWareGame::renderMgStagLeap(GfxCanvas& gfx) {
    // Glowing golden-coral sunrise sky!
    gfx.fillGradientV(0, 106, 56, 26, 78, 224, 118, 64);
    gfx.fillCircleBlend50(134, 72, 34, C_GOLD);
    gfx.fillCircle(134, 72, 22, C_CREAM);

    // Distant purple mountains
    gfx.fillTriangle(20, 106, 92, 54, 166, 106, rgb565BE(74, 42, 82));
    gfx.fillTriangle(122, 106, 206, 48, 268, 106, rgb565BE(60, 34, 72));

    // Left cliff ledge (0..74)
    gfx.fillRect(0, 82, 74, 26, rgb565BE(62, 42, 38));
    gfx.fillRect(0, 80, 74, 5, C_GRASS);
    gfx.drawHLine(0, 80, 74, C_GRASS_HI);

    // Far landing cliff ledge (ex[0]..268)
    int cx0 = (int)_m.ex[0];
    int cx1 = (int)_m.ex[1];
    gfx.fillRect(cx0, 82, CANVAS_W - cx0, 26, rgb565BE(62, 42, 38));
    gfx.fillRect(cx0, 80, CANVAS_W - cx0, 5, C_GRASS);
    // Bright landing target zone highlight!
    gfx.fillRect(cx0 + 2, 80, cx1 - cx0 - 4, 4, C_GOLD);
    gfx.fillRect(cx1 - 4, 62, 2, 18, C_WHITE);
    gfx.fillTriangle(cx1 - 2, 62, cx1 + 10, 66, cx1 - 2, 70, C_CRIMSON);

    // Live dotted parabolic jump preview while charging!
    if (_m.step == 0 && _m.flagA) {
        float dist = 48.0f + _m.valueA * 224.0f;
        float landX = 44.0f + dist;
        bool inSafe = (landX >= _m.ex[0] && landX <= _m.ex[1]);
        uint16_t arcCol = inSafe ? C_EMERALD : C_WHITE;
        for (int i = 1; i <= 10; ++i) {
            float t = (float)i / 10.0f;
            float ax = 44.0f + dist * t;
            float ay = 74.0f - sinf(t * 3.14159f) * 44.0f;
            gfx.fillCircle((int)ax, (int)ay, (i == 10) ? 3 : 1, arcCol);
        }
    }

    // Forest Stag & Red Riding Hood!
    AnimId sAnim = (_m.step == 1) ? ANIM_RUN : (_m.flagA ? ANIM_SPECIAL : ANIM_IDLE);
    uint8_t sFr = GfxCanvas::animFrame(SPR_STAG, sAnim, _mgTime * 2.0f);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  (_m.step == 1) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
    gfx.drawSpriteFeet(SPR_STAG, sFr, (int)_m.px,     (int)_m.py,      2, false);
    gfx.drawSpriteFeet(SPR_RED,  rFr, (int)_m.px - 4, (int)_m.py - 20, 1, false);
}

// =========================================================================
//                 12. MG_HUNTER_DODGE (CROSSBOW DUCK-ROLL)
// =========================================================================

void RedWareGame::updateMgHunterDodge(float dt, const InputState& in) {
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

    if (in.justPressed && _m.cooldown <= 0.0f) {
        _m.actionTimer = 0.42f; // crisp timed duck-roll!
        _m.cooldown    = 0.46f;
        spawnBurst(_m.px, 90.0f, 6, C_CRIMSON, C_CREAM, 18.0f, 55.0f, true, 1);
    }

    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step   = 1; // Fire bolt!
            _m.ex[0]  = 196.0f;
            _m.ey[0]  = 56.0f; // Head-height bolt!
            _m.evx[0] = -(240.0f + _diffLevel * 30.0f) * _speedMult;
            addShake(2.0f);
        }
    } else if (_m.step == 1) {
        _m.ex[0] += _m.evx[0] * dt;
        if (_m.ex[0] >= _m.px - 10.0f && _m.ex[0] <= _m.px + 12.0f) {
            if (_m.actionTimer <= 0.0f) {
                resolveOutcome(false, "SKEWERED!");
                return;
            } else if (!_m.flagA) {
                _m.flagA = true;
                spawnBurst(_m.px, 56.0f, 10, C_GOLD, C_WHITE, 30.0f, 80.0f, false, 1);
            }
        }
        if (_m.ex[0] < -12.0f) {
            _m.targetCount++;
            _m.flagA = false;
            if (_m.targetCount >= _m.count) {
                resolveOutcome(true, "NIMBLE!");
                return;
            }
            _m.step   = 0;
            _m.timerA = (0.55f - 0.06f * _diffLevel) / _speedMult;
        }
    }

    if (_mgTime >= _mgDuration) resolveOutcome(true, "DODGED!");
}

void RedWareGame::renderMgHunterDodge(GfxCanvas& gfx) {
    // Rich crimson-amber autumn maple forest!
    gfx.fillGradientV(0, 92, 62, 22, 18, 128, 56, 26);
    for (int x = 18; x < CANVAS_W; x += 52) {
        gfx.fillRect(x, 38, 10, 56, rgb565BE(58, 30, 22));
        gfx.fillCircle(x + 5, 32, 22, rgb565BE(168, 44, 24));
        gfx.fillCircle(x + 12, 38, 16, rgb565BE(212, 88, 28));
    }
    gfx.fillRect(0, 92, CANVAS_W, 16, rgb565BE(96, 48, 24));
    gfx.drawHLine(0, 92, CANVAS_W, C_AMBER);

    // Drifting falling maple leaves
    for (int i = 0; i < 8; ++i) {
        int lx = (int)(fmodf(i * 41.0f - _mgTime * 32.0f + 500.0f, 268.0f));
        int ly = (int)(fmodf(i * 19.0f + _mgTime * 28.0f, 90.0f));
        gfx.fillRect(lx, ly, 3, 2, (i & 1) ? C_CRIMSON : C_GOLD);
    }

    // Laser sightline while Hunter aims!
    if (_m.step == 0) {
        gfx.drawDottedLine(196, 56, 16, 56, (_m.timerA < 0.25f) ? C_RED_BRIGHT : C_GOLD, 5);
        if (_m.timerA < 0.28f) gfx.drawTextOutlined(184, 24, "!", C_RED_BRIGHT, C_OUTLINE, 2);
    }

    // Rogue Hunter (right, scale 2!)
    uint8_t hFr = GfxCanvas::animFrame(SPR_HUNTER, (_m.step == 1) ? ANIM_ATTACK : ANIM_SPECIAL, _mgTime * 1.8f);
    gfx.fillEllipseShadow(214, 94, 18, 4);
    gfx.drawSpriteFeet(SPR_HUNTER, hFr, 214, 94, 2, true);

    // Red Riding Hood (left, scale 2 -> ducks dramatically when tapping!)
    bool ducking = (_m.actionTimer > 0.0f);
    gfx.fillEllipseShadow((int)_m.px, 94, ducking ? 20 : 14, 4);
    if (ducking) {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _mgTime * 2.5f);
        gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 108, 1, false);
        gfx.drawTextOutlinedCentered((int)_m.px, 70, "DUCK!", C_CYAN, C_OUTLINE, 1);
    } else {
        uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::LOST) ? ANIM_HIT : ANIM_IDLE, _mgTime * 1.4f);
        gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 94, 2, false,
                           (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
    }

    // Flying flaming crossbow bolt!
    if (_m.step == 1) {
        int ax = (int)_m.ex[0], ay = (int)_m.ey[0];
        gfx.fillRect(ax - 8, ay - 1, 20, 3, C_GOLD);
        gfx.fillRect(ax - 10, ay, 24, 1, C_WHITE);
        gfx.fillTriangle(ax - 12, ay, ax - 5, ay - 4, ax - 5, ay + 4, C_RED_BRIGHT);
        gfx.fillRect(ax + 12, ay - 3, 4, 7, C_CRIMSON);
    }
}

// =========================================================================
//                13. MG_GHOST_LANTERN (GRAVEYARD RADAR FLASH)
// =========================================================================

void RedWareGame::updateMgGhostLantern(float dt, const InputState& in) {
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

    _m.valueA += _m.valueB * dt;
    if (_m.valueA > 6.283185f) _m.valueA -= 6.283185f;

    if (_mgTime > 0.20f && _m.cooldown <= 0.0f && in.justPressed) {
        _m.actionTimer = 0.22f;
        bool hitAny = false;
        for (int i = 0; i < _m.count; ++i) {
            if (!_m.eAlive[i]) continue;
            float diff = fmodf(_m.valueA - _m.ex[i] + 9.424778f, 6.283185f) - 3.141593f;
            if (fabsf(diff) <= 0.56f) {
                _m.eAlive[i] = false;
                _m.targetCount--;
                hitAny = true;
                float gx = CANVAS_CX + cosf(_m.ex[i]) * 78.0f;
                float gy = 56.0f     + sinf(_m.ex[i]) * 36.0f;
                addShake(3.2f);
                addFlash(C_GOLD, 0.06f);
                spawnBurst(gx, gy, 24, C_CYAN, C_WHITE, 45.0f, 130.0f, false, 2);
            }
        }
        if (hitAny) {
            if (_m.targetCount <= 0) {
                addHitstop(0.07f);
                resolveOutcome(true, "BANISHED!");
                return;
            }
        } else {
            _m.cooldown = 0.22f;
            addShake(1.6f);
        }
    }

    if (_mgTime >= _mgDuration) resolveOutcome(false, "HAUNTED!");
}

void RedWareGame::renderMgGhostLantern(GfxCanvas& gfx) {
    // Eerie moonlit misty graveyard!
    gfx.fillGradientV(0, 106, 6, 14, 28, 12, 34, 48);
    // Gravestone silhouettes
    for (int x = 18; x < CANVAS_W; x += 66) {
        gfx.fillRoundedRect(x, 72, 16, 30, rgb565BE(26, 36, 52));
        gfx.drawHLine(x + 4, 80, 8, rgb565BE(48, 66, 90));
    }

    // Sweeping Volumetric Golden Lantern Cone from center (134, 56)!
    int cx = CANVAS_CX, cy = 56;
    float a0 = _m.valueA - 0.36f;
    float a1 = _m.valueA + 0.36f;
    int x1 = cx + (int)(cosf(a0) * 110.0f);
    int y1 = cy + (int)(sinf(a0) * 58.0f);
    int x2 = cx + (int)(cosf(a1) * 110.0f);
    int y2 = cy + (int)(sinf(a1) * 58.0f);
    gfx.fillTriangle(cx, cy, x1, y1, x2, y2, (_m.actionTimer > 0.0f) ? C_WHITE : C_GOLD, true);

    // Red in center holding lantern
    gfx.fillCircleBlend50(cx, cy, 16, C_AMBER);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
    gfx.drawSprite(SPR_RED, rFr, cx, cy, 1, cosf(_m.valueA) < 0.0f);

    // Floating Ghost Hunters around the perimeter!
    for (int i = 0; i < _m.count; ++i) {
        if (!_m.eAlive[i]) continue;
        float gx = cx + cosf(_m.ex[i]) * 78.0f;
        float gy = cy + sinf(_m.ex[i]) * 36.0f + sinf(_mgTime * 5.0f + i) * 3.0f;
        float diff = fmodf(_m.valueA - _m.ex[i] + 9.424778f, 6.283185f) - 3.141593f;
        bool lit = (fabsf(diff) <= 0.56f);
        uint8_t gFr = GfxCanvas::animFrame(SPR_GHOST_HUNTER, lit ? ANIM_HIT : ANIM_IDLE, _mgTime * 1.8f);
        gfx.drawSprite(SPR_GHOST_HUNTER, gFr, (int)gx, (int)gy, 1, gx > cx, lit ? TINT_CYAN : TINT_SILHOUETTE);
        if (lit) {
            gfx.drawRingThick((int)gx, (int)gy, 16, 2, C_GOLD);
            gfx.drawTextOutlined((int)gx - 3, (int)gy - 22, "!", C_GOLD, C_OUTLINE, 1);
        }
    }
}

// =========================================================================
//                   14. MG_CAKE_STACK (BAKERY PIE DROPPER)
// =========================================================================

void RedWareGame::updateMgCakeStack(float dt, const InputState& in) {
    if (_m.step == 0) {
        _m.ex[0] += _m.evx[0] * dt;
        if (_m.ex[0] > 202.0f) { _m.ex[0] = 202.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
        if (_m.ex[0] < 66.0f)  { _m.ex[0] = 66.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }

        if (_mgTime > 0.20f && in.justPressed) {
            _m.step   = 1; // Drop pie!
            _m.evy[0] = 90.0f;
        }
    } else if (_m.step == 1) {
        _m.evy[0] += 540.0f * dt;
        _m.ey[0]  += _m.evy[0] * dt;
        float targetY = 82.0f - _m.count * 12.0f;
        if (_m.ey[0] >= targetY) {
            float dx = fabsf(_m.ex[0] - _m.valueA);
            float tol = 24.0f - _diffLevel * 2.5f;
            if (dx <= tol) {
                // Landed cleanly on stack!
                _m.ex[2 + _m.count] = _m.ex[0];
                _m.ey[2 + _m.count] = targetY;
                _m.valueA = _m.ex[0]; // Next pie stacks on this one!
                _m.count++;
                addShake(2.6f);
                spawnBurst(_m.ex[0], targetY, 16, C_GOLD, C_PINK, 30.0f, 95.0f, true, 2);
                if (_m.count >= _m.targetCount) {
                    addHitstop(0.06f);
                    resolveOutcome(true, "YUMMY!!");
                    return;
                }
                // Spawn next swinging pie!
                _m.step  = 0;
                _m.ey[0] = 22.0f;
                _m.ex[0] = (_m.count & 1) ? 72.0f : 196.0f;
            } else {
                spawnBurst(_m.ex[0], 94.0f, 20, C_CRIMSON, C_CREAM, 40.0f, 110.0f, true, 2);
                resolveOutcome(false, "SPLAT!");
                return;
            }
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "HUNGRY!");
}

void RedWareGame::renderMgCakeStack(GfxCanvas& gfx) {
    // Bright sunny cozy bakery kitchen!
    gfx.fillGradientV(0, 92, 236, 198, 142, 186, 134, 88);
    // Sunlit window center-back
    gfx.fillRect(100, 12, 68, 44, C_SKY);
    gfx.drawRect(100, 12, 68, 44, C_WOOD);
    gfx.drawVLine(134, 12, 44, C_WOOD);
    gfx.drawHLine(100, 34, 68, C_WOOD);

    // Checkered kitchen countertop
    gfx.fillRect(0, 90, CANVAS_W, 18, C_CREAM);
    for (int x = 0; x < CANVAS_W; x += 12) {
        gfx.fillRect(x, 90, 6, 8, C_CRIMSON);
        gfx.fillRect(x + 6, 98, 6, 8, C_CRIMSON);
    }

    // Mother (left) & Red (right) cheering!
    uint8_t mFr = GfxCanvas::animFrame(SPR_MOTHER, ANIM_IDLE, _mgTime * 1.5f);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED,    ANIM_IDLE, _mgTime * 1.5f);
    gfx.drawSpriteFeet(SPR_MOTHER, mFr, 36,  92, 2, false);
    gfx.drawSpriteFeet(SPR_RED,    rFr, 232, 92, 2, true);

    // Woven picnic basket base at center (134, 88)
    gfx.fillRoundedRect(114, 82, 40, 12, C_WOOD);
    gfx.drawRect(114, 82, 40, 12, C_WOOD_DARK);
    gfx.drawHLine(116, 86, 36, C_AMBER);

    auto drawPie = [&](int cx, int cy) {
        gfx.fillRoundedRect(cx - 15, cy - 5, 30, 10, C_AMBER);
        gfx.fillRect(cx - 13, cy - 5, 26, 4, C_CREAM); // frosting
        gfx.fillCircle(cx - 6, cy - 5, 2, C_CRIMSON);  // berries!
        gfx.fillCircle(cx,     cy - 6, 2, C_CRIMSON);
        gfx.fillCircle(cx + 6, cy - 5, 2, C_CRIMSON);
        gfx.drawRect(cx - 15, cy - 5, 30, 10, C_WOOD_DARK);
    };

    // Already stacked pies
    for (int i = 0; i < _m.count; ++i) {
        drawPie((int)_m.ex[2 + i], (int)_m.ey[2 + i]);
    }
    // Active swinging / falling pie
    if (_outcome == Outcome::PENDING) {
        if (_m.step == 0) gfx.drawVLine((int)_m.ex[0], 0, (int)_m.ey[0] - 5, C_CRIMSON);
        drawPie((int)_m.ex[0], (int)_m.ey[0]);
    }
}

// =========================================================================
//                  15. MG_RAVEN_STEAL (COTTAGE PIE SWAT!)
// =========================================================================

void RedWareGame::updateMgRavenSteal(float dt, const InputState& in) {
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.cooldown > 0.0f)    _m.cooldown -= dt;

    if (_m.step == 0) {
        // Circling high overhead
        _m.timerA -= dt;
        _m.ex[0] = CANVAS_CX + cosf(_mgTime * 3.8f) * 84.0f;
        _m.ey[0] = 24.0f + sinf(_mgTime * 5.0f) * 6.0f;
        if (_m.timerA <= 0.0f) {
            _m.step = 1; // Dive straight at the pie (134, 82)!
            float dx = (float)CANVAS_CX - _m.ex[0];
            float dy = 82.0f - _m.ey[0];
            float len = sqrtf(dx * dx + dy * dy);
            float spd = (155.0f + _diffLevel * 28.0f) * _speedMult;
            _m.evx[0] = (dx / len) * spd;
            _m.evy[0] = (dy / len) * spd;
        }
    } else if (_m.step == 1) {
        _m.ex[0] += _m.evx[0] * dt;
        _m.ey[0] += _m.evy[0] * dt;

        float dx = _m.ex[0] - (float)CANVAS_CX;
        float dy = _m.ey[0] - 80.0f;
        float dist = sqrtf(dx * dx + dy * dy);

        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.24f;
            if (dist <= 38.0f) {
                // SWATTED!
                _m.targetCount++;
                addHitstop(0.06f);
                addShake(3.2f);
                spawnBurst(_m.ex[0], _m.ey[0], 20, C_NIGHT, C_GOLD, 50.0f, 140.0f, true, 2);
                if (_m.targetCount >= _m.count) {
                    resolveOutcome(true, "PIE SAVED!");
                    return;
                }
                _m.step   = 0;
                _m.timerA = 0.45f / _speedMult;
                return;
            } else {
                _m.cooldown = 0.24f;
            }
        }

        if (dist < 10.0f || _m.ey[0] > 86.0f) {
            resolveOutcome(false, "PIE STOLEN!");
            return;
        }
    }

    if (_mgTime >= _mgDuration) resolveOutcome(true, "SAFE PIE!");
}

void RedWareGame::renderMgRavenSteal(GfxCanvas& gfx) {
    // Sunny blue sky + red brick cottage window frame!
    gfx.fillGradientV(0, 106, 72, 162, 245, 168, 224, 255);
    // Fluffy pixel clouds
    gfx.fillCircle(46, 22, 12, C_WHITE); gfx.fillCircle(60, 22, 10, C_WHITE);
    gfx.fillCircle(206, 26, 11, C_WHITE); gfx.fillCircle(220, 26, 13, C_WHITE);

    // Cottage brickwork along bottom & sides
    gfx.fillRect(0, 84, CANVAS_W, 24, C_BRICK);
    for (int x = 0; x < CANVAS_W; x += 18) gfx.drawVLine(x, 84, 24, C_WOOD_DARK);
    gfx.drawHLine(0, 95, CANVAS_W, C_WOOD_DARK);
    // Wooden windowsill
    gfx.fillRect(80, 80, 108, 7, C_WOOD);
    gfx.drawRect(80, 80, 108, 7, C_WOOD_DARK);

    // Steaming Golden Apple Pie!
    gfx.fillRoundedRect(118, 72, 32, 10, C_AMBER);
    gfx.fillRect(120, 70, 28, 4, C_GOLD);
    // Rising steam wisps
    for (int i = 0; i < 3; ++i) {
        int sy = 66 - (((int)(_mgTime * 22.0f) + i * 7) % 16);
        gfx.putPixel(126 + i * 8, sy, C_WHITE);
        gfx.putPixel(127 + i * 8, sy - 1, C_WHITE);
    }

    // Swat zone halo around pie!
    float dx = _m.ex[0] - (float)CANVAS_CX, dy = _m.ey[0] - 80.0f;
    bool inSwat = (_m.step == 1 && (dx * dx + dy * dy) <= 38.0f * 38.0f);
    gfx.drawRingThick(CANVAS_CX, 78, 30, inSwat ? 2 : 1, inSwat ? C_EMERALD : C_GOLD);

    // Red peeking with swat slash!
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
    gfx.drawSpriteFeet(SPR_RED, rFr, 96, 86, 1, false);
    if (_m.actionTimer > 0.08f) {
        gfx.drawLine(104, 72, 162, 54, C_GOLD, 3);
        gfx.drawLine(104, 70, 162, 52, C_WHITE, 1);
    }

    // Thieving Raven!
    uint8_t rvFr = GfxCanvas::animFrame(SPR_RAVEN, (_m.step == 1) ? ANIM_ATTACK : ANIM_RUN, _mgTime * 2.4f);
    gfx.drawSprite(SPR_RAVEN, rvFr, (int)_m.ex[0], (int)_m.ey[0], 1, _m.evx[0] < 0);
    if (_m.step == 0 && _m.timerA < 0.28f) {
        gfx.drawTextOutlined((int)_m.ex[0] - 4, (int)_m.ey[0] - 18, "!", C_RED_BRIGHT, C_OUTLINE, 2);
    }
}

// =========================================================================
//                 16. MG_CAT_BALANCE (ROOFTOP TIGHTROPE!)
// =========================================================================

void RedWareGame::updateMgCatBalance(float dt, const InputState& in) {
    // Wind/gravity tilts beam LEFT; holding button pushes beam RIGHT!
    float accel = in.down ? (118.0f + _diffLevel * 12.0f) : (-105.0f - _diffLevel * 12.0f);
    // Gentle breeze ripple makes it feel alive
    accel += sinf(_mgTime * 4.5f) * (24.0f + _diffLevel * 8.0f);

    _m.valueB += accel * dt;
    _m.valueB *= (1.0f - 1.6f * dt); // subtle damping so feathering feels awesome!
    _m.valueA += _m.valueB * dt;

    if (fabsf(_m.valueA) > 36.0f) {
        resolveOutcome(false, "MEOW!! FELL!");
        return;
    }
    if (_mgTime >= _mgDuration) {
        resolveOutcome(true, "PURR-FECT!");
    }
}

void RedWareGame::renderMgCatBalance(GfxCanvas& gfx) {
    // Starry midnight fairytale village skyline!
    gfx.fillGradientV(0, 106, 10, 12, 34, 24, 24, 68);
    // Glowing full moon center-top
    gfx.fillCircleBlend50(CANVAS_CX, 40, 32, C_CREAM);
    gfx.fillCircle(CANVAS_CX, 40, 24, C_CREAM);

    // Distant village rooftops & warm golden windows far below!
    for (int x = 6; x < CANVAS_W; x += 38) {
        int h = 18 + ((x * 7) % 16);
        gfx.fillRect(x, 106 - h, 30, h, rgb565BE(18, 16, 36));
        gfx.fillTriangle(x - 3, 106 - h, x + 15, 96 - h, x + 33, 106 - h, rgb565BE(28, 20, 44));
        gfx.fillRect(x + 8, 106 - h + 6, 4, 5, C_GOLD);
        gfx.fillRect(x + 18, 106 - h + 6, 4, 5, C_AMBER);
    }

    // Tilting rooftop balance beam centered at (134, 72)
    float rad = _m.valueA * 0.0174533f;
    int dx = (int)(cosf(rad) * 48.0f);
    int dy = (int)(sinf(rad) * 48.0f);
    gfx.drawLine(CANVAS_CX - dx, 72 - dy, CANVAS_CX + dx, 72 + dy, C_WOOD, 4);
    gfx.drawLine(CANVAS_CX - dx, 71 - dy, CANVAS_CX + dx, 71 + dy, C_AMBER, 1);
    // Fulcrum triangle
    gfx.fillTriangle(CANVAS_CX, 73, CANVAS_CX - 10, 92, CANVAS_CX + 10, 92, C_STONE);

    // Cat Woman (48x48 sprite!) balancing on the beam!
    int catX = CANVAS_CX + (int)(_m.valueA * 0.7f);
    int catY = 72 + (int)(sinf(rad) * _m.valueA * 0.5f);
    AnimId cAnim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE;
    uint8_t cFr = GfxCanvas::animFrame(SPR_CAT_WOMAN, cAnim, _mgTime * 1.4f);
    gfx.drawSpriteFeet(SPR_CAT_WOMAN, cFr, catX, catY, 1, _m.valueA < 0.0f);

    // Clear balance gauge along top-center (y = 8..16)
    gfx.fillRect(74, 8, 120, 8, C_OUTLINE);
    gfx.fillRect(76, 10, 24, 4, C_CRIMSON);
    gfx.fillRect(100, 10, 68, 4, C_EMERALD);
    gfx.fillRect(168, 10, 24, 4, C_CRIMSON);
    gfx.drawRect(74, 8, 120, 8, C_WHITE);
    int needleX = 134 + (int)(clampf(_m.valueA / 36.0f, -1.0f, 1.0f) * 56.0f);
    gfx.fillRect(needleX - 2, 6, 5, 12, C_GOLD);
    gfx.drawVLine(needleX, 6, 12, C_WHITE);
}

// =========================================================================
//                   17. MG_PIP_FIND (3-BASKET SHELL SHUFFLE)
// =========================================================================

void RedWareGame::updateMgPipFind(float dt, const InputState& in) {
    if (_m.step == 0) {
        // Peek open!
        _m.timerA -= dt;
        float t = clampf(_m.timerA / 0.92f, 0.0f, 1.0f);
        float lift = (t > 0.25f) ? 26.0f : (t / 0.25f) * 26.0f;
        for (int i = 0; i < 3; ++i) _m.ey[i] = lift;
        if (_m.timerA <= 0.0f) {
            for (int i = 0; i < 3; ++i) _m.ey[i] = 0.0f;
            _m.step = 1;
            // Pick first pair to swap (always include Pip's basket on first swap!)
            int a = _m.count;
            int b = (a + 1 + (esp_random() & 1)) % 3;
            _m.eType[0] = (uint8_t)a;
            _m.eType[1] = (uint8_t)b;
            _m.ex[3] = _m.ex[a]; // start Xa
            _m.ex[4] = _m.ex[b]; // start Xb
            _m.valueA = 0.0f;
        }
    } else if (_m.step == 1) {
        // Smooth visible swap!
        float swapSpd = (2.2f + _diffLevel * 0.45f) * _speedMult;
        _m.valueA += swapSpd * dt;
        int a = _m.eType[0], b = _m.eType[1];
        float p = clampf(_m.valueA, 0.0f, 1.0f);
        float s = p * p * (3.0f - 2.0f * p); // smoothstep
        _m.ex[a] = _m.ex[3] + (_m.ex[4] - _m.ex[3]) * s;
        _m.ex[b] = _m.ex[4] + (_m.ex[3] - _m.ex[4]) * s;
        _m.ey[a] = sinf(p * 3.14159f) * 14.0f;
        _m.ey[b] = -sinf(p * 3.14159f) * 6.0f;

        if (_m.valueA >= 1.0f) {
            _m.ex[a] = _m.ex[4];
            _m.ex[b] = _m.ex[3];
            _m.ey[a] = 0.0f; _m.ey[b] = 0.0f;
            _m.targetCount--;
            if (_m.targetCount > 0) {
                int na = (int)(esp_random() % 3);
                int nb = (na + 1 + (esp_random() & 1)) % 3;
                _m.eType[0] = (uint8_t)na;
                _m.eType[1] = (uint8_t)nb;
                _m.ex[3] = _m.ex[na];
                _m.ex[4] = _m.ex[nb];
                _m.valueA = 0.0f;
            } else {
                _m.step   = 2; // Picking phase!
                _m.valueB = 0.0f;
                _m.timerB = 0.0f;
            }
        }
    } else if (_m.step == 2) {
        // Pointer hops across the 3 baskets left-to-right!
        _m.timerB += dt;
        float hopPeriod = 0.36f / (0.85f + 0.15f * _speedMult);
        if (_m.timerB >= hopPeriod) {
            _m.timerB -= hopPeriod;
            _m.valueB = (float)(((int)_m.valueB + 1) % 3);
        }

        if (in.justPressed) {
            // Find which basket sits at the selected screen slot (0=left, 1=mid, 2=right)
            float slotX = 58.0f + (int)_m.valueB * 76.0f;
            int picked = 0;
            float bestD = 999.0f;
            for (int i = 0; i < 3; ++i) {
                float d = fabsf(_m.ex[i] - slotX);
                if (d < bestD) { bestD = d; picked = i; }
            }
            _m.ey[picked] = 28.0f;
            if (picked == _m.count) {
                addHitstop(0.06f);
                spawnBurst(_m.ex[picked], 74.0f, 28, C_GOLD, C_EMERALD, 45.0f, 130.0f, true, 2);
                resolveOutcome(true, "FOUND PIP!");
            } else {
                resolveOutcome(false, "WRONG ONE!");
            }
            return;
        }
        if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
    }
}

void RedWareGame::renderMgPipFind(GfxCanvas& gfx) {
    // Festive forest carnival stage with colorful bunting!
    gfx.fillGradientV(0, 88, 24, 46, 36, 46, 78, 52);
    gfx.fillRect(0, 86, CANVAS_W, 22, C_WOOD);
    gfx.drawHLine(0, 86, CANVAS_W, C_AMBER);
    // Carnival bunting flags along top!
    static const uint16_t FLAGS[4] = { C_CRIMSON, C_GOLD, C_CYAN, C_PINK };
    for (int x = 0; x < CANVAS_W; x += 18) {
        gfx.fillTriangle(x, 0, x + 9, 13, x + 18, 0, FLAGS[(x / 18) & 3]);
    }

    // Draw characters under lifted baskets & the 3 big woven baskets!
    for (int i = 0; i < 3; ++i) {
        int bx = (int)_m.ex[i];
        int lift = (int)_m.ey[i];
        gfx.fillEllipseShadow(bx, 90, 18, 4);

        // Reveal Pip or decoy Wolf when basket is lifted!
        if (lift > 6 || _outcome != Outcome::PENDING) {
            if (i == _m.count) {
                uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_IDLE, _mgTime * 1.8f);
                gfx.drawSpriteFeet(SPR_PIP, pFr, bx, 90, 1, false);
            } else if (_m.step == 0 || lift > 10) {
                uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE, _mgTime * 1.6f);
                gfx.drawSpriteFeet(SPR_WOLF, wFr, bx, 90, 1, true);
            }
        }

        // Woven basket dome!
        int by = 66 - lift;
        gfx.fillRoundedRect(bx - 18, by, 36, 24, C_AMBER);
        gfx.fillRect(bx - 16, by + 6, 32, 3, C_WOOD);
        gfx.fillRect(bx - 16, by + 14, 32, 3, C_WOOD);
        gfx.drawRect(bx - 18, by, 36, 24, C_WOOD_DARK);
        gfx.fillRect(bx - 6, by - 3, 12, 4, C_WOOD_DARK); // basket handle
    }

    // Bouncing golden selector arrow in Phase 2!
    if (_m.step == 2 && _outcome == Outcome::PENDING) {
        int sx = 58 + (int)_m.valueB * 76;
        int bob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 5.0f);
        gfx.fillTriangle(sx, 54 - bob, sx - 9, 40 - bob, sx + 9, 40 - bob, C_GOLD);
        gfx.drawLine(sx - 9, 40 - bob, sx, 54 - bob, C_WHITE, 1);
        gfx.drawLine(sx + 9, 40 - bob, sx, 54 - bob, C_WHITE, 1);
        gfx.drawTextOutlinedCentered(sx, 26 - bob, "TAP!", C_GOLD, C_OUTLINE, 1);
    }
}
