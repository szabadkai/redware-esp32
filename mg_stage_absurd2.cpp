#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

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

// Crisp little floating eighth music note
void drawMusicNote(GfxCanvas& gfx, int cx, int cy, uint16_t col) {
    gfx.fillCircle(cx - 2, cy + 3, 3, col);
    gfx.drawCircle(cx - 2, cy + 3, 3, C_OUTLINE);
    gfx.drawVLine(cx + 1, cy - 6, 9, C_OUTLINE);
    gfx.drawVLine(cx,     cy - 6, 9, col);
    gfx.fillRect(cx, cy - 6, 6, 3, col);
    gfx.drawHLine(cx, cy - 7, 6, C_OUTLINE);
}

// Cute mini floating heart
void drawMiniHeart(GfxCanvas& gfx, int cx, int cy, uint16_t col) {
    gfx.fillCircle(cx - 2, cy - 1, 2, col);
    gfx.fillCircle(cx + 2, cy - 1, 2, col);
    gfx.fillTriangle(cx - 4, cy, cx + 4, cy, cx, cy + 4, col);
}

// Count set bits in lower 16 bits (for toast butter coverage)
int countBits16(int mask) {
    int n = 0;
    for (int i = 0; i < 16; ++i) {
        if ((mask & (1 << i)) != 0) n++;
    }
    return n;
}

} // namespace

// =========================================================================
//     STAGE 17: WARIOWARE ABSURD CLOSE-UP COMEDY VOL. 2 (IDs 188..199)
// =========================================================================

bool RedWareGame::initStageAbsurd2() {
    switch (_curMg) {
        // 188. Fizzy apple cider bottle mash-shake -> cork blast!
        case MG_Z_CORK_POP: {
            _cmdText    = "POP CORK!";
            _hintText   = "MASH TO SHAKE FIZZ!!";
            _mgDuration = 4.0f / _speedMult;
            _m.valueA   = 0.0f; // fizz pressure 0..1
            float taps  = 6.0f + (float)_diffLevel * 2.0f;
            _m.valueB   = 1.0f / taps;
            _m.valueC   = (0.10f + 0.03f * (float)_diffLevel) * _speedMult; // fizz settle
            _m.count    = 0;
            _m.actionTimer = 0.0f;
            return true;
        }

        // 189. Vintage wooden radio dial — hold to slide needle, release on green!
        case MG_Z_RADIO_TUNE: {
            _cmdText    = "TUNE IN!";
            _hintText   = "HOLD & RELEASE ON GREEN!";
            _mgDuration = 4.3f / _speedMult;
            _m.valueA   = 0.05f; // needle normalized 0..1
            float bandW = 0.21f - (float)(_diffLevel - 1) * 0.032f;
            float bandC = randf(0.42f, 0.78f);
            _m.valueB   = clampf(bandC - bandW * 0.5f, 0.24f, 0.88f - bandW); // band start
            _m.valueC   = _m.valueB + bandW;                                  // band end
            _m.valueD   = (0.50f + (float)_diffLevel * 0.08f) * _speedMult;   // needle slide speed
            _m.pvx      = 1.0f;  // slide direction (+1 right, -1 left on bounce)
            _m.timerA   = 0.0f;  // hold time accumulated
            _m.flagA    = false; // true once player has held cleanly
            return true;
        }

        // 190. Giant close-up crimson hood zipper — hold or mash to zip to top!
        case MG_Z_ZIP_HOOD: {
            _cmdText    = "ZIP UP!";
            _hintText   = "HOLD OR MASH TO ZIP!";
            _mgDuration = 3.9f / _speedMult;
            _m.valueA   = 0.0f; // zip progress 0..1
            _m.valueB   = (0.48f - (float)(_diffLevel - 1) * 0.045f) * _speedMult; // hold zip rate
            _m.valueC   = 0.115f - (float)(_diffLevel - 1) * 0.012f;               // mash chunk boost
            _m.valueD   = 0.05f * _speedMult;                                      // gentle slip if idle
            _m.actionTimer = 0.0f;
            _m.flagA    = false;
            return true;
        }

        // 191. Giant scalding red soup spoon — hold to blow cool cyan gusts!
        case MG_Z_SOUP_COOL: {
            _cmdText    = "COOL SOUP!";
            _hintText   = "HOLD TO BLOW COOL AIR!";
            _mgDuration = 4.1f / _speedMult;
            _m.valueA   = 0.0f; // coolness 0..1
            _m.valueB   = (0.55f - (float)(_diffLevel - 1) * 0.055f) * _speedMult; // blow cooling rate
            _m.valueC   = 0.04f * _speedMult; // slight re-steam when idle
            _m.flagA    = false;
            return true;
        }

        // 192. Giant Wolf eyebrow with 1 glowing unruly stray whisker — tap aligned!
        case MG_Z_HAIR_PLUCK: {
            _cmdText    = "PLUCK IT!";
            _hintText   = "TAP ON GLOWING HAIR!";
            _mgDuration = 4.1f / _speedMult;
            _m.ex[0]    = randf(84.0f, 184.0f); // glowing stray whisker X
            bool startL = (_m.ex[0] > (float)CANVAS_CX);
            _m.px       = startL ? 46.0f : 222.0f;
            _m.py       = 26.0f; // tweezers Y
            float spd   = (142.0f + (float)_diffLevel * 30.0f) * _speedMult;
            _m.pvx      = startL ? spd : -spd;
            _m.valueC   = 14.0f - (float)(_diffLevel - 1) * 2.0f; // alignment tolerance
            _m.step     = 0; // 0 = gliding, 1 = snapping down to pluck
            _m.flagA    = false;
            return true;
        }

        // 193. Stuffed Wolf tummy green rumble surge — hold to clamp paws over mouth!
        case MG_Z_BURP_HOLD: {
            _cmdText    = "HOLD BURP!";
            _hintText   = "HOLD ON GREEN SURGE!";
            _mgDuration = 4.5f / _speedMult;
            _m.step     = 0; // 0 = tummy gurgling, 1 = GREEN BURP SURGE!
            _m.valueD   = randf(0.95f, 1.50f) / _speedMult;
            _m.timerA   = _m.valueD;
            _m.timerB   = (0.66f - (float)(_diffLevel - 1) * 0.08f) / _speedMult; // grace before erupt
            _m.valueA   = 0.0f; // burp contained 0..1
            _m.valueB   = 0.0f; // early hold strain
            _m.valueC   = 0.90f / _speedMult; // hold duration to swallow burp
            _m.flagA    = false; // clamped during surge
            _m.flagB    = false; // visual button down
            return true;
        }

        // 194. Grandma snoozing beside twin-bell alarm clock — mash to wake her!
        case MG_Z_WAKE_GRANDMA: {
            _cmdText    = "WAKE HER!";
            _hintText   = "MASH TO RING CLOCK!!";
            _mgDuration = 4.1f / _speedMult;
            _m.valueA   = 0.0f; // wakefulness 0..1
            float taps  = 7.0f + (float)_diffLevel * 2.0f;
            _m.valueB   = 1.0f / taps;
            _m.valueC   = (0.10f + 0.03f * (float)_diffLevel) * _speedMult; // cozy drift back to sleep
            _m.actionTimer = 0.0f;
            _m.count    = 0;
            return true;
        }

        // 195. Giant golden toast — hold while knife glides over toast to coat >= 75%!
        case MG_Z_TOAST_BUTTER: {
            _cmdText       = "BUTTER IT!";
            _hintText      = "HOLD OVER TOAST (75%+)";
            _mgDuration    = 4.5f / _speedMult;
            bool startLeft = (esp_random() & 1) == 0;
            _m.px          = startLeft ? 34.0f : 234.0f;
            float spd      = (146.0f + (float)_diffLevel * 24.0f) * _speedMult;
            _m.pvx         = startLeft ? spd : -spd;
            _m.step        = 0;     // 16-bit coverage mask across x=62..206 (16 strips of 9px)
            _m.count       = 0;     // bits set (0..16)
            _m.targetCount = 12;    // 12 / 16 = 75%!
            _m.valueA      = 0.0f;  // coverage fraction 0..1
            _m.valueB      = 0.0f;  // off-toast buttering smudge timer
            _m.valueC      = 0.48f / _speedMult; // max off-toast hold before tablecloth fail
            _m.flagA       = false; // true if currently holding button
            _m.flagB       = false; // true if smeared tablecloth
            return true;
        }

        // 196. Royal wax envelope slides under Red's brass crest stamp — tap aligned!
        case MG_Z_STAMP_SEAL: {
            _cmdText       = "STAMP IT!";
            _hintText      = "TAP WHEN SEAL ALIGNS!";
            _mgDuration    = 4.0f / _speedMult;
            bool startLeft = (esp_random() & 1) == 0;
            _m.ex[0]       = startLeft ? 60.0f : 208.0f; // envelope center X
            float spd      = (148.0f + (float)_diffLevel * 32.0f) * _speedMult;
            _m.evx[0]      = startLeft ? spd : -spd;
            _m.py          = 28.0f; // brass stamp Y
            _m.valueC      = 17.5f - (float)(_diffLevel - 1) * 2.5f; // seal hit tolerance
            _m.step        = 0; // 0 = envelope sliding, 1 = stamp slamming down!
            _m.flagA       = false;
            return true;
        }

        // 197. Giant stubby yellow pencil in hand-crank sharpener — mash to sharpen!
        case MG_Z_PENCIL_SHARP: {
            _cmdText    = "SHARPEN!";
            _hintText   = "MASH TO CRANK IT!!";
            _mgDuration = 4.0f / _speedMult;
            _m.valueA   = 0.0f; // sharpness 0..1
            float taps  = 7.0f + (float)_diffLevel * 2.0f;
            _m.valueB   = 1.0f / taps;
            _m.valueD   = 0.0f; // crank angle (radians)
            _m.actionTimer = 0.0f;
            _m.count    = 0;
            return true;
        }

        // 198. Giant close-up red boot — tap when bouncing lace loops cross dead-center!
        case MG_Z_SHOELACE_TIE: {
            _cmdText    = "TIE LACE!";
            _hintText   = "TAP WHEN LOOPS CROSS!";
            _mgDuration = 4.1f / _speedMult;
            _m.valueA   = ((esp_random() & 1) ? 1.57f : 4.71f) + randf(-0.25f, 0.25f);
            _m.valueB   = (2.65f + (float)_diffLevel * 0.62f) * _speedMult;
            _m.valueC   = 14.5f - (float)(_diffLevel - 1) * 2.1f; // crossing tolerance (px)
            _m.flagA    = false; // true if tangled on bad tap
            return true;
        }

        // 199. Vintage camera viewfinder — wait through 3... 2... CHEESE!, tap ONLY on FLASH!!
        case MG_Z_WAIT_SMILE: {
            _cmdText    = "SAY CHEESE!";
            _hintText   = "TAP ONLY ON FLASH!!";
            _mgDuration = 4.5f / _speedMult;
            _m.step     = 0; // 0="3...", 1="2...", 2="CHEESE...", 3="FLASH!!"
            _m.timerA   = 0.56f / _speedMult;
            _m.valueD   = randf(0.55f, 1.15f) / _speedMult; // suspenseful pause on CHEESE
            _m.timerB   = (0.88f - (float)(_diffLevel - 1) * 0.12f) / _speedMult; // flash tap window
            _m.flagA    = false; // blinked early
            _m.flagB    = false; // snapped win grin
            return true;
        }

        default:
            return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCHER
// =========================================================================

void RedWareGame::updateStageAbsurd2(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 188. MG_Z_CORK_POP — MASH TO SHAKE FIZZY CIDER BOTTLE!
        // -----------------------------------------------------------------
        case MG_Z_CORK_POP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.valueA += _m.valueB;
                _m.actionTimer = 0.13f;
                _m.count++;
                addShake(2.0f + _m.valueA * 2.2f);
                spawnBurst(CANVAS_CX + randf(-16.0f, 16.0f), 42.0f, 6, C_GOLD, C_CREAM, 30.0f, 95.0f, true, 2);
                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.09f);
                    addShake(6.5f);
                    addFlash(C_WHITE, 0.09f);
                    spawnBurst(CANVAS_CX, 26.0f, 38, C_CREAM, C_GOLD, 65.0f, 190.0f, true, 2);
                    spawnBurst(CANVAS_CX, 26.0f, 16, C_WHITE, C_AMBER, 45.0f, 145.0f, false, 2);
                    resolveOutcome(true, "POP!!");
                    return;
                }
            } else {
                _m.valueA -= _m.valueC * dt;
                if (_m.valueA < 0.0f) _m.valueA = 0.0f;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "FLAT CIDER!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 189. MG_Z_RADIO_TUNE — HOLD TO SLIDE DIAL, RELEASE ON GREEN BAND!
        // -----------------------------------------------------------------
        case MG_Z_RADIO_TUNE: {
            if (in.down && _mgTime > 0.08f) {
                _m.flagA = true;
                _m.timerA += dt;
                _m.valueA += _m.pvx * _m.valueD * dt;
                if (_m.valueA >= 0.96f) { _m.valueA = 0.96f; _m.pvx = -1.0f; }
                if (_m.valueA <= 0.04f) { _m.valueA = 0.04f; _m.pvx =  1.0f; }
                bool inBand = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
                if (inBand && (esp_random() % 5) == 0) {
                    float nx = 44.0f + _m.valueA * 180.0f;
                    spawnBurst(nx, 36.0f, 2, C_EMERALD, C_GOLD, 18.0f, 55.0f, false, 1);
                }
            }

            if (_m.flagA && _m.timerA > 0.04f && in.justReleased) {
                bool onStation = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
                float nx = 44.0f + _m.valueA * 180.0f;
                if (onStation) {
                    addHitstop(0.08f);
                    addShake(3.5f);
                    addFlash(C_EMERALD, 0.08f);
                    spawnBurst(nx, 38.0f, 28, C_EMERALD, C_GOLD, 45.0f, 135.0f, false, 2);
                    resolveOutcome(true, "TUNED IN!");
                } else {
                    addShake(4.8f);
                    spawnBurst(nx, 38.0f, 18, C_STONE, C_WHITE, 35.0f, 110.0f, true, 1);
                    resolveOutcome(false, "PURE STATIC!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "ALL STATIC!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 190. MG_Z_ZIP_HOOD — HOLD OR MASH TO ZIP CRIMSON HOOD TO TOP!
        // -----------------------------------------------------------------
        case MG_Z_ZIP_HOOD: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            _m.flagA = in.down;

            bool moved = false;
            if (in.justPressed) {
                _m.valueA += _m.valueC;
                _m.actionTimer = 0.12f;
                moved = true;
                addShake(1.8f);
            }
            if (in.down) {
                _m.valueA += _m.valueB * dt;
                moved = true;
                if ((esp_random() % 4) == 0) {
                    float zy = 94.0f - _m.valueA * 72.0f;
                    spawnBurst(CANVAS_CX, zy, 2, C_GOLD, C_CREAM, 22.0f, 65.0f, false, 1);
                }
            } else {
                _m.valueA -= _m.valueD * dt;
                if (_m.valueA < 0.0f) _m.valueA = 0.0f;
            }

            if (moved && _m.valueA >= 1.0f) {
                _m.valueA = 1.0f;
                addHitstop(0.08f);
                addShake(4.0f);
                addFlash(C_GOLD, 0.08f);
                spawnBurst(CANVAS_CX, 22.0f, 32, C_GOLD, C_CRIMSON, 45.0f, 145.0f, false, 2);
                resolveOutcome(true, "COZY ZIP!");
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "BRRR! COLD!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 191. MG_Z_SOUP_COOL — HOLD TO BLOW COOL CYAN GUSTS ON HOT SOUP!
        // -----------------------------------------------------------------
        case MG_Z_SOUP_COOL: {
            _m.flagA = in.down;

            if (in.down) {
                _m.valueA += _m.valueB * dt;
                if ((esp_random() % 3) == 0) {
                    spawnBurst(76.0f + randf(0.0f, 70.0f), 58.0f + randf(-10.0f, 10.0f),
                               2, C_CYAN, C_WHITE, 45.0f, 115.0f, false, 2);
                }
                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.08f);
                    addShake(3.2f);
                    addFlash(C_CYAN, 0.08f);
                    spawnBurst(156.0f, 66.0f, 30, C_CYAN, C_GOLD, 40.0f, 130.0f, false, 2);
                    resolveOutcome(true, "JUST RIGHT!");
                    return;
                }
            } else {
                _m.valueA -= _m.valueC * dt;
                if (_m.valueA < 0.0f) _m.valueA = 0.0f;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TOO HOT!!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 192. MG_Z_HAIR_PLUCK — SILVER TWEEZERS GLIDE -> TAP TO PLUCK!
        // -----------------------------------------------------------------
        case MG_Z_HAIR_PLUCK: {
            if (_m.step == 0) {
                _m.px += _m.pvx * dt;
                if (_m.px > 224.0f) { _m.px = 224.0f; _m.pvx = -fabsf(_m.pvx); }
                if (_m.px < 44.0f)  { _m.px = 44.0f;  _m.pvx =  fabsf(_m.pvx); }

                if (_mgTime > 0.14f && in.justPressed) {
                    _m.step  = 1;
                    _m.flagA = (fabsf(_m.px - _m.ex[0]) <= _m.valueC);
                    if (_m.flagA) {
                        _m.px = _m.ex[0];
                    }
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "STILL HAIRY!");
                }
            } else if (_m.step == 1) {
                _m.py += 460.0f * dt;
                if (_m.py >= 52.0f) {
                    _m.py = 52.0f;
                    if (_m.flagA) {
                        addHitstop(0.08f);
                        addShake(4.8f);
                        addFlash(C_WHITE, 0.08f);
                        spawnBurst(_m.ex[0], 54.0f, 28, C_GOLD, C_WHITE, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "YOINK!!");
                    } else {
                        addShake(5.5f);
                        addFlash(C_CRIMSON, 0.10f);
                        spawnBurst(_m.px, 56.0f, 20, C_CRIMSON, C_PINK, 40.0f, 120.0f, true, 2);
                        resolveOutcome(false, "YOWCH! SKIN!");
                    }
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 193. MG_Z_BURP_HOLD — HOLD PAWS OVER MOUTH DURING GREEN SURGE!
        // -----------------------------------------------------------------
        case MG_Z_BURP_HOLD: {
            _m.flagB = in.down;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if (in.down && _mgTime > 0.28f) {
                    _m.valueB += dt;
                    if (_m.valueB >= 0.42f / _speedMult) {
                        addHitstop(0.06f);
                        addShake(7.5f);
                        addFlash(C_EMERALD, 0.12f);
                        spawnBurst(CANVAS_CX, 46.0f, 34, C_EMERALD, C_GOLD, 70.0f, 190.0f, false, 2);
                        resolveOutcome(false, "HELD TOO EARLY!");
                        return;
                    }
                } else if (_m.valueB > 0.0f) {
                    _m.valueB -= 2.2f * dt;
                    if (_m.valueB < 0.0f) _m.valueB = 0.0f;
                }

                if (_m.timerA <= 0.0f) {
                    _m.step = 1; // GREEN RUMBLE SURGE!!
                    addShake(4.2f);
                    addFlash(C_EMERALD, 0.06f);
                }
            } else if (_m.step == 1) {
                if (in.down) {
                    _m.flagA = true;
                    _m.valueA += dt / _m.valueC;
                    if ((esp_random() % 4) == 0) {
                        addShake(1.7f);
                        spawnBurst(CANVAS_CX + randf(-30.0f, 30.0f), 40.0f,
                                   2, C_EMERALD, C_CYAN, 20.0f, 65.0f, false, 1);
                    }
                    if (_m.valueA >= 1.0f) {
                        _m.valueA = 1.0f;
                        addHitstop(0.08f);
                        addShake(3.4f);
                        addFlash(C_EMERALD, 0.08f);
                        spawnBurst(CANVAS_CX, 46.0f, 26, C_EMERALD, C_GOLD, 35.0f, 115.0f, false, 2);
                        resolveOutcome(true, "POLITE WOLF!");
                        return;
                    }
                } else {
                    _m.timerB -= (_m.flagA ? 2.2f : 1.0f) * dt;
                    if (_m.timerB <= 0.0f) {
                        addHitstop(0.08f);
                        addShake(9.0f);
                        addFlash(C_EMERALD, 0.14f);
                        spawnBurst(CANVAS_CX, 46.0f, 40, C_EMERALD, C_GRASS_HI, 80.0f, 210.0f, false, 3);
                        resolveOutcome(false, "BUUURP!! GROSS!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration) {
                if (_m.step == 1 && _m.valueA >= 0.72f && in.down) {
                    resolveOutcome(true, "POLITE WOLF!");
                } else {
                    addShake(8.0f);
                    resolveOutcome(false, "BUUURP!! GROSS!");
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 194. MG_Z_WAKE_GRANDMA — MASH TO SHAKE & RING TWIN-BELL CLOCK!
        // -----------------------------------------------------------------
        case MG_Z_WAKE_GRANDMA: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.valueA += _m.valueB;
                _m.actionTimer = 0.13f;
                _m.count++;
                addShake(2.4f);
                spawnBurst(200.0f, 38.0f, 7, C_GOLD, C_RED_BRIGHT, 40.0f, 115.0f, false, 2);
                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.09f);
                    addShake(5.5f);
                    addFlash(C_GOLD, 0.09f);
                    spawnBurst(82.0f, 52.0f, 28, C_GOLD, C_WHITE, 45.0f, 140.0f, true, 2);
                    spawnBurst(200.0f, 44.0f, 16, C_AMBER, C_GOLD, 50.0f, 150.0f, false, 2);
                    resolveOutcome(true, "GOOD MORNING!");
                    return;
                }
            } else {
                _m.valueA -= _m.valueC * dt;
                if (_m.valueA < 0.0f) _m.valueA = 0.0f;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "FIVE MORE MIN!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 195. MG_Z_TOAST_BUTTER — HOLD OVER TOAST TO COAT >= 75% BUTTER!
        // -----------------------------------------------------------------
        case MG_Z_TOAST_BUTTER: {
            float prevPx = _m.px;
            _m.px += _m.pvx * dt;
            if (_m.px > 236.0f) { _m.px = 236.0f; _m.pvx = -fabsf(_m.pvx); }
            if (_m.px < 32.0f)  { _m.px = 32.0f;  _m.pvx =  fabsf(_m.pvx); }

            _m.flagA = in.down;
            if (in.down && _mgTime > 0.08f) {
                bool onToast = (_m.px >= 56.0f && _m.px <= 212.0f);
                if (onToast) {
                    // Swept segment coverage over all 16 vertical slices (x = 62..206, 9px each)
                    float xLo = (prevPx < _m.px) ? prevPx : _m.px;
                    float xHi = (prevPx > _m.px) ? prevPx : _m.px;
                    int i0 = (int)((xLo - 62.0f) / 9.0f);
                    int i1 = (int)((xHi - 62.0f) / 9.0f);
                    if (i0 < 0)  i0 = 0;
                    if (i1 > 15) i1 = 15;
                    int prevCount = _m.count;
                    for (int i = i0; i <= i1; ++i) {
                        _m.step |= (1 << i);
                    }
                    _m.count  = countBits16(_m.step);
                    _m.valueA = (float)_m.count / 16.0f;
                    if (_m.count > prevCount) {
                        spawnBurst(_m.px, 60.0f + randf(-12.0f, 12.0f), 3, C_GOLD, C_CREAM, 20.0f, 65.0f, true, 2);
                    }
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.08f);
                        addShake(3.8f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst(CANVAS_CX, 58.0f, 32, C_GOLD, C_CREAM, 45.0f, 140.0f, true, 2);
                        resolveOutcome(true, "BUTTERY!!");
                        return;
                    }
                } else if (_m.px < 48.0f || _m.px > 220.0f) {
                    // Holding clearly off the toast smears the tablecloth!
                    _m.flagB = true;
                    _m.valueB += dt;
                    if ((esp_random() % 4) == 0) {
                        spawnBurst(_m.px, 72.0f, 2, C_GOLD, C_AMBER, 20.0f, 60.0f, true, 1);
                    }
                    if (_m.valueB >= _m.valueC) {
                        addShake(5.0f);
                        addFlash(C_AMBER, 0.10f);
                        spawnBurst(_m.px, 72.0f, 20, C_GOLD, C_CRIMSON, 40.0f, 120.0f, true, 2);
                        resolveOutcome(false, "MESSY TABLE!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration) {
                if (_m.count >= _m.targetCount) {
                    resolveOutcome(true, "BUTTERY!!");
                } else {
                    resolveOutcome(false, "DRY TOAST!");
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 196. MG_Z_STAMP_SEAL — ROYAL ENVELOPE SLIDES UNDER BRASS STAMP!
        // -----------------------------------------------------------------
        case MG_Z_STAMP_SEAL: {
            if (_m.step == 0) {
                _m.ex[0] += _m.evx[0] * dt;
                if (_m.ex[0] > 210.0f) { _m.ex[0] = 210.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
                if (_m.ex[0] < 58.0f)  { _m.ex[0] = 58.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }

                if (_mgTime > 0.14f && in.justPressed) {
                    _m.step  = 1;
                    _m.flagA = (fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueC);
                    if (_m.flagA) {
                        _m.ex[0] = (float)CANVAS_CX;
                    }
                }
                if (_mgTime >= _mgDuration) {
                    resolveOutcome(false, "UNSEALED!");
                }
            } else if (_m.step == 1) {
                _m.py += 580.0f * dt;
                if (_m.py >= 56.0f) {
                    _m.py = 56.0f;
                    if (_m.flagA) {
                        addHitstop(0.09f);
                        addShake(5.5f);
                        addFlash(C_GOLD, 0.08f);
                        spawnBurst(CANVAS_CX, 66.0f, 32, C_CRIMSON, C_GOLD, 50.0f, 150.0f, true, 2);
                        resolveOutcome(true, "SEALED!");
                    } else {
                        addShake(5.0f);
                        spawnBurst(CANVAS_CX, 68.0f, 22, C_CRIMSON, C_RED_BRIGHT, 40.0f, 125.0f, true, 2);
                        resolveOutcome(false, "CROOKED WAX!");
                    }
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 197. MG_Z_PENCIL_SHARP — MASH TO CRANK SHARPENER UNTIL RAZOR SHARP!
        // -----------------------------------------------------------------
        case MG_Z_PENCIL_SHARP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            if (in.justPressed) {
                _m.valueA += _m.valueB;
                _m.valueD += 1.45f;
                _m.actionTimer = 0.13f;
                _m.count++;
                addShake(2.2f);
                spawnBurst(158.0f, 76.0f, 8, C_GOLD, C_CREAM, 35.0f, 105.0f, true, 2);
                if (_m.valueA >= 1.0f) {
                    _m.valueA = 1.0f;
                    addHitstop(0.09f);
                    addShake(4.8f);
                    addFlash(C_WHITE, 0.09f);
                    spawnBurst(176.0f, 52.0f, 34, C_WHITE, C_GOLD, 50.0f, 160.0f, false, 2);
                    resolveOutcome(true, "SHARP!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "STILL DULL!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 198. MG_Z_SHOELACE_TIE — TAP WHEN SWINGING LOOPS CROSS DEAD-CENTER!
        // -----------------------------------------------------------------
        case MG_Z_SHOELACE_TIE: {
            _m.valueA += _m.valueB * dt;
            float spread = sinf(_m.valueA) * 56.0f;

            if (_mgTime > 0.14f && in.justPressed) {
                if (fabsf(spread) <= _m.valueC) {
                    addHitstop(0.08f);
                    addShake(4.0f);
                    addFlash(C_WHITE, 0.08f);
                    spawnBurst(CANVAS_CX, 46.0f, 30, C_CREAM, C_GOLD, 45.0f, 145.0f, true, 2);
                    resolveOutcome(true, "TIED!");
                } else {
                    _m.flagA = true;
                    addShake(5.0f);
                    spawnBurst(CANVAS_CX, 48.0f, 20, C_CRIMSON, C_CREAM, 35.0f, 110.0f, true, 2);
                    resolveOutcome(false, "TANGLED KNOT!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "TRIPPED!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 199. MG_Z_WAIT_SMILE — 3... 2... CHEESE! TAP ONLY ON FLASH!!
        // -----------------------------------------------------------------
        case MG_Z_WAIT_SMILE: {
            if (_m.step < 3) {
                if (_mgTime > 0.20f && in.justPressed) {
                    _m.flagA = true; // blinked early!
                    addHitstop(0.06f);
                    addShake(5.0f);
                    addFlash(C_WHITE, 0.12f);
                    spawnBurst(CANVAS_CX, 56.0f, 18, C_WHITE, C_CRIMSON, 35.0f, 105.0f, false, 2);
                    resolveOutcome(false, "BLINKED EARLY!");
                    return;
                }

                _m.timerA -= dt;
                if (_m.timerA <= 0.0f) {
                    _m.step++;
                    if (_m.step == 1) {
                        _m.timerA = 0.56f / _speedMult;
                    } else if (_m.step == 2) {
                        _m.timerA = _m.valueD; // suspenseful pause on CHEESE!
                    } else if (_m.step == 3) {
                        addFlash(C_WHITE, 0.08f);
                        addShake(2.2f);
                    }
                }
            } else {
                _m.timerB -= dt;
                if (in.justPressed) {
                    _m.flagB = true;
                    addHitstop(0.09f);
                    addShake(4.2f);
                    addFlash(C_WHITE, 0.15f);
                    spawnBurst(96.0f,  58.0f, 18, C_GOLD, C_WHITE, 45.0f, 140.0f, false, 2);
                    spawnBurst(172.0f, 58.0f, 18, C_GOLD, C_CYAN,  45.0f, 140.0f, false, 2);
                    resolveOutcome(true, "PERFECT SHOT!");
                    return;
                }
                if (_m.timerB <= 0.0f) {
                    addFlash(C_WHITE, 0.10f);
                    addShake(4.5f);
                    resolveOutcome(false, "MISSED FLASH!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(false, "MISSED FLASH!");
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

void RedWareGame::renderStageAbsurd2(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 188. MG_Z_CORK_POP — GIANT FIZZY APPLE CIDER BOTTLE!
        // -----------------------------------------------------------------
        case MG_Z_CORK_POP: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            // Shake displacement on mash + high-pressure trembling!
            int shakeY = 0;
            int shakeX = 0;
            if (_outcome == Outcome::PENDING) {
                if (_m.actionTimer > 0.0f) {
                    shakeY = (_m.count & 1) ? -7 : 5;
                    shakeX = (_m.count & 1) ? 3 : -3;
                } else if (_m.valueA > 0.45f) {
                    shakeX = (((int)(_mgTime * 55.0f)) & 1) ? 2 : -2;
                }
            }

            int bx = CANVAS_CX + shakeX;
            int by = 62 + shakeY;

            // Huge pressurized glow halo behind bottle as foam peaks!
            if (_m.valueA > 0.50f && _outcome == Outcome::PENDING) {
                int hr = 28 + (int)(_m.valueA * 18.0f);
                gfx.fillCircleBlend50(bx, by - 10, hr, (_m.valueA > 0.80f) ? C_RED_BRIGHT : C_GOLD);
            }

            // Bottle glass colors
            uint16_t glassDk  = rgb565BE(18, 92, 52);
            uint16_t glassMid = rgb565BE(34, 146, 78);
            uint16_t glassHi  = rgb565BE(124, 224, 152);
            uint16_t ciderCol = rgb565BE(238, 154, 28);

            // Bottle neck (bx-11..bx+11, by-36..by-14)
            gfx.fillRect(bx - 11, by - 36, 22, 24, glassMid);
            gfx.drawRect(bx - 11, by - 36, 22, 24, C_OUTLINE);
            // Neck lip ring
            gfx.fillRoundedRect(bx - 14, by - 38, 28, 7, glassDk);
            gfx.drawRect(bx - 14, by - 38, 28, 7, C_OUTLINE);
            // Gold foil neck collar
            gfx.fillRect(bx - 11, by - 30, 22, 6, C_GOLD);
            gfx.drawHLine(bx - 11, by - 24, 22, C_OUTLINE);

            // Bottle shoulders & wide belly (stays cleanly above y=106!)
            int swell = (_outcome == Outcome::PENDING) ? (int)(_m.valueA * 4.0f) : 0;
            gfx.fillRoundedRect(bx - 30 - swell, by - 16, 60 + swell * 2, 48, glassMid);
            gfx.fillRect(bx - 28 - swell, by - 14, 10, 44, glassDk);
            gfx.drawRect(bx - 30 - swell, by - 16, 60 + swell * 2, 48, C_OUTLINE);

            // Rising fizzy amber cider + frothy white foam visible inside glass!
            int foamH    = 14 + (int)(_m.valueA * 44.0f);
            int ciderTop = by + 28 - foamH;
            if (ciderTop < by - 30) ciderTop = by - 30;
            int bodyTop  = (ciderTop < by - 12) ? (by - 12) : ciderTop;
            if (bodyTop < by + 30) {
                gfx.fillRect(bx - 26, bodyTop, 52, (by + 30) - bodyTop, ciderCol);
                gfx.fillRect(bx - 26, bodyTop, 52, 5, C_CREAM); // bubbly foam head in belly!
            }
            // Frothy white foam surging up the bottle neck!
            if (ciderTop < by - 10) {
                gfx.fillRect(bx - 8, ciderTop, 16, (by - 10) - ciderTop, C_CREAM);
            }
            for (int i = 0; i < 6; ++i) {
                int bubX = bx - 20 + i * 8 + (((int)(_mgTime * 20.0f) + i) & 3);
                int bubY = by + 22 - (((int)(_mgTime * 68.0f) + i * 11) % 32);
                gfx.fillCircle(bubX, bubY, 2, (i & 1) ? C_CREAM : C_GOLD);
            }

            // Cute parchment apple-cider label on belly!
            gfx.fillRoundedRect(bx - 24, by - 2, 48, 26, C_CREAM);
            gfx.drawRect(bx - 24, by - 2, 48, 26, C_WOOD_DARK);
            gfx.drawRect(bx - 22, by,     44, 22, C_AMBER);
            MgScenes::drawApple(gfx, bx - 12, by + 12, 4);
            gfx.drawText(bx - 3, by + 3,  "FIZZ", C_CRIMSON, 1, false);
            gfx.drawText(bx - 3, by + 12, "POP!", C_WOOD_DARK, 1, false);

            // Glass specular shine streak
            gfx.fillRect(bx + 19 + swell, by - 12, 4, 36, glassHi);
            gfx.fillRect(bx + 6, by - 32, 2, 14, C_WHITE);

            // Two cartoon hands firmly gripping & shaking the bottle sides!
            uint16_t skinCol = rgb565BE(255, 206, 168);
            for (int side = -1; side <= 1; side += 2) {
                int hx = bx + side * (36 + swell);
                int hy = by + 5 + (side < 0 ? 0 : -6);
                gfx.fillRoundedRect(hx - 10, hy - 10, 20, 22, skinCol);
                gfx.drawRect(hx - 10, hy - 10, 20, 22, C_OUTLINE);
                gfx.drawHLine(hx - 8, hy - 3, 16, C_OUTLINE);
                gfx.drawHLine(hx - 8, hy + 4, 16, C_OUTLINE);
            }

            // Giant tapered tan CORK!
            uint16_t corkCol = rgb565BE(196, 146, 86);
            uint16_t corkHi  = rgb565BE(228, 182, 122);
            if (_outcome == Outcome::WON) {
                // MASSIVE FOAMING CHAMPAGNE GEYSER + CORK BLASTING SKYWARD!!
                int geyserH = 18 + (int)(clampf(_outcomeTime * 150.0f, 0.0f, 52.0f));
                gfx.fillTriangle(bx - 6, by - 38, bx + 6, by - 38, bx, by - 38 - geyserH, C_CREAM);
                gfx.fillCircle(bx, by - 40 - geyserH / 2, 14, C_WHITE);
                gfx.fillCircle(bx - 16, by - 42 - geyserH / 3, 10, C_CREAM);
                gfx.fillCircle(bx + 16, by - 42 - geyserH / 3, 10, C_CREAM);
                drawComicBurst(gfx, bx, by - 40, 22, 9, C_GOLD, C_WHITE, _outcomeTime * 7.0f);

                int corkY = (by - 46) - (int)(_outcomeTime * 195.0f);
                int corkX = bx + (int)(sinf(_outcomeTime * 18.0f) * 8.0f);
                gfx.fillRoundedRect(corkX - 10, corkY - 12, 20, 14, corkCol);
                gfx.fillRect(corkX - 7, corkY - 10, 5, 10, corkHi);
                gfx.drawRect(corkX - 10, corkY - 12, 20, 14, C_OUTLINE);
                drawComicStar(gfx, bx - 26, by - 44, 5, C_GOLD);
                drawComicStar(gfx, bx + 26, by - 34, 5, C_WHITE);
            } else {
                int nudge = (int)(_m.valueA * 6.0f);
                int cy = by - 47 - nudge;
                gfx.fillRoundedRect(bx - 9, cy, 18, 12, corkCol);
                gfx.fillRect(bx - 6, cy + 2, 4, 8, corkHi);
                gfx.drawRect(bx - 9, cy, 18, 12, C_OUTLINE);

                if (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING) {
                    drawSweatDrop(gfx, bx - 48, by - 22);
                    drawSweatDrop(gfx, bx + 48, by - 22);
                    gfx.drawTextOutlined(bx + 34, by - 34, (_m.count & 1) ? "SHAKE!" : "FIZZ!!",
                                         C_GOLD, C_OUTLINE, 1);
                }
                if (_outcome == Outcome::LOST) {
                    gfx.drawTextOutlinedCentered(bx, by - 56, "..psst", C_CREAM, C_OUTLINE, 1);
                }
            }

            // Crisp pressure meter top-right!
            uint16_t mCol = (_m.valueA > 0.78f) ? C_RED_BRIGHT : ((_m.valueA > 0.45f) ? C_GOLD : C_EMERALD);
            MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, _m.valueA, mCol);
            break;
        }

        // -----------------------------------------------------------------
        // 189. MG_Z_RADIO_TUNE — VINTAGE WOODEN RADIO DIAL + STATIC SNOW!
        // -----------------------------------------------------------------
        case MG_Z_RADIO_TUNE: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            bool onBand = (_m.valueA >= _m.valueB && _m.valueA <= _m.valueC);
            bool tuned  = (_outcome == Outcome::WON) || (onBand && _outcome == Outcome::PENDING);

            // Telescoping chrome radio antenna peeking up from top-right!
            gfx.drawLine(216, 18, 250, 2, C_STONE, 2);
            gfx.fillCircle(250, 2, 3, C_WHITE);
            if (tuned) {
                int wR = 6 + ((int)(_globalTime * 16.0f) % 10);
                gfx.drawCircle(250, 2, wR, C_EMERALD);
            }

            // Vintage walnut wooden radio cabinet!
            uint16_t walDk  = rgb565BE(74, 38, 18);
            uint16_t walMid = rgb565BE(126, 68, 32);
            uint16_t walHi  = rgb565BE(168, 98, 48);
            gfx.fillRoundedRect(20, 14, 228, 88, walMid);
            gfx.fillRect(24, 16, 220, 6, walHi);
            gfx.fillRect(24, 94, 220, 6, walDk);
            gfx.drawRect(20, 14, 228, 88, C_OUTLINE);
            gfx.drawRect(23, 17, 222, 82, C_GOLD);

            // Illuminated glass tuner dial window (x=38..230, y=24..54)
            int dialX = 38, dialY = 24, dialW = 192, dialH = 30;
            gfx.fillRect(dialX, dialY, dialW, dialH, rgb565BE(18, 26, 30));
            gfx.drawRect(dialX, dialY, dialW, dialH, C_GOLD);

            // Static snow speckles inside dial when off-station!
            if (!tuned) {
                for (int i = 0; i < 42; ++i) {
                    int sx = dialX + 2 + (int)(esp_random() % (uint32_t)(dialW - 4));
                    int sy = dialY + 2 + (int)(esp_random() % (uint32_t)(dialH - 4));
                    gfx.putPixel(sx, sy, (i & 1) ? C_WHITE : C_STONE);
                }
            }

            // Glowing GREEN target music station band!
            int gx0 = 44 + (int)(_m.valueB * 180.0f);
            int gx1 = 44 + (int)(_m.valueC * 180.0f);
            int gw  = gx1 - gx0;
            if (gw < 6) gw = 6;
            bool pulseG = (((int)(_globalTime * 10.0f)) & 1) == 0;
            gfx.fillRect(gx0, dialY + 2, gw, dialH - 4,
                         tuned ? C_EMERALD : (pulseG ? rgb565BE(26, 152, 74) : rgb565BE(20, 118, 58)));
            gfx.drawRect(gx0, dialY + 2, gw, dialH - 4, C_WHITE);
            drawMusicNote(gfx, (gx0 + gx1) / 2, dialY + 15, C_GOLD);

            // Frequency scale hash marks along bottom of glass dial
            for (int i = 0; i <= 18; ++i) {
                int tx = 44 + i * 10;
                int th = (i % 3 == 0) ? 7 : 4;
                gfx.drawVLine(tx, dialY + dialH - th - 1, th, C_CREAM);
            }
            gfx.drawText(42,  dialY + 3, "88",  C_AMBER, 1, false);
            gfx.drawText(125, dialY + 3, "98",  C_AMBER, 1, false);
            gfx.drawText(205, dialY + 3, "108", C_AMBER, 1, false);

            // Sliding glowing tuner needle!
            int needleX = 44 + (int)(_m.valueA * 180.0f);
            gfx.fillRect(needleX - 1, dialY + 1, 3, dialH - 2, onBand ? C_WHITE : C_RED_BRIGHT);
            gfx.drawVLine(needleX, dialY + 1, dialH - 2, onBand ? C_GOLD : C_CRIMSON);
            gfx.fillTriangle(needleX, dialY + 4, needleX - 4, dialY - 1, needleX + 4, dialY - 1,
                             onBand ? C_EMERALD : C_GOLD);

            // Woven vintage speaker cloth grille in lower center (x=76..192, y=60..92)
            gfx.fillRoundedRect(76, 60, 116, 32, rgb565BE(64, 46, 34));
            for (int y = 63; y < 90; y += 4) {
                gfx.drawHLine(78, y, 112, rgb565BE(96, 74, 54));
            }
            gfx.drawRect(76, 60, 116, 32, C_GOLD);

            // Speaker audio visualization!
            if (tuned) {
                int bounce = (int)(fabsf(sinf(_globalTime * 14.0f)) * 4.0f);
                gfx.drawCircle(CANVAS_CX, 76, 11 + bounce / 2, C_EMERALD);
                drawMusicNote(gfx, 96,  74 - bounce, C_GOLD);
                drawMusicNote(gfx, 134, 72 + bounce / 2, C_CYAN);
                drawMusicNote(gfx, 172, 74 - bounce, C_EMERALD);
                if (_outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 64, "RELEASE!", C_EMERALD, C_OUTLINE, 1);
                }
            } else {
                // Static snow + jagged static buzz across speaker grille!
                for (int i = 0; i < 28; ++i) {
                    int sx = 78 + (int)(esp_random() % 112);
                    int sy = 62 + (int)(esp_random() % 28);
                    gfx.putPixel(sx, sy, (i & 1) ? C_WHITE : C_STONE);
                }
                int jOff = (((int)(_mgTime * 30.0f)) & 1) ? 2 : -2;
                gfx.drawTextOutlinedCentered(CANVAS_CX + jOff, 72, "KZZZT..!", C_CREAM, C_OUTLINE, 1);
            }

            // Twin bakelite knobs on left & right of speaker!
            for (int side = 0; side < 2; ++side) {
                int kx = (side == 0) ? 48 : 220;
                int ky = 76;
                gfx.fillCircle(kx, ky, 13, rgb565BE(34, 28, 36));
                gfx.drawCircle(kx, ky, 13, C_GOLD);
                gfx.fillCircle(kx, ky, 9, C_WOOD_DARK);
                float ang = (side == 0) ? 0.6f : (_m.valueA * 5.2f - 2.6f);
                gfx.drawLine(kx, ky, kx + (int)(cosf(ang) * 9.0f), ky + (int)(sinf(ang) * 9.0f), C_WHITE, 2);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 190. MG_Z_ZIP_HOOD — GIANT CLOSE-UP CRIMSON HOOD ZIPPER!
        // -----------------------------------------------------------------
        case MG_Z_ZIP_HOOD: {
            // Chilly sky peeking through the unzipped top V-gap!
            gfx.fillGradientV(0, 106, 68, 168, 245, 196, 232, 255);

            int zipY = 84 - (int)(_m.valueA * 66.0f);
            if (zipY < 18) zipY = 18;

            // Cozy white inner shirt + frosty drafts in the unzipped V opening!
            gfx.fillRect(60, 0, 148, zipY + 8, rgb565BE(228, 238, 250));
            if (_m.valueA < 0.92f && _outcome != Outcome::WON) {
                for (int i = 0; i < 6; ++i) {
                    int fx = CANVAS_CX - 34 + ((i * 17 + (int)(_mgTime * 55.0f)) % 68);
                    int fy = 10 + ((i * 13 + (int)(_mgTime * 35.0f)) % (zipY > 18 ? zipY - 8 : 10));
                    gfx.fillRect(fx, fy, 3, 3, C_CYAN);
                    gfx.putPixel(fx + 1, fy + 1, C_WHITE);
                }
            }

            // Giant plush crimson velvet cloak halves (split open above zipY, snug below!)
            uint16_t cloakDk  = rgb565BE(148, 16, 36);
            uint16_t cloakMid = C_CRIMSON;
            uint16_t cloakHi  = C_RED_BRIGHT;

            // Closed lower cloak below zipY
            gfx.fillRect(0, zipY, CANVAS_W, 106 - zipY, cloakMid);

            // Upper left & right cloak flaps opening in a wide V above zipY!
            int spreadTop = 10 + (int)((1.0f - _m.valueA) * 56.0f);
            gfx.fillRect(0, 0, CANVAS_CX - spreadTop, zipY + 2, cloakMid);
            gfx.fillTriangle(CANVAS_CX - spreadTop, 0, CANVAS_CX, zipY, CANVAS_CX - spreadTop, zipY, cloakMid);
            gfx.fillRect(CANVAS_CX + spreadTop, 0, CANVAS_W - (CANVAS_CX + spreadTop), zipY + 2, cloakMid);
            gfx.fillTriangle(CANVAS_CX + spreadTop, 0, CANVAS_CX, zipY, CANVAS_CX + spreadTop, zipY, cloakMid);

            // Velvet folds strictly on outer sleeves (never crossing the open V-gap!)
            static const int FOLD_X[4] = { 16, 42, 218, 244 };
            for (int i = 0; i < 4; ++i) {
                gfx.fillRect(FOLD_X[i], 0, 8, 106, cloakDk);
                gfx.drawVLine(FOLD_X[i] + 9, 0, 106, cloakHi);
            }

            // Warm plush lining along the V edges
            gfx.drawLine(CANVAS_CX - spreadTop, 0, CANVAS_CX - 3, zipY, C_OUTLINE, 3);
            gfx.drawLine(CANVAS_CX + spreadTop, 0, CANVAS_CX + 3, zipY, C_OUTLINE, 3);

            // Gleaming metallic zipper teeth!
            // 1) Interlocked teeth BELOW slider (zipY .. 104)
            gfx.fillRect(CANVAS_CX - 6, zipY, 12, 106 - zipY, cloakDk);
            for (int y = zipY + 4; y < 104; y += 5) {
                bool alt = ((y / 5) & 1) == 0;
                gfx.fillRect(CANVAS_CX - (alt ? 5 : 4), y, 9, 3, alt ? C_GOLD : C_AMBER);
                gfx.drawHLine(CANVAS_CX - 5, y + 3, 10, C_OUTLINE);
            }

            // 2) Separated teeth marching up BOTH V edges ABOVE slider!
            if (zipY > 20) {
                int steps = (zipY - 4) / 6;
                if (steps < 1) steps = 1;
                for (int i = 1; i <= steps; ++i) {
                    float t = (float)i / (float)steps;
                    int ty = (int)(t * (float)zipY);
                    int dx = (int)((1.0f - t) * (float)spreadTop) + 4;
                    gfx.fillRect(CANVAS_CX - dx - 2, ty, 5, 3, C_GOLD);
                    gfx.fillRect(CANVAS_CX + dx - 3, ty, 5, 3, C_GOLD);
                }
            }

            // Giant gleaming brass zipper slider & teardrop pull-tab at (CANVAS_CX, zipY)!
            int pullBounce = (_m.actionTimer > 0.0f) ? -3 : 0;
            // Slider body
            gfx.fillRoundedRect(CANVAS_CX - 9, zipY - 8, 18, 15, C_GOLD);
            gfx.fillRect(CANVAS_CX - 6, zipY - 6, 5, 10, C_CREAM);
            gfx.drawRect(CANVAS_CX - 9, zipY - 8, 18, 15, C_OUTLINE);
            // Hanging teardrop pull-tab (cleanly above y=106 even at 0%!)
            int tabY = zipY + 6 + pullBounce;
            gfx.fillRoundedRect(CANVAS_CX - 6, tabY, 12, 13, C_AMBER);
            gfx.fillRoundedRect(CANVAS_CX - 4, tabY + 2, 8, 9, C_GOLD);
            gfx.fillCircle(CANVAS_CX, tabY + 8, 2, C_OUTLINE);
            gfx.drawRect(CANVAS_CX - 6, tabY, 12, 13, C_OUTLINE);

            // Red's cartoon pinching fingertips gripping the pull-tab when active!
            if ((_m.flagA || _m.actionTimer > 0.0f) && _outcome == Outcome::PENDING) {
                uint16_t skinCol = rgb565BE(255, 206, 168);
                gfx.fillRoundedRect(CANVAS_CX + 6, tabY + 2, 24, 12, skinCol);
                gfx.drawRect(CANVAS_CX + 6, tabY + 2, 24, 12, C_OUTLINE);
                gfx.drawTextOutlined(CANVAS_CX + 28, zipY - 8, "ZIIIP!", C_GOLD, C_OUTLINE, 1);
            }

            if (_outcome == Outcome::WON) {
                // Cozy warm hearts & stars bursting around fully zipped crimson hood!
                int fBob = (int)(sinf(_outcomeTime * 12.0f) * 3.0f);
                drawMiniHeart(gfx, CANVAS_CX - 34, 34 + fBob, C_PINK);
                drawMiniHeart(gfx, CANVAS_CX + 34, 34 - fBob, C_PINK);
                drawComicStar(gfx, CANVAS_CX, 22, 7, C_GOLD);
                drawComicStar(gfx, CANVAS_CX - 22, 54, 5, C_WHITE);
                drawComicStar(gfx, CANVAS_CX + 22, 54, 5, C_GOLD);
            } else if (_outcome == Outcome::LOST) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 32, "BRRRR!!", C_CYAN, C_OUTLINE, 2);
            }

            // Crisp top-right zip progress bar
            MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, _m.valueA, (_m.valueA > 0.72f) ? C_EMERALD : C_GOLD);
            break;
        }

        // -----------------------------------------------------------------
        // 191. MG_Z_SOUP_COOL — GIANT SPOON OF SCALDING SOUP + BLOWING RED!
        // -----------------------------------------------------------------
        case MG_Z_SOUP_COOL: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            bool blowing = _m.flagA && (_outcome == Outcome::PENDING);
            float cool01 = clampf(_m.valueA, 0.0f, 1.0f);

            // Giant close-up profile of Red blowing on left side (x=0..72)!
            uint16_t skinCol = rgb565BE(255, 206, 168);
            // Red's crimson hood framing left edge
            gfx.fillCircle(20, 56, 40, C_CRIMSON);
            gfx.drawCircle(20, 56, 40, C_OUTLINE);
            // Face profile
            gfx.fillCircle(36, 56, 26, skinCol);
            gfx.drawCircle(36, 56, 26, C_OUTLINE);
            // Expressive eye!
            if (_outcome == Outcome::WON) {
                gfx.drawLine(40, 46, 46, 42, C_OUTLINE, 2);
                gfx.drawLine(46, 42, 52, 46, C_OUTLINE, 2);
            } else if (blowing) {
                // Squinting hard while blowing!
                gfx.drawLine(40, 43, 50, 47, C_OUTLINE, 2);
                gfx.drawLine(40, 51, 50, 47, C_OUTLINE, 2);
            } else {
                gfx.fillCircle(45, 46, 5, C_WHITE);
                gfx.fillCircle(47, 46, 2, C_BLACK);
                gfx.drawCircle(45, 46, 5, C_OUTLINE);
            }

            // Puffed-out rosy cheek + puckered mouth!
            int cheekR = blowing ? 11 : 6;
            gfx.fillCircle(44, 62, cheekR, blowing ? C_PINK : rgb565BE(255, 166, 174));
            if (blowing) gfx.drawCircle(44, 62, cheekR, C_OUTLINE);
            // Puckered lips pointing right at the soup
            gfx.fillCircle(63, 60, blowing ? 5 : 3, C_RED_BRIGHT);
            gfx.fillCircle(64, 60, 2, C_OUTLINE);
            if (_outcome == Outcome::LOST) {
                // Steamed red tongue sticking out!
                gfx.fillRoundedRect(60, 60, 16, 7, C_RED_BRIGHT);
                gfx.drawRect(60, 60, 16, 7, C_OUTLINE);
            }

            // Giant gleaming silver soup spoon (bowl centered x=156, y=70; handle -> right)!
            gfx.fillRoundedRect(198, 63, 70, 11, C_STONE);
            gfx.fillRect(200, 65, 66, 3, C_WHITE);
            gfx.drawRect(198, 63, 70, 11, C_OUTLINE);

            // Spoon metallic bowl rim
            gfx.fillRoundedRect(102, 54, 108, 36, C_STONE);
            gfx.fillRoundedRect(106, 58, 100, 28, C_WHITE);
            gfx.drawRect(102, 54, 108, 36, C_OUTLINE);

            // Soup color transitions from volcanic bright red -> simmering orange -> warm golden tomato!
            uint8_t sr = (uint8_t)(255 - cool01 * 18.0f);
            uint8_t sg = (uint8_t)(32  + cool01 * 144.0f);
            uint8_t sb = (uint8_t)(24  + cool01 * 48.0f);
            uint16_t soupCol = rgb565BE(sr, sg, sb);
            gfx.fillRoundedRect(110, 60, 92, 22, soupCol);
            // Cute floating green parsley herbs + cream swirl on soup!
            gfx.fillRect(132, 68, 4, 3, C_GRASS_HI);
            gfx.fillRect(166, 65, 4, 3, C_GRASS_HI);
            gfx.fillRect(150, 74, 4, 3, C_GRASS_HI);
            gfx.drawHLine(126, 64, 18, C_CREAM);

            // Boiling lava bubbles when still hot!
            if (cool01 < 0.78f) {
                int nBub = (cool01 < 0.4f) ? 4 : 2;
                for (int i = 0; i < nBub; ++i) {
                    int bx = 122 + i * 20;
                    int br = 2 + (((int)(_mgTime * 12.0f) + i) % 3);
                    gfx.drawCircle(bx, 70, br, C_GOLD);
                }
            }

            // Rising wavy scalding steam curls (bend dramatically right & shrink when blowing!)
            int steamCount = (cool01 > 0.88f) ? 1 : (cool01 > 0.45f ? 3 : 5);
            int steamH     = (int)((1.0f - cool01 * 0.72f) * 34.0f);
            int bendX      = blowing ? 26 : 0;
            uint16_t stCol = (cool01 < 0.40f) ? C_RED_BRIGHT : C_WHITE;
            for (int i = 0; i < steamCount; ++i) {
                int sx = 122 + i * 17;
                int sy = 56;
                int prevX = sx, prevY = sy;
                for (int s = 1; s <= 4; ++s) {
                    float f = (float)s / 4.0f;
                    int nx = sx + (int)(f * (float)bendX) + (int)(sinf(_mgTime * 9.0f + i * 1.5f + s) * 4.0f);
                    int ny = sy - (int)(f * (float)steamH);
                    gfx.drawLine(prevX, prevY, nx, ny, stCol, (cool01 < 0.4f) ? 2 : 1);
                    prevX = nx; prevY = ny;
                }
            }

            // Sweeping cool CYAN wind gusts when holding button!
            if (blowing) {
                for (int i = 0; i < 4; ++i) {
                    int wy = 48 + i * 7;
                    int wx = 70 + (((int)(_mgTime * 190.0f) + i * 26) % 92);
                    gfx.drawLine(wx, wy, wx + 22, wy + (i & 1 ? 2 : -2), C_CYAN, 2);
                    gfx.drawLine(wx + 6, wy - 1, wx + 24, wy - 1, C_WHITE, 1);
                }
                gfx.drawTextOutlined(76, 30, "WHOOOSH!", C_CYAN, C_OUTLINE, 1);
            } else if (_outcome == Outcome::PENDING) {
                gfx.drawTextOutlinedCentered(156, 24, "SCALDING!!", C_RED_BRIGHT, C_OUTLINE, 1);
            }

            // Cartoon thermometer on far right (x=244, y=22..94)
            gfx.fillRoundedRect(241, 22, 10, 62, C_WHITE);
            gfx.drawRect(241, 22, 10, 62, C_OUTLINE);
            gfx.fillCircle(246, 86, 8, (cool01 > 0.78f) ? C_EMERALD : C_RED_BRIGHT);
            gfx.drawCircle(246, 86, 8, C_OUTLINE);
            int mercH = 8 + (int)((1.0f - cool01) * 48.0f);
            gfx.fillRect(244, 80 - mercH, 4, mercH, (cool01 > 0.78f) ? C_EMERALD : C_RED_BRIGHT);

            if (_outcome == Outcome::WON) {
                drawMiniHeart(gfx, 134, 42, C_PINK);
                drawMiniHeart(gfx, 178, 40, C_GOLD);
                drawComicStar(gfx, 156, 34, 6, C_CYAN);
            }

            // Crisp top-right cool progress meter!
            MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, cool01, (cool01 > 0.72f) ? C_CYAN : C_ORANGE);
            break;
        }

        // -----------------------------------------------------------------
        // 192. MG_Z_HAIR_PLUCK — GIANT WOLF EYEBROW + GLOWING WHISKER!
        // -----------------------------------------------------------------
        case MG_Z_HAIR_PLUCK: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            int hairX = (int)_m.ex[0];
            int twX   = (int)_m.px;
            int twY   = (int)_m.py;

            // Giant close-up Wolf forehead & face skin (y=50..106)
            uint16_t wolfFur = rgb565BE(82, 84, 104);
            uint16_t browCol = rgb565BE(44, 42, 58);
            gfx.fillRect(0, 54, CANVAS_W, 52, wolfFur);
            gfx.drawHLine(0, 54, CANVAS_W, C_OUTLINE);

            // Huge expressive golden Wolf eye staring nervously UP at the gliding tweezers!
            int eyeCX = CANVAS_CX;
            int eyeCY = 88;
            gfx.fillRoundedRect(eyeCX - 54, eyeCY - 15, 108, 28, C_WHITE);
            gfx.drawRect(eyeCX - 54, eyeCY - 15, 108, 28, C_OUTLINE);
            int lookX = (int)clampf((_m.px - (float)CANVAS_CX) * 0.22f, -26.0f, 26.0f);
            if (_outcome == Outcome::LOST && _m.step == 1) {
                // Pinched eye squeezed shut in comic pain!
                gfx.fillRect(eyeCX - 52, eyeCY - 13, 104, 24, wolfFur);
                gfx.drawLine(eyeCX - 34, eyeCY - 8, eyeCX, eyeCY, C_OUTLINE, 3);
                gfx.drawLine(eyeCX - 34, eyeCY + 8, eyeCX, eyeCY, C_OUTLINE, 3);
                gfx.drawLine(eyeCX + 34, eyeCY - 8, eyeCX, eyeCY, C_OUTLINE, 3);
                gfx.drawLine(eyeCX + 34, eyeCY + 8, eyeCX, eyeCY, C_OUTLINE, 3);
            } else {
                // Big golden iris + tracking black pupil!
                int irisR = (_outcome == Outcome::WON) ? 10 : 12;
                gfx.fillCircle(eyeCX + lookX, eyeCY - 3, irisR, C_GOLD);
                gfx.drawCircle(eyeCX + lookX, eyeCY - 3, irisR, C_OUTLINE);
                gfx.fillCircle(eyeCX + lookX, eyeCY - 5, 6, C_BLACK);
                gfx.fillCircle(eyeCX + lookX - 2, eyeCY - 7, 2, C_WHITE);
            }

            // Thick bushy Wolf eyebrow ridge spanning the screen (y=48..68)!
            gfx.fillRoundedRect(14, 48, 240, 20, browCol);
            gfx.drawRect(14, 48, 240, 20, C_OUTLINE);
            for (int x = 22; x < 246; x += 14) {
                gfx.drawLine(x, 50, x + 6, 65, C_BLACK, 1);
                gfx.drawLine(x + 4, 51, x + 9, 64, rgb565BE(68, 66, 86), 1);
            }

            bool aligned = (fabsf(_m.px - _m.ex[0]) <= _m.valueC) && (_outcome == Outcome::PENDING);

            // The 1 glowing unruly golden stray whisker!
            int liftY = (_outcome == Outcome::WON) ? (int)(_outcomeTime * 110.0f) : 0;
            int wBaseY = 52 - liftY;
            // Glowing target halo around follicle root!
            if (_outcome == Outcome::PENDING) {
                gfx.fillCircleBlend50(hairX, 50, aligned ? 13 : 9, aligned ? C_EMERALD : C_GOLD);
                if (aligned) {
                    gfx.drawRingThick(hairX, 46, 14, 2, C_EMERALD);
                }
            }
            // Wavy golden curly whisker sprouting dramatically UP!
            int sway = (_outcome == Outcome::PENDING) ? (int)(sinf(_mgTime * 11.0f) * 3.0f) : 0;
            gfx.drawLine(hairX, wBaseY, hairX - 4 + sway, wBaseY - 12, C_OUTLINE, 4);
            gfx.drawLine(hairX - 4 + sway, wBaseY - 12, hairX + 5 + sway, wBaseY - 24, C_OUTLINE, 4);
            gfx.drawLine(hairX, wBaseY, hairX - 4 + sway, wBaseY - 12, C_GOLD, 2);
            gfx.drawLine(hairX - 4 + sway, wBaseY - 12, hairX + 5 + sway, wBaseY - 24, C_CREAM, 2);
            drawComicStar(gfx, hairX + 5 + sway, wBaseY - 24, 4, C_WHITE);

            // Gleaming silver cosmetic tweezers gliding overhead!
            int drawTwY = (_outcome == Outcome::WON) ? (twY - liftY) : twY;
            int jawSpread = (_m.step == 1 || _outcome == Outcome::WON) ? 2 : 9;
            // Top tweezers bridge
            gfx.fillRoundedRect(twX - 5, drawTwY - 28, 10, 10, C_STONE);
            gfx.drawRect(twX - 5, drawTwY - 28, 10, 10, C_OUTLINE);
            // Left & right gleaming silver prongs
            gfx.drawLine(twX - 3, drawTwY - 20, twX - jawSpread, drawTwY, C_OUTLINE, 4);
            gfx.drawLine(twX + 3, drawTwY - 20, twX + jawSpread, drawTwY, C_OUTLINE, 4);
            gfx.drawLine(twX - 3, drawTwY - 20, twX - jawSpread, drawTwY, C_WHITE, 2);
            gfx.drawLine(twX + 3, drawTwY - 20, twX + jawSpread, drawTwY, C_CYAN,  2);

            if (_outcome == Outcome::WON) {
                drawComicBurst(gfx, hairX, 52, 16, 7, C_GOLD, C_WHITE, _outcomeTime * 6.0f);
                drawSweatDrop(gfx, eyeCX - 66, 76);
                drawSweatDrop(gfx, eyeCX + 66, 76);
            } else if (_outcome == Outcome::LOST && _m.step == 1) {
                // Swollen comic red pinch bump!
                gfx.fillCircle(twX, 52, 7, C_RED_BRIGHT);
                gfx.drawCircle(twX, 52, 7, C_OUTLINE);
                drawComicBurst(gfx, twX, 52, 16, 7, C_CRIMSON, C_GOLD, _outcomeTime * 7.0f);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 193. MG_Z_BURP_HOLD — STUFFED WOLF TUMMY GREEN RUMBLE SURGE!
        // -----------------------------------------------------------------
        case MG_Z_BURP_HOLD: {
            bool inSurge  = (_m.step == 1);
            bool clamping = _m.flagB && (_outcome != Outcome::LOST);

            if (inSurge && _outcome == Outcome::PENDING) {
                // Flashing neon-green rumble studio during BURP SURGE!
                bool flash = (((int)(_mgTime * 16.0f)) & 1) == 0;
                gfx.fillGradientV(0, 106, 16, flash ? 112 : 68, 28, 22, 164, 52);
                for (int i = 0; i < 10; ++i) {
                    float a = (float)i * 0.6283f + _mgTime * 1.5f;
                    int x1 = CANVAS_CX + (int)(cosf(a) * 165.0f);
                    int y1 = 52 + (int)(sinf(a) * 100.0f);
                    gfx.drawLine(CANVAS_CX, 52, x1, y1, flash ? C_EMERALD : C_GOLD, 1);
                }
            } else {
                MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);
            }

            // Wooden feast table ledge at bottom with empty pie tin!
            gfx.fillRect(0, 92, CANVAS_W, 14, C_WOOD_DARK);
            gfx.drawHLine(0, 92, CANVAS_W, C_AMBER);
            gfx.fillRoundedRect(16, 86, 34, 8, C_STONE);
            gfx.fillRoundedRect(218, 86, 34, 8, C_STONE);

            // Giant close-up stuffed Wolf body & head centered!
            int jitX = (inSurge && _outcome == Outcome::PENDING)
                       ? ((((int)(_mgTime * 54.0f)) & 1) ? 2 : -2) : 0;
            int wx = CANVAS_CX + jitX;

            // Huge round rumbling stuffed Wolf tummy at bottom!
            int bellyR = 44 + (int)(sinf(_mgTime * (inSurge ? 28.0f : 10.0f)) * (inSurge ? 4.0f : 2.0f));
            uint16_t furMid = rgb565BE(84, 86, 106);
            uint16_t tummyCol = inSurge ? rgb565BE(98, 224, 96) : rgb565BE(152, 198, 128);
            gfx.fillCircle(wx, 94, bellyR, furMid);
            gfx.fillCircle(wx, 94, bellyR - 8, tummyCol);
            gfx.drawCircle(wx, 94, bellyR, C_OUTLINE);

            // Wolf head above tummy (turns hilarious sickly green while holding burp!)
            uint16_t headCol = furMid;
            if (clamping && inSurge) {
                headCol = (_m.valueA > 0.55f) ? rgb565BE(74, 178, 92) : rgb565BE(92, 136, 98);
            }
            gfx.fillTriangle(wx - 44, 18, wx - 54, 0, wx - 22, 8, furMid);
            gfx.fillTriangle(wx + 44, 18, wx + 54, 0, wx + 22, 8, furMid);
            gfx.fillRoundedRect(wx - 48, 8, 96, 56, headCol);
            gfx.drawRect(wx - 48, 8, 96, 56, C_OUTLINE);

            // Puffed-out straining green cheeks when clamping mouth!
            if (clamping && inSurge) {
                int pr = 11 + (int)(_m.valueA * 7.0f);
                gfx.fillCircle(wx - 34, 46, pr, C_EMERALD);
                gfx.fillCircle(wx + 34, 46, pr, C_EMERALD);
                gfx.drawCircle(wx - 34, 46, pr, C_OUTLINE);
                gfx.drawCircle(wx + 34, 46, pr, C_OUTLINE);
            }

            // Wolf eyes!
            if (_outcome == Outcome::WON) {
                gfx.drawHLine(wx - 28, 22, 12, C_WHITE);
                gfx.drawHLine(wx + 16, 22, 12, C_WHITE);
                drawSweatDrop(gfx, wx - 42, 18);
            } else if (inSurge) {
                // Scrunched panicked "> <" eyes!
                gfx.drawLine(wx - 30, 17, wx - 18, 23, C_WHITE, 2);
                gfx.drawLine(wx - 30, 29, wx - 18, 23, C_WHITE, 2);
                gfx.drawLine(wx + 30, 17, wx + 18, 23, C_WHITE, 2);
                gfx.drawLine(wx + 30, 29, wx + 18, 23, C_WHITE, 2);
            } else {
                gfx.fillCircle(wx - 22, 23, 6, C_WHITE);
                gfx.fillCircle(wx + 22, 23, 6, C_WHITE);
                gfx.fillCircle(wx - 22, 25, 3, C_BLACK);
                gfx.fillCircle(wx + 22, 25, 3, C_BLACK);
            }

            // Snout nose
            gfx.fillRoundedRect(wx - 10, 28, 20, 10, rgb565BE(32, 28, 40));

            // Mouth / rising green gas bubbles!
            if (_outcome == Outcome::LOST) {
                // COLOSSAL COMIC GREEN BURP CLOUD ERUPTING!
                gfx.fillCircle(wx, 48, 13, rgb565BE(36, 12, 26));
                float ex = clampf(_outcomeTime * 3.0f, 0.2f, 1.0f);
                int r1 = (int)(ex * 54.0f);
                int r2 = (int)(ex * 36.0f);
                gfx.fillCircleBlend50(wx, 44, r1 + 12, C_EMERALD);
                gfx.fillCircle(wx - 32, 36, r2, C_GRASS_HI);
                gfx.fillCircle(wx + 32, 36, r2, C_GRASS_HI);
                gfx.fillCircle(wx,      28, r2 + 6, C_EMERALD);
                gfx.drawCircle(wx,      28, r2 + 6, C_OUTLINE);
                gfx.drawTextOutlinedCentered(wx, 24, "BUUURP!!", C_GOLD, C_OUTLINE, 2);
            } else {
                // Mouth oval
                gfx.fillRoundedRect(wx - 18, 42, 36, 14, inSurge ? C_EMERALD : rgb565BE(74, 24, 38));
                gfx.drawRect(wx - 18, 42, 36, 14, C_OUTLINE);

                // Rising green tummy bubbles heading toward mouth during step 0!
                if (_outcome == Outcome::PENDING && !inSurge) {
                    float frac = clampf(1.0f - _m.timerA / (_m.valueD > 0.01f ? _m.valueD : 1.0f), 0.0f, 1.0f);
                    int bubY = 90 - (int)(frac * 42.0f);
                    gfx.fillCircle(wx - 8, bubY, 5, C_EMERALD);
                    gfx.fillCircle(wx + 8, bubY + 6, 4, C_GRASS_HI);
                    gfx.drawCircle(wx - 8, bubY, 5, C_OUTLINE);
                    gfx.drawTextOutlinedCentered(44, 26, "GRUMBLE", C_EMERALD, C_OUTLINE, 1);
                    gfx.drawTextOutlinedCentered(44, 38, "WAIT...", C_CREAM, C_OUTLINE, 1);
                }

                // Giant furry Wolf paws clamping tightly over his mouth when holding!
                if (clamping) {
                    uint16_t pawCol = rgb565BE(106, 108, 128);
                    gfx.fillRoundedRect(wx - 34, 38, 32, 22, pawCol);
                    gfx.fillRoundedRect(wx + 2,  38, 32, 22, pawCol);
                    gfx.drawRect(wx - 34, 38, 32, 22, C_OUTLINE);
                    gfx.drawRect(wx + 2,  38, 32, 22, C_OUTLINE);
                    gfx.drawHLine(wx - 32, 46, 28, C_OUTLINE);
                    gfx.drawHLine(wx + 4,  46, 28, C_OUTLINE);
                }

                if (inSurge && _outcome == Outcome::PENDING) {
                    bool blink = (((int)(_mgTime * 18.0f)) & 1) == 0;
                    if (!clamping) {
                        gfx.drawTextOutlinedCentered(44, 20, "OH NO..", C_GOLD, C_OUTLINE, 1);
                        gfx.drawTextOutlinedCentered(44, 32, "BURP!!", blink ? C_EMERALD : C_RED_BRIGHT, C_OUTLINE, 2);
                        gfx.drawTextOutlinedCentered(224, 34, "HOLD!!", C_WHITE, C_CRIMSON, 1);
                    } else {
                        gfx.drawTextOutlinedCentered(44, 22, "MMMPH!", C_EMERALD, C_OUTLINE, 1);
                        MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, _m.valueA, C_EMERALD);
                    }
                }

                if (_outcome == Outcome::WON) {
                    int py = 40 - (int)(_outcomeTime * 28.0f);
                    gfx.fillCircle(wx + 12, py, 4, C_PINK);
                    gfx.drawTextOutlined(wx + 20, py - 6, "..hic!", C_CREAM, C_OUTLINE, 1);
                    drawComicStar(gfx, wx - 42, 24, 5, C_GOLD);
                    drawComicStar(gfx, wx + 42, 24, 5, C_EMERALD);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 194. MG_Z_WAKE_GRANDMA — SNOOZING GRANDMA + TWIN-BELL ALARM CLOCK!
        // -----------------------------------------------------------------
        case MG_Z_WAKE_GRANDMA: {
            // Cozy morning cottage bedroom backdrop!
            gfx.fillGradientV(0, 88, 228, 186, 138, 178, 128, 86);
            for (int x = 0; x < CANVAS_W; x += 20) {
                gfx.drawVLine(x, 0, 88, rgb565BE(204, 162, 114));
            }
            // Morning sun window
            gfx.fillRect(102, 8, 56, 36, C_SKY);
            gfx.fillCircle(142, 18, 8, C_GOLD);
            gfx.drawRect(102, 8, 56, 36, C_WOOD_DARK);
            gfx.drawVLine(130, 8, 36, C_WOOD_DARK);
            gfx.drawHLine(102, 26, 56, C_WOOD_DARK);
            // Wooden bedroom floor
            gfx.fillRect(0, 88, CANVAS_W, 18, C_WOOD_DARK);
            gfx.drawHLine(0, 88, CANVAS_W, C_AMBER);

            // Wooden bedframe + headboard on left (x=10..146)
            gfx.fillRoundedRect(10, 44, 12, 56, C_WOOD);
            gfx.drawRect(10, 44, 12, 56, C_OUTLINE);
            gfx.fillRoundedRect(136, 62, 10, 38, C_WOOD);
            gfx.drawRect(136, 62, 10, 38, C_OUTLINE);
            // Puffy white pillow
            gfx.fillRoundedRect(22, 60, 34, 18, C_WHITE);
            gfx.drawRect(22, 60, 34, 18, C_OUTLINE);

            // Grandma!
            uint16_t skinCol = rgb565BE(255, 214, 184);
            if (_outcome == Outcome::WON) {
                // POPPED BOLT-UPRIGHT AWAKE!!
                int popY = (int)(fabsf(sinf(_outcomeTime * 14.0f)) * 8.0f);
                int gx = 54, gy = 54 - popY;
                gfx.fillCircle(gx, gy - 8, 13, C_WHITE); // fluffy white lace nightcap
                gfx.drawCircle(gx, gy - 8, 13, C_OUTLINE);
                gfx.fillCircle(gx, gy, 11, skinCol);
                gfx.drawCircle(gx, gy, 11, C_OUTLINE);
                // Big wide-awake sparkling eyes + spectacles!
                gfx.fillCircle(gx - 4, gy - 1, 3, C_WHITE);
                gfx.fillCircle(gx + 4, gy - 1, 3, C_WHITE);
                gfx.putPixel(gx - 4, gy - 1, C_BLACK);
                gfx.putPixel(gx + 4, gy - 1, C_BLACK);
                gfx.drawCircle(gx - 4, gy - 1, 3, C_GOLD);
                gfx.drawCircle(gx + 4, gy - 1, 3, C_GOLD);
                // Surprised happy smile + raised arms!
                gfx.drawLine(gx - 10, gy + 9, gx - 20, gy - 1, C_WHITE, 3);
                gfx.drawLine(gx + 10, gy + 9, gx + 20, gy - 1, C_WHITE, 3);
                gfx.fillCircle(gx, gy + 5, 3, C_CRIMSON);
                drawComicStar(gfx, gx - 18, gy - 14, 5, C_GOLD);
                drawComicStar(gfx, gx + 18, gy - 14, 5, C_WHITE);
            } else {
                // Snoozing peacefully on pillow (twitching as clock loudness climbs!)
                int tw = (_m.actionTimer > 0.0f) ? (((int)(_mgTime * 60.0f) & 1) ? 2 : -2) : 0;
                int gx = 40 + tw, gy = 65;
                gfx.fillCircle(gx - 6, gy - 4, 11, C_WHITE); // nightcap
                gfx.drawCircle(gx - 6, gy - 4, 11, C_OUTLINE);
                gfx.fillCircle(gx + 4, gy, 10, skinCol);
                gfx.drawCircle(gx + 4, gy, 10, C_OUTLINE);
                // Closed peaceful sleeping eyes (- -)
                gfx.drawHLine(gx + 1, gy - 1, 4, C_OUTLINE);
                gfx.drawHLine(gx + 7, gy - 1, 4, C_OUTLINE);
                // Cozy breathing mouth
                gfx.fillCircle(gx + 5, gy + 5, (_m.valueA > 0.6f) ? 3 : 2, C_PINK);

                // Floating "ZZZ" drifting up (shaking when clock rings!)
                for (int i = 0; i < 3; ++i) {
                    float f = fmodf(_mgTime * 0.9f + (float)i * 0.33f, 1.0f);
                    int zx = 48 + (int)(f * 26.0f) + tw;
                    int zy = 54 - (int)(f * 36.0f);
                    gfx.drawTextOutlined(zx, zy, "Z", C_CYAN, C_OUTLINE, (i == 2) ? 2 : 1);
                }
            }

            // Colorful patchwork quilt covering bed (x=50..138, y=64..92)!
            gfx.fillRoundedRect(46, 66, 92, 26, C_CRIMSON);
            for (int row = 0; row < 2; ++row) {
                for (int col = 0; col < 5; ++col) {
                    uint16_t patch = ((row + col) % 3 == 0) ? C_CRIMSON
                                   : (((row + col) % 3 == 1) ? C_GOLD : C_TEAL);
                    gfx.fillRect(49 + col * 17, 69 + row * 10, 15, 9, patch);
                }
            }
            gfx.drawRect(46, 66, 92, 26, C_OUTLINE);
            // Bed wooden base rail
            gfx.fillRect(14, 90, 130, 8, C_WOOD);
            gfx.drawRect(14, 90, 130, 8, C_OUTLINE);

            // Nightstand on right (x=168..236, y=72..102)
            gfx.fillRoundedRect(168, 74, 68, 28, C_WOOD);
            gfx.drawRect(168, 74, 68, 28, C_OUTLINE);
            gfx.fillCircle(202, 86, 3, C_GOLD); // drawer pull

            // GIANT BRASS TWIN-BELL ALARM CLOCK!
            bool ringing = (_m.actionTimer > 0.0f) || (_outcome == Outcome::WON);
            int leapY = ringing ? (4 + (((int)(_globalTime * 48.0f)) & 1) * 5) : 0;
            int tiltX = ringing ? ((((int)(_globalTime * 58.0f)) & 1) ? 4 : -4) : 0;
            int cx = 202 + tiltX;
            int cy = 54 - leapY;

            // Giant concentric sound-wave arcs blasting toward Grandma when mashed!
            if (ringing) {
                int wOff = ((int)(_globalTime * 36.0f)) % 12;
                gfx.drawCircle(cx, cy, 28 + wOff, C_GOLD);
                gfx.drawCircle(cx, cy, 38 + wOff, C_RED_BRIGHT);
                gfx.drawTextOutlinedCentered(cx - 42, cy - 26, (_m.count & 1) ? "RING!!" : "BRRING!",
                                             C_GOLD, C_CRIMSON, 1);
            }

            // Clock little brass feet
            gfx.fillCircle(cx - 13, cy + 19, 4, C_AMBER);
            gfx.fillCircle(cx + 13, cy + 19, 4, C_AMBER);
            // Twin brass dome bells on top!
            gfx.fillCircle(cx - 15, cy - 18, 9, C_GOLD);
            gfx.drawCircle(cx - 15, cy - 18, 9, C_OUTLINE);
            gfx.fillCircle(cx + 15, cy - 18, 9, C_GOLD);
            gfx.drawCircle(cx + 15, cy - 18, 9, C_OUTLINE);
            gfx.fillCircle(cx - 17, cy - 20, 2, C_WHITE);
            gfx.fillCircle(cx + 13, cy - 20, 2, C_WHITE);
            // Clattering central brass hammer!
            int hamX = ringing ? ((((int)(_globalTime * 64.0f)) & 1) ? -7 : 7) : 0;
            gfx.drawLine(cx, cy - 16, cx + hamX, cy - 25, C_STONE, 2);
            gfx.fillCircle(cx + hamX, cy - 25, 3, C_RED_BRIGHT);

            // Round brass bezel & cream clock face
            gfx.fillCircle(cx, cy, 20, C_GOLD);
            gfx.drawCircle(cx, cy, 20, C_OUTLINE);
            gfx.fillCircle(cx, cy, 16, C_CREAM);
            gfx.drawCircle(cx, cy, 16, C_WOOD_DARK);
            // Clock ticks + hands
            gfx.drawVLine(cx, cy - 14, 3, C_BLACK);
            gfx.drawVLine(cx, cy + 12, 3, C_BLACK);
            gfx.drawHLine(cx - 14, cy, 3, C_BLACK);
            gfx.drawHLine(cx + 12, cy, 3, C_BLACK);
            float hAng = _mgTime * (ringing ? 18.0f : 2.0f);
            gfx.drawLine(cx, cy, cx + (int)(cosf(hAng) * 11.0f), cy + (int)(sinf(hAng) * 11.0f), C_CRIMSON, 2);
            gfx.drawLine(cx, cy, cx, cy - 9, C_BLACK, 2);
            gfx.fillCircle(cx, cy, 2, C_OUTLINE);

            // Crisp top-right wakefulness meter
            MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, _m.valueA, (_m.valueA > 0.72f) ? C_EMERALD : C_GOLD);
            break;
        }

        // -----------------------------------------------------------------
        // 195. MG_Z_TOAST_BUTTER — GIANT GOLDEN TOAST + BUTTER KNIFE!
        // -----------------------------------------------------------------
        case MG_Z_TOAST_BUTTER: {
            MgScenes::drawBg(gfx, BG_KITCHEN_COZY, _mgTime);

            // White ceramic breakfast plate beneath toast!
            gfx.fillRoundedRect(34, 16, 200, 86, C_WHITE);
            gfx.drawRect(34, 16, 200, 86, C_STONE);
            gfx.drawRect(40, 21, 188, 76, rgb565BE(214, 224, 238));

            // Messy yellow tablecloth smears if player held off-toast!
            if (_m.flagB) {
                gfx.fillCircle(24, 76, 8, C_GOLD);
                gfx.fillCircle(244, 76, 8, C_GOLD);
                if (_outcome == Outcome::PENDING && _m.flagA && (_m.px < 48.0f || _m.px > 220.0f)) {
                    int warnX = (int)clampf(_m.px, 36.0f, 232.0f);
                    gfx.drawTextOutlinedCentered(warnX, 24, "OFF TOAST!", C_RED_BRIGHT, C_OUTLINE, 1);
                }
            }

            // Giant golden slice of toast (x=56..212, y=24..96)!
            uint16_t crustCol = rgb565BE(152, 84, 34);
            uint16_t crumbCol = rgb565BE(242, 206, 138);
            uint16_t crumbHi  = rgb565BE(252, 226, 172);
            // Arched puff top crust shoulders
            gfx.fillCircle(86,  38, 22, crustCol);
            gfx.fillCircle(182, 38, 22, crustCol);
            gfx.fillRoundedRect(56, 24, 156, 72, crustCol);
            gfx.drawRect(56, 24, 156, 72, C_OUTLINE);

            // Warm toasted crumb interior (exact x=62..206 -> 16 strips of 9px!)
            gfx.fillRoundedRect(62, 30, 144, 60, crumbCol);
            gfx.fillRect(64, 32, 140, 8, crumbHi);
            // Cute subtle toast crumb pores
            for (int i = 0; i < 10; ++i) {
                int px = 72 + (i * 13) % 124;
                int py = 40 + (i * 19) % 44;
                gfx.fillRect(px, py, 3, 2, rgb565BE(216, 172, 102));
            }

            // Render each buttered strip (16 columns across x=62..206, 9px wide)!
            for (int i = 0; i < 16; ++i) {
                if ((_m.step & (1 << i)) == 0) continue;
                int bx = 62 + i * 9;
                int bTop = 32 + ((i * 3) & 3);
                int bH   = 54 - ((i * 5) & 3);
                gfx.fillRoundedRect(bx, bTop, 9, bH, C_GOLD);
                gfx.fillRect(bx + 2, bTop + 4, 4, bH - 12, C_CREAM);
                gfx.drawHLine(bx + 1, bTop + bH - 1, 7, C_AMBER);
            }

            // Gleaming silver butter knife gliding left-right!
            int kx = (int)_m.px;
            bool pressing = _m.flagA && (_outcome == Outcome::PENDING);
            int ky = pressing ? 58 : 42;
            // Shadow on toast
            gfx.fillEllipseShadow(kx, 74, 10, 4);
            // Blade pointing down-left onto toast!
            gfx.fillRoundedRect(kx - 7, ky - 14, 14, 30, C_STONE);
            gfx.fillRect(kx - 4, ky - 12, 6, 26, C_WHITE);
            gfx.drawRect(kx - 7, ky - 14, 14, 30, C_OUTLINE);
            // Rich melting pat of yellow butter on blade tip!
            gfx.fillRoundedRect(kx - 6, ky + 8, 12, 9, C_GOLD);
            gfx.fillRect(kx - 4, ky + 9, 5, 4, C_CREAM);
            gfx.drawRect(kx - 6, ky + 8, 12, 9, C_OUTLINE);
            // Wooden knife handle extending up!
            gfx.fillRoundedRect(kx - 5, ky - 34, 10, 22, C_WOOD);
            gfx.drawRect(kx - 5, ky - 34, 10, 22, C_OUTLINE);
            gfx.fillCircle(kx, ky - 26, 2, C_GOLD);
            gfx.fillCircle(kx, ky - 18, 2, C_GOLD);

            if (_outcome == Outcome::WON) {
                drawComicStar(gfx, 86,  48, 6, C_WHITE);
                drawComicStar(gfx, 134, 60, 7, C_GOLD);
                drawComicStar(gfx, 182, 48, 6, C_WHITE);
            }

            // Crisp coverage meter with 75% target notch + percentage label!
            int pct = (_m.count * 100) / 16;
            char pctBuf[12];
            snprintf(pctBuf, sizeof(pctBuf), "%d%%", pct);
            gfx.drawTextOutlined(146, 4, pctBuf, (pct >= 75) ? C_EMERALD : C_GOLD, C_OUTLINE, 1);
            MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, _m.valueA, (pct >= 75) ? C_EMERALD : C_GOLD);
            // 75% goal tick line right across the meter
            gfx.drawVLine(178 + (int)(74.0f * 0.75f), 3, 11, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 196. MG_Z_STAMP_SEAL — ROYAL WAX ENVELOPE + RED'S BRASS STAMP!
        // -----------------------------------------------------------------
        case MG_Z_STAMP_SEAL: {
            // Royal oak writing desk with crimson velvet blotter!
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);
            gfx.fillRoundedRect(14, 14, CANVAS_W - 28, 86, rgb565BE(78, 16, 30));
            gfx.drawRect(14, 14, CANVAS_W - 28, 86, C_GOLD);
            gfx.drawRect(17, 17, CANVAS_W - 34, 80, C_AMBER);

            int envX = (int)_m.ex[0];
            int envY = 74;
            bool aligned = (fabsf(_m.ex[0] - (float)CANVAS_CX) <= _m.valueC) && (_outcome == Outcome::PENDING);

            // Sliding Royal Parchment Envelope (88x46)!
            gfx.fillEllipseShadow(envX, envY + 23, 44, 5);
            gfx.fillRoundedRect(envX - 44, envY - 22, 88, 44, C_CREAM);
            gfx.drawRect(envX - 44, envY - 22, 88, 44, C_OUTLINE);
            // Decorative gold filigree corners
            gfx.drawRect(envX - 41, envY - 19, 82, 38, C_AMBER);
            // Triangular envelope flap meeting at (envX, envY + 2)
            gfx.drawLine(envX - 43, envY - 21, envX, envY + 2, C_WOOD, 2);
            gfx.drawLine(envX + 43, envY - 21, envX, envY + 2, C_WOOD, 2);
            gfx.drawLine(envX - 43, envY + 21, envX - 14, envY - 5, rgb565BE(214, 194, 158), 1);
            gfx.drawLine(envX + 43, envY + 21, envX + 14, envY - 5, rgb565BE(214, 194, 158), 1);

            // Molten crimson sealing wax puddle waiting right on the flap tip!
            if (_outcome == Outcome::WON) {
                // Crisp embossed Royal Crest Seal + radiant golden starburst!
                drawComicBurst(gfx, envX, envY, 22, 13, C_GOLD, C_CRIMSON, _outcomeTime * 4.0f);
                gfx.fillCircle(envX, envY, 11, C_CRIMSON);
                gfx.drawCircle(envX, envY, 11, C_OUTLINE);
                gfx.drawCircle(envX, envY, 9,  C_GOLD);
                gfx.drawTextOutlinedCentered(envX, envY - 3, "R", C_GOLD, C_OUTLINE, 1);
            } else {
                // Glossy molten wax pool target!
                int wR = aligned ? 11 : 9;
                gfx.fillCircle(envX, envY, wR, C_RED_BRIGHT);
                gfx.drawCircle(envX, envY, wR, C_OUTLINE);
                gfx.fillCircle(envX - 3, envY - 3, 2, C_PINK);
                if (aligned) {
                    gfx.drawRingThick(envX, envY, 15, 2, C_EMERALD);
                }
            }

            // Alignment guide crosshair directly beneath stamp!
            if (_outcome == Outcome::PENDING && _m.step == 0) {
                gfx.drawDottedLine(CANVAS_CX, (int)_m.py + 14, CANVAS_CX, envY - 12,
                                   aligned ? C_EMERALD : C_GOLD, 4);
            }

            // Crooked wax splat on desk if missed!
            if (_outcome == Outcome::LOST && _m.step == 1) {
                gfx.fillCircle(CANVAS_CX, envY, 10, C_CRIMSON);
                gfx.fillCircle(CANVAS_CX - 10, envY + 4, 5, C_RED_BRIGHT);
                gfx.fillCircle(CANVAS_CX + 11, envY - 3, 4, C_RED_BRIGHT);
                drawComicBurst(gfx, CANVAS_CX, envY, 15, 6, C_AMBER, C_CRIMSON, _outcomeTime * 6.0f);
            }

            // Red's Giant Turned-Wood & Brass Royal Crest Stamp!
            int sy = (int)_m.py;
            if (_outcome == Outcome::WON) {
                // Lifts cleanly off the fresh wax seal so you admire your royal crest!
                sy = 56 - (int)(clampf(_outcomeTime * 95.0f, 0.0f, 34.0f));
            }
            // Lacquered crimson knob handle
            gfx.fillCircle(CANVAS_CX, sy - 16, 11, C_CRIMSON);
            gfx.fillCircle(CANVAS_CX - 3, sy - 19, 3, C_PINK);
            gfx.drawCircle(CANVAS_CX, sy - 16, 11, C_OUTLINE);
            // Brass neck
            gfx.fillRect(CANVAS_CX - 6, sy - 7, 12, 12, C_AMBER);
            gfx.drawRect(CANVAS_CX - 6, sy - 7, 12, 12, C_OUTLINE);
            // Wide shiny brass stamp base
            gfx.fillRoundedRect(CANVAS_CX - 18, sy + 4, 36, 11, C_GOLD);
            gfx.fillRect(CANVAS_CX - 15, sy + 6, 30, 3, C_CREAM);
            gfx.drawRect(CANVAS_CX - 18, sy + 4, 36, 11, C_OUTLINE);
            break;
        }

        // -----------------------------------------------------------------
        // 197. MG_Z_PENCIL_SHARP — GIANT YELLOW PENCIL + HAND-CRANK SHARPENER!
        // -----------------------------------------------------------------
        case MG_Z_PENCIL_SHARP: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            int wobY = (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING)
                       ? (((_m.count & 1) ? -2 : 2)) : 0;
            int py = 54 + wobY;

            // Desk surface at bottom with growing pile of curly pencil shavings!
            gfx.fillRect(0, 90, CANVAS_W, 16, C_WOOD);
            gfx.drawHLine(0, 90, CANVAS_W, C_AMBER);
            int pileR = 4 + (int)(_m.valueA * 22.0f);
            if (_m.valueA > 0.05f) {
                gfx.fillCircle(164, 92, pileR, C_CREAM);
                gfx.fillCircle(152, 94, pileR * 2 / 3, C_GOLD);
                gfx.fillCircle(178, 94, pileR * 2 / 3, C_AMBER);
                gfx.drawCircle(164, 92, pileR, C_WOOD_DARK);
            }

            // Giant #2 Yellow Pencil extending left -> right into the sharpener!
            int pullOut = (_outcome == Outcome::WON) ? (int)(clampf(_outcomeTime * 135.0f, 0.0f, 54.0f)) : 0;
            int penX0 = 16 - pullOut;
            int penEnd = 148 - pullOut;

            // Pink rubber eraser + silver crimp ferrule
            gfx.fillRoundedRect(penX0, py - 11, 18, 22, C_PINK);
            gfx.drawRect(penX0, py - 11, 18, 22, C_OUTLINE);
            gfx.fillRect(penX0 + 16, py - 11, 12, 22, C_STONE);
            gfx.fillRect(penX0 + 18, py - 9,  8,  5,  C_WHITE);
            gfx.drawRect(penX0 + 16, py - 11, 12, 22, C_OUTLINE);
            // Yellow hexagonal shaft (3 faceted bands)
            int shaftW = penEnd - (penX0 + 28);
            gfx.fillRect(penX0 + 28, py - 11, shaftW, 7, C_GOLD);
            gfx.fillRect(penX0 + 28, py - 4,  shaftW, 8, C_AMBER);
            gfx.fillRect(penX0 + 28, py + 4,  shaftW, 7, rgb565BE(218, 134, 18));
            gfx.drawRect(penX0 + 28, py - 11, shaftW, 22, C_OUTLINE);
            gfx.drawText(penX0 + 44, py - 3, "NO.2", C_OUTLINE, 1, false);

            // Vintage Teal Hand-Crank Desk Sharpener housing (x=136..226, y=22..88)!
            uint16_t sharpDk  = rgb565BE(20, 96, 108);
            uint16_t sharpMid = C_TEAL;
            gfx.fillRoundedRect(136, 22, 86, 64, sharpMid);
            gfx.fillRect(140, 24, 78, 8, C_CYAN);
            gfx.fillRect(140, 76, 78, 8, sharpDk);
            gfx.drawRect(136, 22, 86, 64, C_OUTLINE);
            // Chrome pencil entry chuck on left face
            gfx.fillRoundedRect(128, py - 14, 12, 28, C_STONE);
            gfx.drawRect(128, py - 14, 12, 28, C_OUTLINE);

            // Cutaway transparent grinder window showing pencil tip sharpening live!!
            gfx.fillRoundedRect(144, 34, 56, 38, rgb565BE(26, 22, 36));
            gfx.drawRect(144, 34, 56, 38, C_CREAM);

            // Exposed sharpening wood cone + graphite tip inside the window (or pulled out on WIN)!
            int tipBaseX = (_outcome == Outcome::WON) ? penEnd : 146;
            int coneLen  = 10 + (int)(_m.valueA * 32.0f);
            int halfH    = 11;
            int bluntH   = (int)((1.0f - _m.valueA) * 7.0f); // 7px stubby flat -> 0px razor sharp!
            uint16_t cedarCol = rgb565BE(238, 198, 146);

            gfx.fillTriangle(tipBaseX, py - halfH, tipBaseX, py + halfH, tipBaseX + coneLen, py, cedarCol);
            if (bluntH > 1) {
                // Blunt stubby flat tip cap!
                gfx.fillRect(tipBaseX + coneLen - 8, py - bluntH, 8, bluntH * 2, cedarCol);
                gfx.fillRect(tipBaseX + coneLen - 3, py - bluntH + 1, 4, bluntH * 2 - 2, C_STONE_DK);
            } else {
                // Razor-sharp gleaming graphite needle tip!
                int leadStart = tipBaseX + coneLen - 12;
                gfx.fillTriangle(leadStart, py - 3, leadStart, py + 3, tipBaseX + coneLen + 3, py, C_BLACK);
                gfx.drawLine(leadStart, py - 2, tipBaseX + coneLen + 2, py, C_WHITE, 1);
            }

            // Rotating chrome hand-crank arm + red handle knob on right side!
            int hubX = 224, hubY = 54;
            int knobX = hubX + (int)(cosf(_m.valueD) * 24.0f);
            int knobY = hubY + (int)(sinf(_m.valueD) * 24.0f);
            gfx.fillCircle(hubX, hubY, 7, C_STONE);
            gfx.drawCircle(hubX, hubY, 7, C_OUTLINE);
            // Circular crank motion swoosh when mashing!
            if (_m.actionTimer > 0.0f && _outcome == Outcome::PENDING) {
                gfx.drawCircle(hubX, hubY, 24, C_GOLD);
                gfx.drawTextOutlined(146, 14, "GRIND!", C_GOLD, C_OUTLINE, 1);
            }
            gfx.drawLine(hubX, hubY, knobX, knobY, C_OUTLINE, 5);
            gfx.drawLine(hubX, hubY, knobX, knobY, C_WHITE, 3);
            gfx.fillCircle(knobX, knobY, 7, C_CRIMSON);
            gfx.fillCircle(knobX - 2, knobY - 2, 2, C_PINK);
            gfx.drawCircle(knobX, knobY, 7, C_OUTLINE);

            if (_outcome == Outcome::WON) {
                int tipX = tipBaseX + coneLen + 3;
                drawComicStar(gfx, tipX, py, 8, C_WHITE);
                drawComicStar(gfx, tipX - 10, py - 14, 5, C_GOLD);
                drawComicStar(gfx, tipX + 8,  py + 12, 5, C_CYAN);
            }

            // Crisp top-right sharpness meter
            MgScenes::drawMeterBar(gfx, 178, 4, 74, 9, _m.valueA, (_m.valueA > 0.72f) ? C_EMERALD : C_GOLD);
            break;
        }

        // -----------------------------------------------------------------
        // 198. MG_Z_SHOELACE_TIE — GIANT CLOSE-UP RED BOOT + SWINGING LACES!
        // -----------------------------------------------------------------
        case MG_Z_SHOELACE_TIE: {
            MgScenes::drawBg(gfx, BG_COMIC_CLOSEUP, _mgTime);

            // Cobblestone floor strip (y=92..106)
            gfx.fillRect(0, 92, CANVAS_W, 14, C_STONE_DK);
            gfx.drawHLine(0, 92, CANVAS_W, C_STONE);
            for (int x = 10; x < CANVAS_W; x += 26) {
                gfx.drawRect(x, 95, 22, 8, C_STONE);
            }

            // Giant Close-Up Red Riding Hood Leather Boot centered!
            int bootHop = (_outcome == Outcome::WON) ? (int)(fabsf(sinf(_outcomeTime * 14.0f)) * 7.0f) : 0;
            int by = 92 - bootHop;

            // Thick stitched dark-brown boot sole
            gfx.fillRoundedRect(48, by - 12, 172, 14, C_WOOD_DARK);
            gfx.drawRect(48, by - 12, 172, 14, C_OUTLINE);
            for (int x = 56; x < 212; x += 12) {
                gfx.drawHLine(x, by - 9, 6, C_GOLD); // gold welt stitching!
            }

            // Rich crimson leather boot body + glossy toe dome
            gfx.fillRoundedRect(54, by - 58, 160, 48, C_CRIMSON);
            gfx.fillRoundedRect(60, by - 56, 40, 12, C_RED_BRIGHT);
            gfx.fillRoundedRect(168, by - 56, 40, 12, C_RED_BRIGHT);
            gfx.drawRect(54, by - 58, 160, 48, C_OUTLINE);

            // Central dark crimson boot tongue (x=104..164)
            gfx.fillRoundedRect(104, by - 64, 60, 52, rgb565BE(132, 18, 36));
            gfx.drawRect(104, by - 64, 60, 52, C_OUTLINE);

            // 3 Pairs of shiny brass eyelets + crisp lower criss-cross white laces!
            for (int row = 0; row < 3; ++row) {
                int ey = by - 22 - row * 12;
                gfx.fillCircle(102, ey, 3, C_GOLD);
                gfx.fillCircle(166, ey, 3, C_GOLD);
                gfx.drawCircle(102, ey, 3, C_OUTLINE);
                gfx.drawCircle(166, ey, 3, C_OUTLINE);
                if (row < 2) {
                    int ny = ey - 12;
                    gfx.drawLine(104, ey, 164, ny, C_OUTLINE, 4);
                    gfx.drawLine(164, ey, 104, ny, C_OUTLINE, 4);
                    gfx.drawLine(104, ey, 164, ny, C_CREAM, 2);
                    gfx.drawLine(164, ey, 104, ny, C_WHITE, 2);
                }
            }

            int knotY = by - 50;
            float spread = sinf(_m.valueA) * 56.0f;
            bool aligned = (fabsf(spread) <= _m.valueC) && (_outcome == Outcome::PENDING);

            if (_outcome == Outcome::WON) {
                // CRISP SYMMETRICAL CARTOON BOW TIED DEAD-CENTER!!
                // Left & right puffy bunny-ear bow loops
                gfx.fillCircle(CANVAS_CX - 20, knotY - 6, 12, C_CREAM);
                gfx.fillCircle(CANVAS_CX + 20, knotY - 6, 12, C_CREAM);
                gfx.drawCircle(CANVAS_CX - 20, knotY - 6, 12, C_OUTLINE);
                gfx.drawCircle(CANVAS_CX + 20, knotY - 6, 12, C_OUTLINE);
                gfx.fillCircle(CANVAS_CX - 20, knotY - 6, 5, rgb565BE(132, 18, 36));
                gfx.fillCircle(CANVAS_CX + 20, knotY - 6, 5, rgb565BE(132, 18, 36));
                // Dangling ribbon tails with red aglets
                gfx.drawLine(CANVAS_CX - 4, knotY + 2, CANVAS_CX - 22, knotY + 18, C_WHITE, 3);
                gfx.drawLine(CANVAS_CX + 4, knotY + 2, CANVAS_CX + 22, knotY + 18, C_WHITE, 3);
                gfx.fillCircle(CANVAS_CX - 22, knotY + 18, 3, C_GOLD);
                gfx.fillCircle(CANVAS_CX + 22, knotY + 18, 3, C_GOLD);
                // Crisp center bow knot!
                gfx.fillCircle(CANVAS_CX, knotY, 7, C_WHITE);
                gfx.drawCircle(CANVAS_CX, knotY, 7, C_OUTLINE);
                drawComicStar(gfx, CANVAS_CX - 34, knotY - 14, 5, C_GOLD);
                drawComicStar(gfx, CANVAS_CX + 34, knotY - 14, 5, C_WHITE);
                drawComicStar(gfx, CANVAS_CX,      knotY - 22, 6, C_GOLD);
            } else if (_outcome == Outcome::LOST && _m.flagA) {
                // Hilarious snarled tangled rat's-nest knot!
                for (int i = 0; i < 7; ++i) {
                    float a = (float)i * 0.9f;
                    int x1 = CANVAS_CX + (int)(cosf(a) * 18.0f);
                    int y1 = knotY     + (int)(sinf(a) * 12.0f);
                    int x2 = CANVAS_CX + (int)(cosf(a + 2.3f) * 20.0f);
                    int y2 = knotY     + (int)(sinf(a + 2.3f) * 14.0f);
                    gfx.drawLine(x1, y1, x2, y2, (i & 1) ? C_CREAM : C_WHITE, 3);
                }
                gfx.drawCircle(CANVAS_CX, knotY, 10, C_OUTLINE);
                gfx.drawTextOutlinedCentered(CANVAS_CX, knotY - 24, "SNARL!!", C_RED_BRIGHT, C_OUTLINE, 1);
            } else {
                // Target center alignment bullseye ring!
                gfx.drawCircle(CANVAS_CX, knotY - 4, 14, aligned ? C_EMERALD : C_GOLD);
                if (aligned) {
                    gfx.drawRingThick(CANVAS_CX, knotY - 4, 16, 2, C_EMERALD);
                    gfx.drawTextOutlinedCentered(CANVAS_CX, knotY - 30, "TIE!!", C_EMERALD, C_OUTLINE, 1);
                }

                // Two bouncing untied lace loops swinging symmetrically!
                int lx = CANVAS_CX - (int)spread;
                int rx = CANVAS_CX + (int)spread;
                int arcLift = (int)(fabsf(cosf(_m.valueA)) * 10.0f);
                int ly = knotY - 4 - arcLift;

                // Strings from top eyelets out to swinging loops
                gfx.drawLine(104, knotY + 4, lx, ly, C_OUTLINE, 4);
                gfx.drawLine(164, knotY + 4, rx, ly, C_OUTLINE, 4);
                gfx.drawLine(104, knotY + 4, lx, ly, C_CREAM, 2);
                gfx.drawLine(164, knotY + 4, rx, ly, C_WHITE, 2);

                // Swinging bunny-ear loops!
                uint16_t loopCol = aligned ? C_EMERALD : C_WHITE;
                gfx.drawRingThick(lx, ly, 9, 3, C_OUTLINE);
                gfx.drawRingThick(lx, ly, 8, 2, loopCol);
                gfx.drawRingThick(rx, ly, 9, 3, C_OUTLINE);
                gfx.drawRingThick(rx, ly, 8, 2, loopCol);
                // Shiny golden aglet tips!
                gfx.fillCircle(lx - 7, ly + 8, 3, C_GOLD);
                gfx.fillCircle(rx + 7, ly + 8, 3, C_GOLD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 199. MG_Z_WAIT_SMILE — VINTAGE CAMERA VIEWFINDER (3.. 2.. CHEESE!)
        // -----------------------------------------------------------------
        case MG_Z_WAIT_SMILE: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Posing Red (left) & Wolf (right) arm-in-arm in the sunny meadow!
            int rx = 98, wx = 170;
            int groundY = 92;
            gfx.fillEllipseShadow(rx, groundY, 16, 4);
            gfx.fillEllipseShadow(wx, groundY, 20, 4);

            if (_outcome == Outcome::WON) {
                // WINNING GRIN PHOTO!! Both beaming & hopping happily!
                int hop = (int)(fabsf(sinf(_outcomeTime * 12.0f)) * 7.0f);
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  ANIM_SPECIAL, _globalTime * 1.8f);
                uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE,    _globalTime * 1.8f);
                gfx.drawSpriteFeet(SPR_RED,  rFr, rx, groundY - hop, 2, false);
                gfx.drawSpriteFeet(SPR_WOLF, wFr, wx, groundY - hop, 2, true);
                // Gleaming toothy smile sparkles!
                drawComicStar(gfx, rx + 8, 56 - hop, 5, C_WHITE);
                drawComicStar(gfx, wx - 8, 52 - hop, 5, C_GOLD);
                drawMiniHeart(gfx, CANVAS_CX, 44 - hop, C_PINK);
            } else if (_outcome == Outcome::LOST) {
                // RUINED PHOTO!!
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  ANIM_HIT,  _outcomeTime, false);
                uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE, _outcomeTime * 0.5f);
                bool flipAway = !_m.flagA; // missed flash -> turned away!
                gfx.drawSpriteFeet(SPR_RED,  rFr, rx, groundY, 2, flipAway);
                gfx.drawSpriteFeet(SPR_WOLF, wFr, wx, groundY, 2, !flipAway);
                if (_m.flagA) {
                    // Hilarious big cartoon closed blink marks over eyes!
                    gfx.fillRect(rx - 9, 54, 18, 6, C_OUTLINE);
                    gfx.drawHLine(rx - 7, 57, 6, C_WHITE);
                    gfx.drawHLine(rx + 1, 57, 6, C_WHITE);
                    gfx.fillRect(wx - 11, 50, 22, 6, C_OUTLINE);
                    gfx.drawHLine(wx - 9, 53, 7, C_WHITE);
                    gfx.drawHLine(wx + 2, 53, 7, C_WHITE);
                }
            } else {
                // Waiting stiffly & nervously for the flash!
                int twitch = (_m.step == 2) ? ((((int)(_mgTime * 22.0f)) & 1) ? 1 : -1) : 0;
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  ANIM_IDLE, _mgTime * 0.8f);
                uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, ANIM_IDLE, _mgTime * 0.8f);
                gfx.drawSpriteFeet(SPR_RED,  rFr, rx + twitch, groundY, 2, false);
                gfx.drawSpriteFeet(SPR_WOLF, wFr, wx - twitch, groundY, 2, true);
                if (_m.step == 2) {
                    drawSweatDrop(gfx, rx - 18, 46);
                    drawSweatDrop(gfx, wx + 18, 44);
                }
            }

            // Instant Polaroid white photo border snapshot on WIN or LOSS!
            if (_outcome != Outcome::PENDING) {
                // Darken outer vignette and stamp crisp white Polaroid frame around Red & Wolf!
                gfx.fillRectBlend50(0, 0, 44, 106, C_BLACK);
                gfx.fillRectBlend50(224, 0, 44, 106, C_BLACK);
                gfx.drawRect(44, 6, 180, 96, C_WHITE);
                gfx.drawRect(45, 7, 178, 94, C_WHITE);
                gfx.drawRect(46, 8, 176, 92, C_WHITE);
                gfx.fillRect(44, 92, 180, 12, C_WHITE);
                gfx.drawRect(43, 5, 182, 99, C_OUTLINE);
                const char* cap = (_outcome == Outcome::WON) ? "BESTIES! <3"
                                : (_m.flagA ? "AWW.. BLINKED!" : "TOO SLOW!");
                gfx.drawTextCentered(CANVAS_CX, 95, cap,
                                     (_outcome == Outcome::WON) ? C_CRIMSON : C_STONE_DK, 1, false);
            } else {
                // Vintage 35mm Camera Viewfinder HUD overlay!
                gfx.fillRect(0, 0, 12, 106, C_BLACK);
                gfx.fillRect(CANVAS_W - 12, 0, 12, 106, C_BLACK);
                // Crisp white L-shaped corner brackets
                gfx.drawHLine(18, 10, 16, C_WHITE); gfx.drawVLine(18, 10, 14, C_WHITE);
                gfx.drawHLine(234, 10, 16, C_WHITE); gfx.drawVLine(249, 10, 14, C_WHITE);
                gfx.drawHLine(18, 96, 16, C_WHITE); gfx.drawVLine(18, 83, 14, C_WHITE);
                gfx.drawHLine(234, 96, 16, C_WHITE); gfx.drawVLine(249, 83, 14, C_WHITE);

                // Center auto-focus reticle!
                uint16_t retCol = (_m.step == 3) ? C_EMERALD : C_WHITE;
                gfx.drawRect(CANVAS_CX - 18, 44, 36, 22, retCol);
                gfx.drawHLine(CANVAS_CX - 4, 55, 9, retCol);
                gfx.drawVLine(CANVAS_CX, 51, 9, retCol);

                // Blinking REC dot & vintage camera exposure badge
                if ((((int)(_mgTime * 6.0f)) & 1) == 0) {
                    gfx.fillCircle(28, 18, 3, C_RED_BRIGHT);
                }
                gfx.drawText(35, 15, "ISO400", C_CREAM, 1, false);
                gfx.drawText(190, 86, "1/60 F2.8", C_CREAM, 1, false);

                // Dramatic countdown -> FLASH!! pop!
                if (_m.step == 0) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "3...", C_GOLD, C_OUTLINE, 2);
                } else if (_m.step == 1) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "2...", C_GOLD, C_OUTLINE, 2);
                } else if (_m.step == 2) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "CHEESE...", C_CREAM, C_OUTLINE, 2);
                } else {
                    // GIANT DAZZLING FLASH!! SIGN!
                    bool blink = (((int)(_mgTime * 24.0f)) & 1) == 0;
                    drawComicBurst(gfx, 226, 24, 22, 10, C_WHITE, C_GOLD, _mgTime * 8.0f);
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 8, "FLASH!!",
                                                 blink ? C_WHITE : C_GOLD, C_CRIMSON, 2);
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 26, "TAP NOW!!",
                                                 C_EMERALD, C_OUTLINE, 1);
                }
            }
            break;
        }

        default:
            break;
    }
}
