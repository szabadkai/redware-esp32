#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//  STAGE 13: BARD'S RHYTHM & SOUND (IDs 140..151 — 12 Microgames!)
// =========================================================================

static float musicAngleDiff(float a, float b) {
    float d = fmodf(a - b + 9.424778f, 6.283185f) - 3.141593f;
    return fabsf(d);
}

static void drawMusicNote(GfxCanvas& gfx, int x, int y, uint16_t col, bool doubleFlag = false) {
    gfx.fillCircle(x, y, 3, col);
    gfx.drawCircle(x, y, 3, C_OUTLINE);
    gfx.drawVLine(x + 3, y - 10, 10, col);
    gfx.drawVLine(x + 4, y - 10, 10, col);
    gfx.drawLine(x + 4, y - 10, x + 8, y - 7, col, 2);
    if (doubleFlag) {
        gfx.drawLine(x + 4, y - 6, x + 8, y - 3, col, 1);
    }
}

static void drawMarchDrum(GfxCanvas& gfx, int cx, int cy, int r, uint16_t rimCol, bool glowing) {
    if (glowing) gfx.fillCircleBlend50(cx, cy, r + 6, C_EMERALD);
    gfx.fillCircle(cx, cy, r, C_CREAM);
    gfx.drawRingThick(cx, cy, r, 2, rimCol);
    gfx.drawCircle(cx, cy, r + 1, C_OUTLINE);
    gfx.drawCircle(cx, cy, r - 3, C_AMBER);
    // Crossed drumsticks over drumhead
    gfx.drawLine(cx - r + 2, cy - r + 2, cx + r - 2, cy + r - 2, C_WOOD, 2);
    gfx.drawLine(cx + r - 2, cy - r + 2, cx - r + 2, cy + r - 2, C_WOOD, 2);
    gfx.fillCircle(cx - r + 2, cy - r + 2, 2, C_GOLD);
    gfx.fillCircle(cx + r - 2, cy - r + 2, 2, C_GOLD);
}

static void drawPondFrog(GfxCanvas& gfx, int cx, int cy, uint16_t bodyCol, uint16_t bellyCol,
                         bool puffing, bool wearingHood, bool goldGlow) {
    // Lily pad beneath frog
    gfx.fillCircle(cx, cy + 7, 17, rgb565BE(22, 118, 52));
    gfx.fillCircle(cx, cy + 6, 15, C_GRASS);
    gfx.fillTriangle(cx, cy + 6, cx + 15, cy + 2, cx + 15, cy + 10, rgb565BE(16, 86, 146));
    gfx.drawCircle(cx, cy + 6, 15, C_OUTLINE);

    if (goldGlow) {
        gfx.fillCircleBlend50(cx, cy - 4, 21, C_GOLD);
        gfx.drawRingThick(cx, cy - 4, 21, 2, C_GOLD);
    }

    int lift = puffing ? 3 : 0;
    int fy = cy - lift;

    // Frog hind legs
    gfx.fillCircle(cx - 10, fy + 2, 5, bodyCol);
    gfx.fillCircle(cx + 10, fy + 2, 5, bodyCol);
    // Plump body
    gfx.fillRoundedRect(cx - 12, fy - 9, 24, 15, bodyCol);
    gfx.drawRect(cx - 12, fy - 9, 24, 15, C_OUTLINE);
    // Singing vocal sac / belly
    if (puffing) {
        gfx.fillCircle(cx, fy + 1, 8, goldGlow ? C_GOLD : C_CREAM);
        gfx.drawCircle(cx, fy + 1, 8, C_OUTLINE);
    } else {
        gfx.fillRoundedRect(cx - 7, fy - 1, 14, 6, bellyCol);
    }
    // Bulging frog eyes
    gfx.fillCircle(cx - 6, fy - 11, 4, bodyCol);
    gfx.fillCircle(cx + 6, fy - 11, 4, bodyCol);
    gfx.fillCircle(cx - 6, fy - 11, 2, C_WHITE);
    gfx.fillCircle(cx + 6, fy - 11, 2, C_WHITE);
    gfx.putPixel(cx - 6, fy - 11, C_BLACK);
    gfx.putPixel(cx + 6, fy - 11, C_BLACK);
    // Wide smile / open singing mouth
    if (puffing) {
        gfx.fillRoundedRect(cx - 6, fy - 6, 12, 4, C_CRIMSON);
    } else {
        gfx.drawHLine(cx - 6, fy - 5, 12, C_OUTLINE);
    }
    // Red's frog wears a tiny red riding hood!
    if (wearingHood) {
        gfx.fillTriangle(cx - 12, fy - 8, cx, fy - 20, cx + 12, fy - 8, C_CRIMSON);
        gfx.drawLine(cx - 12, fy - 8, cx, fy - 20, C_RED_BRIGHT, 1);
        gfx.drawLine(cx + 12, fy - 8, cx, fy - 20, C_OUTLINE, 1);
        gfx.fillRect(cx - 10, fy - 9, 20, 2, C_GOLD);
    }
}

static void drawAlleyCat(GfxCanvas& gfx, int cx, int feetY, uint16_t furCol, bool hissed, float t) {
    int sway = (int)(sinf(t * 5.0f + cx * 0.1f) * 3.0f);
    // Curved cat tail
    gfx.drawLine(cx + 8, feetY - 5, cx + 16 + sway, feetY - 14, furCol, 3);
    gfx.drawLine(cx + 16 + sway, feetY - 14, cx + 12 + sway, feetY - 22, furCol, 2);
    // Seated plump cat body
    int arch = hissed ? 5 : 0;
    gfx.fillRoundedRect(cx - 10, feetY - 20 - arch, 20, 20 + arch, furCol);
    gfx.drawRect(cx - 10, feetY - 20 - arch, 20, 20 + arch, C_OUTLINE);
    // Round head & pointed ears
    int hy = feetY - 25 - arch;
    gfx.fillTriangle(cx - 8, hy - 3, cx - 10, hy - 12, cx - 2, hy - 6, furCol);
    gfx.fillTriangle(cx + 8, hy - 3, cx + 10, hy - 12, cx + 2, hy - 6, furCol);
    gfx.fillCircle(cx, hy, 8, furCol);
    gfx.drawCircle(cx, hy, 8, C_OUTLINE);
    // Glowing moonlit eyes & whiskers
    uint16_t eyeCol = hissed ? C_RED_BRIGHT : C_GOLD;
    gfx.fillRect(cx - 4, hy - 2, 2, 2, eyeCol);
    gfx.fillRect(cx + 2, hy - 2, 2, 2, eyeCol);
    gfx.putPixel(cx, hy + 1, C_PINK);
    gfx.drawHLine(cx - 12, hy + 1, 5, C_STONE);
    gfx.drawHLine(cx + 7,  hy + 1, 5, C_STONE);
}

bool RedWareGame::initStageMusic() {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 140. MG_U_DRUM_MARCH
        // -----------------------------------------------------------------
        case MG_U_DRUM_MARCH: {
            _cmdText       = "DRUM BEAT!";
            _hintText      = "TAP 3 BEATS ON GOLD";
            _mgDuration    = 4.5f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 3;
            float baseSpd  = 96.0f + (_diffLevel - 1) * 11.0f;
            float gap      = baseSpd * (0.74f - (_diffLevel - 1) * 0.06f);
            float firstX   = (float)CANVAS_CX + baseSpd * 0.94f;
            for (int i = 0; i < 3; ++i) {
                _m.ex[i]     = firstX + (float)i * gap;
                _m.ey[i]     = 44.0f;
                _m.evx[i]    = -baseSpd * _speedMult;
                _m.eAlive[i] = true;
                _m.eType[i]  = (uint8_t)i;
            }
            _m.valueA      = 23.0f - (_diffLevel - 1) * 2.0f; // center hit tolerance
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            _m.timerB      = 0.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 141. MG_U_FLUTE_HOLD
        // -----------------------------------------------------------------
        case MG_U_FLUTE_HOLD: {
            _cmdText    = "PLAY FLUTE!";
            _hintText   = "HOLD RIBBON, LET GO!";
            _mgDuration = 4.6f / _speedMult;
            float baseSpd = 88.0f + (_diffLevel - 1) * 9.0f;
            float ribLen  = baseSpd * (1.28f + randf(0.0f, 0.30f) - (_diffLevel - 1) * 0.07f);
            _m.ex[0]    = 84.0f + baseSpd * 0.94f;          // ribbon head X
            _m.ex[1]    = _m.ex[0] + ribLen;                // ribbon tail X
            _m.valueA   = baseSpd * _speedMult;             // scroll px/s
            _m.valueB   = 22.0f - (_diffLevel - 1) * 2.0f;  // edge grace px
            _m.valueC   = 0.0f;                             // held-in-ribbon seconds
            _m.valueD   = (ribLen / baseSpd) * 0.45f / _speedMult; // min hold req
            _m.timerA   = 0.0f;                             // missed-hold inside core
            _m.timerB   = 0.0f;                             // early-hold penalty timer
            _m.flagA    = false;                            // started playing on ribbon
            return true;
        }

        // -----------------------------------------------------------------
        // 142. MG_U_HARP_PLUCK
        // -----------------------------------------------------------------
        case MG_U_HARP_PLUCK: {
            _cmdText       = "PLUCK 3!";
            _hintText      = "TAP SPARK ON STRINGS";
            _mgDuration    = 4.7f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 3;
            static const float STR_X[3] = { 92.0f, 134.0f, 176.0f };
            for (int i = 0; i < 3; ++i) {
                _m.ex[i]     = STR_X[i];
                _m.evy[i]    = 0.0f;                        // string twang timer
                _m.eAlive[i] = true;                        // unplucked
            }
            bool fromLeft = (esp_random() & 1) == 0;
            _m.px       = fromLeft ? 60.0f : 208.0f;
            float spd   = (120.0f + (_diffLevel - 1) * 18.0f) * _speedMult;
            _m.pvx      = fromLeft ? spd : -spd;
            _m.valueA   = 18.0f - (_diffLevel - 1) * 2.0f;  // pluck tolerance
            _m.cooldown = 0.0f;
            _m.timerB   = 0.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 143. MG_U_FROG_CHOIR
        // -----------------------------------------------------------------
        case MG_U_FROG_CHOIR: {
            _cmdText    = "CROAK ON 3!";
            _hintText   = "1... 2... TAP YOU!";
            float leadIn  = 0.66f / _speedMult;
            float beatDur = (0.70f - (_diffLevel - 1) * 0.06f) / _speedMult;
            float t3      = leadIn + 2.0f * beatDur;
            float winPre  = 0.16f / _speedMult;
            float winPost = (0.48f - (_diffLevel - 1) * 0.05f) / (0.85f + 0.15f * _speedMult);
            _m.valueA   = leadIn;                           // beat 1 time
            _m.valueB   = beatDur;                          // beat interval
            _m.valueC   = t3 - winPre;                      // gold cue start
            _m.valueD   = t3 + winPost;                     // gold cue end
            _mgDuration = _m.valueD + 0.34f / _speedMult;
            _m.step     = 0;                                // 0=waiting, 1=b1, 2=b2, 3=YOU
            return true;
        }

        // -----------------------------------------------------------------
        // 144. MG_U_WOODPECKER
        // -----------------------------------------------------------------
        case MG_U_WOODPECKER: {
            _cmdText       = "PECK 3X!";
            _hintText      = "TAP BEAK IN GOLD RING";
            _mgDuration    = 4.6f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 3;
            _m.px          = 28.0f;                         // bar spans 24..144, ring at 84
            _m.pvx         = (132.0f + (_diffLevel - 1) * 20.0f) * _speedMult;
            _m.valueA      = 21.0f - (_diffLevel - 1) * 2.0f; // gold ring half-width
            _m.flagA       = false;                         // already pecked this pass
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            _m.timerB      = 0.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 145. MG_U_CYMBAL_CRASH
        // -----------------------------------------------------------------
        case MG_U_CYMBAL_CRASH: {
            _cmdText    = "CRASH!!";
            _hintText   = "TAP WHEN CYMBALS MEET";
            _mgDuration = 3.9f / _speedMult;
            _m.valueA   = 96.0f;                            // half-gap (px) closing to 0
            _m.valueB   = (44.0f + (_diffLevel - 1) * 8.0f) * _speedMult; // close px/s
            _m.valueC   = 17.0f - (_diffLevel - 1) * 2.0f;  // hit gap tolerance
            _m.valueD   = (0.20f - (_diffLevel - 1) * 0.02f) / (0.85f + 0.15f * _speedMult); // kiss hold
            _m.timerA   = 0.0f;                             // elapsed kiss time
            _m.step     = 0;                                // 0=closing, 1=kissing, 2=crashed
            return true;
        }

        // -----------------------------------------------------------------
        // 146. MG_U_CAT_MEOW
        // -----------------------------------------------------------------
        case MG_U_CAT_MEOW: {
            _cmdText    = "CAT SOLO!";
            _hintText   = "TAP CAT WOMAN IN LIGHT";
            _mgDuration = 4.2f / _speedMult;
            _m.count    = (int)(esp_random() % 3);          // slot of SPR_CAT_WOMAN
            _m.step     = (_m.count + 1) % 3;               // spotlight starts elsewhere
            _m.timerA   = 0.0f;
            _m.valueA   = (0.56f - (_diffLevel - 1) * 0.07f) / (0.82f + 0.18f * _speedMult);
            _m.flagA    = (esp_random() & 1) == 0;          // decoy fur variety
            return true;
        }

        // -----------------------------------------------------------------
        // 147. MG_U_WOLF_WHISTLE
        // -----------------------------------------------------------------
        case MG_U_WOLF_WHISTLE: {
            _cmdText    = "HOLD PITCH!";
            _hintText   = "HOLD UP / LET GO DOWN";
            _mgDuration = 4.0f / _speedMult;
            _m.py       = 55.0f;
            _m.pvy      = 0.0f;
            _m.valueA   = 19.0f - (_diffLevel - 1) * 2.0f;  // tunnel half-height
            _m.valueB   = (1.85f + (_diffLevel - 1) * 0.30f) * (0.85f + 0.15f * _speedMult);
            _m.valueC   = randf(0.0f, 6.283185f);           // tunnel wave phase
            _m.valueD   = 20.0f + (_diffLevel - 1) * 2.5f;  // tunnel wave amplitude
            _m.timerA   = 0.0f;                             // out-of-tunnel grace
            _m.timerB   = 0.0f;                             // trail sample timer
            for (int i = 0; i < 8; ++i) _m.ey[i] = 55.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 148. MG_U_CLAP_CAMP
        // -----------------------------------------------------------------
        case MG_U_CLAP_CAMP: {
            _cmdText       = "CLAP 3X!";
            _hintText      = "TAP RINGS ON TARGET";
            _mgDuration    = 4.6f / _speedMult;
            _m.count       = 0;
            _m.targetCount = 3;
            float baseSpd  = 34.0f + (_diffLevel - 1) * 5.0f;
            float gapR     = baseSpd * (0.82f - (_diffLevel - 1) * 0.06f);
            float r0       = 18.0f + baseSpd * 0.96f;
            for (int i = 0; i < 3; ++i) {
                _m.ex[i]     = r0 + (float)i * gapR;        // shrinking radius
                _m.eAlive[i] = true;
            }
            _m.valueA      = baseSpd * _speedMult;          // shrink px/s
            _m.valueB      = 9.5f - (_diffLevel - 1) * 1.0f;// target radius tolerance
            _m.actionTimer = 0.0f;
            _m.cooldown    = 0.0f;
            _m.timerB      = 0.0f;
            return true;
        }

        // -----------------------------------------------------------------
        // 149. MG_U_BELL_TOWER
        // -----------------------------------------------------------------
        case MG_U_BELL_TOWER: {
            _cmdText    = "MIDNIGHT!";
            _hintText   = "TAP PENDULUM AT XII";
            _mgDuration = 4.2f / _speedMult;
            _m.valueA   = ((esp_random() & 1) == 0) ? 1.25f : -1.25f; // swing phase
            _m.valueB   = (1.92f + (_diffLevel - 1) * 0.24f) * _speedMult; // rad/s
            _m.valueC   = 0.33f - (_diffLevel - 1) * 0.025f;// dead-center angle tolerance
            _m.valueD   = sinf(_m.valueA) * 0.85f;          // current pendulum angle
            _m.step     = 0;                                // 0=swinging, 1=struck
            return true;
        }

        // -----------------------------------------------------------------
        // 150. MG_U_RECORD_STOP
        // -----------------------------------------------------------------
        case MG_U_RECORD_STOP: {
            _cmdText    = "SPIN DROP!";
            _hintText   = "TAP GOLD UNDER NEEDLE";
            _mgDuration = 4.2f / _speedMult;
            _m.valueA   = randf(2.0f, 4.2f);                // golden wedge angle (needle at 0)
            _m.valueB   = (2.60f + (_diffLevel - 1) * 0.38f) * _speedMult;
            _m.valueC   = 0.62f - (_diffLevel - 1) * 0.06f; // golden wedge half-width (rad)
            _m.step     = 0;                                // 0=spinning, 1=dropped
            return true;
        }

        // -----------------------------------------------------------------
        // 151. MG_U_ECHO_CAVE
        // -----------------------------------------------------------------
        case MG_U_ECHO_CAVE: {
            _cmdText    = "CATCH ECHO!";
            _hintText   = "TAP WHEN RING HITS RED";
            _mgDuration = 4.3f / _speedMult;
            _m.ex[0]    = 60.0f;                            // echo ring X
            _m.evx[0]   = (128.0f + (_diffLevel - 1) * 16.0f) * _speedMult;
            _m.valueA   = 28.0f - (_diffLevel - 1) * 2.0f;  // catch tolerance at Red (x=54)
            _m.valueB   = 0.22f / _speedMult;               // brief shout buildup
            _m.step     = 0;                                // 0=shout, 1=outbound, 2=returning, 3=caught
            _m.timerA   = 0.0f;                             // wall flash timer
            return true;
        }

        default: return false;
    }
}

void RedWareGame::updateStageMusic(float dt, const InputState& in) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 140. MG_U_DRUM_MARCH
        // -----------------------------------------------------------------
        case MG_U_DRUM_MARCH: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;
            if (_m.timerB > 0.0f)      _m.timerB -= dt;

            for (int i = 0; i < 3; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ex[i] += _m.evx[i] * dt;
                if (_m.ex[i] < (float)CANVAS_CX - _m.valueA - 8.0f) {
                    resolveOutcome(false, "OFF BEAT!");
                    return;
                }
            }

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                int hitIdx = -1;
                float bestD = 999.0f;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float d = fabsf(_m.ex[i] - (float)CANVAS_CX);
                    if (d <= _m.valueA && d < bestD) { bestD = d; hitIdx = i; }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.count++;
                    _m.actionTimer = 0.24f;
                    addShake(2.8f);
                    spawnBurst(CANVAS_CX, 44.0f, 18, C_GOLD, C_CRIMSON, 35.0f, 115.0f, false, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        spawnBurst(CANVAS_CX, 44.0f, 28, C_GOLD, C_EMERALD, 45.0f, 145.0f, true, 2);
                        resolveOutcome(true, "BOOM!! MARCH!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.22f / _speedMult;
                    _m.timerB   = 0.20f;
                    addShake(1.5f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "OUT OF STEP!");
            break;
        }

        // -----------------------------------------------------------------
        // 141. MG_U_FLUTE_HOLD
        // -----------------------------------------------------------------
        case MG_U_FLUTE_HOLD: {
            const float markerX = 84.0f;
            _m.ex[0] -= _m.valueA * dt;
            _m.ex[1] -= _m.valueA * dt;

            float head = _m.ex[0];
            float tail = _m.ex[1];
            float grace = _m.valueB;

            bool beforeRibbon = (head > markerX + grace);
            bool inCore       = (head <= markerX - grace && tail >= markerX + grace);
            bool onRibbon     = (head <= markerX + grace && tail >= markerX - grace);
            bool nearEnd      = (tail <= markerX + grace && tail >= markerX - grace - 12.0f);
            bool pastEnd      = (tail < markerX - grace - 12.0f);

            if (beforeRibbon) {
                if (in.down && _mgTime > 0.22f) {
                    _m.timerB += dt;
                    if (_m.timerB >= 0.24f / _speedMult) {
                        resolveOutcome(false, "TOO EARLY!");
                        return;
                    }
                } else {
                    _m.timerB = 0.0f;
                }
            }

            if (onRibbon && in.down) {
                _m.flagA = true;
                _m.valueC += dt;
                if ((esp_random() % 5) == 0) {
                    spawnBurst(markerX, 50.0f, 1, C_CYAN, C_GOLD, 18.0f, 55.0f, false, 2);
                }
            }

            if (inCore && !in.down) {
                _m.timerA += dt;
                float maxMiss = (0.30f - (_diffLevel - 1) * 0.03f) / (0.85f + 0.15f * _speedMult);
                if (_m.timerA >= maxMiss) {
                    resolveOutcome(false, _m.flagA ? "LET GO EARLY!" : "PLAY THE NOTE!");
                    return;
                }
            }

            if (nearEnd && !in.down && _m.flagA && _m.valueC >= _m.valueD) {
                addHitstop(0.06f);
                spawnBurst(markerX, 50.0f, 26, C_CYAN, C_GOLD, 40.0f, 130.0f, true, 2);
                resolveOutcome(true, "SWEET MELODY!");
                return;
            }

            if (pastEnd) {
                if (in.down) {
                    resolveOutcome(false, "HELD TOO LONG!");
                } else if (_m.flagA && _m.valueC >= _m.valueD) {
                    resolveOutcome(true, "PURE TONE!");
                } else {
                    resolveOutcome(false, "MISSED NOTE!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "OUT OF BREATH!");
            break;
        }

        // -----------------------------------------------------------------
        // 142. MG_U_HARP_PLUCK
        // -----------------------------------------------------------------
        case MG_U_HARP_PLUCK: {
            if (_m.cooldown > 0.0f) _m.cooldown -= dt;
            if (_m.timerB > 0.0f)   _m.timerB -= dt;
            for (int i = 0; i < 3; ++i) {
                if (_m.evy[i] > 0.0f) _m.evy[i] -= dt;
            }

            _m.px += _m.pvx * dt;
            if (_m.px > 208.0f) { _m.px = 208.0f; _m.pvx = -fabsf(_m.pvx); }
            if (_m.px < 60.0f)  { _m.px = 60.0f;  _m.pvx =  fabsf(_m.pvx); }

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                int hitIdx = -1;
                float bestD = 999.0f;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float d = fabsf(_m.px - _m.ex[i]);
                    if (d <= _m.valueA && d < bestD) { bestD = d; hitIdx = i; }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.evy[hitIdx]    = 0.65f;
                    _m.count++;
                    addShake(2.0f);
                    spawnBurst(_m.ex[hitIdx], 56.0f, 18, C_GOLD, C_WHITE, 30.0f, 105.0f, false, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        spawnBurst(CANVAS_CX, 54.0f, 30, C_GOLD, C_CYAN, 45.0f, 140.0f, true, 2);
                        resolveOutcome(true, "GOLDEN CHORD!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.20f / _speedMult;
                    _m.timerB   = 0.18f;
                    addShake(1.4f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "SILENT HARP!");
            break;
        }

        // -----------------------------------------------------------------
        // 143. MG_U_FROG_CHOIR
        // -----------------------------------------------------------------
        case MG_U_FROG_CHOIR: {
            float t1 = _m.valueA;
            float t2 = _m.valueA + _m.valueB;
            float t3Start = _m.valueC;
            float t3End   = _m.valueD;

            if (_m.step < 1 && _mgTime >= t1) {
                _m.step = 1;
                spawnBurst(58.0f, 52.0f, 10, C_EMERALD, C_WHITE, 20.0f, 65.0f, false, 1);
            } else if (_m.step < 2 && _mgTime >= t2) {
                _m.step = 2;
                spawnBurst(134.0f, 52.0f, 10, C_CYAN, C_WHITE, 20.0f, 65.0f, false, 1);
            } else if (_m.step < 3 && _mgTime >= t3Start) {
                _m.step = 3;
                spawnBurst(210.0f, 52.0f, 12, C_GOLD, C_WHITE, 25.0f, 80.0f, false, 2);
            }

            if (_mgTime > 0.18f && in.justPressed) {
                if (_mgTime >= t3Start && _mgTime <= t3End) {
                    addHitstop(0.07f);
                    addShake(3.0f);
                    spawnBurst(210.0f, 54.0f, 30, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "RIBBIT!! SOLO!");
                } else if (_mgTime < t3Start) {
                    resolveOutcome(false, "TOO EARLY!");
                } else {
                    resolveOutcome(false, "TOO LATE!");
                }
                return;
            }

            if (_mgTime > t3End) {
                resolveOutcome(false, "MISSED CUE!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 144. MG_U_WOODPECKER
        // -----------------------------------------------------------------
        case MG_U_WOODPECKER: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;
            if (_m.timerB > 0.0f)      _m.timerB -= dt;

            _m.px += _m.pvx * dt;
            if (_m.px > 142.0f) { _m.px = 142.0f; _m.pvx = -fabsf(_m.pvx); _m.flagA = false; }
            if (_m.px < 26.0f)  { _m.px = 26.0f;  _m.pvx =  fabsf(_m.pvx); _m.flagA = false; }
            if (fabsf(_m.px - 84.0f) > _m.valueA + 4.0f) _m.flagA = false;

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                bool inRing = fabsf(_m.px - 84.0f) <= _m.valueA;
                if (inRing && !_m.flagA) {
                    _m.flagA       = true;
                    _m.count++;
                    _m.actionTimer = 0.20f;
                    addShake(3.0f);
                    spawnBurst(184.0f, 54.0f, 16, C_AMBER, C_CREAM, 35.0f, 115.0f, true, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        spawnBurst(184.0f, 54.0f, 26, C_GOLD, C_EMERALD, 45.0f, 135.0f, true, 2);
                        resolveOutcome(true, "TIMBER BEAT!");
                        return;
                    }
                } else if (!inRing) {
                    _m.cooldown = 0.22f / _speedMult;
                    _m.timerB   = 0.20f;
                    addShake(1.6f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "DULL BEAK!");
            break;
        }

        // -----------------------------------------------------------------
        // 145. MG_U_CYMBAL_CRASH
        // -----------------------------------------------------------------
        case MG_U_CYMBAL_CRASH: {
            if (_m.step == 0) {
                _m.valueA -= _m.valueB * dt;
                if (_m.valueA <= 0.0f) {
                    _m.valueA = 0.0f;
                    _m.step   = 1;
                    _m.timerA = 0.0f;
                }
            } else if (_m.step == 1) {
                _m.timerA += dt;
                if (_m.timerA >= _m.valueD) {
                    resolveOutcome(false, "TOO LATE!");
                    return;
                }
            }

            if (_mgTime > 0.18f && in.justPressed) {
                if (_m.valueA <= _m.valueC) {
                    _m.valueA = 0.0f;
                    _m.step   = 2;
                    addHitstop(0.08f);
                    addShake(6.5f);
                    addFlash(C_GOLD, 0.10f);
                    spawnBurst(CANVAS_CX, 54.0f, 38, C_GOLD, C_WHITE, 55.0f, 175.0f, true, 2);
                    resolveOutcome(true, "CRASH!!");
                } else {
                    resolveOutcome(false, "TOO EARLY!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "NO CRASH!");
            break;
        }

        // -----------------------------------------------------------------
        // 146. MG_U_CAT_MEOW
        // -----------------------------------------------------------------
        case MG_U_CAT_MEOW: {
            _m.timerA += dt;
            if (_m.timerA >= _m.valueA) {
                _m.timerA -= _m.valueA;
                _m.step = (_m.step + 1) % 3;
            }
            if (_mgTime > 0.18f && in.justPressed) {
                float sx = 54.0f + _m.step * 80.0f;
                if (_m.step == _m.count) {
                    addHitstop(0.07f);
                    spawnBurst(sx, 62.0f, 28, C_GOLD, C_PINK, 45.0f, 135.0f, true, 2);
                    resolveOutcome(true, "PURR-FECT!!");
                } else {
                    spawnBurst(sx, 68.0f, 16, C_CRIMSON, C_WHITE, 30.0f, 95.0f, true, 2);
                    resolveOutcome(false, "WRONG CAT!");
                }
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "MISSED SOLO!");
            break;
        }

        // -----------------------------------------------------------------
        // 147. MG_U_WOLF_WHISTLE
        // -----------------------------------------------------------------
        case MG_U_WOLF_WHISTLE: {
            float spdScale = 0.85f + 0.15f * _speedMult;
            float targetVy = (in.down ? -64.0f : 64.0f) * spdScale;
            _m.pvy += (targetVy - _m.pvy) * clampf(9.5f * dt, 0.0f, 1.0f);
            _m.py   = clampf(_m.py + _m.pvy * dt, 18.0f, 92.0f);

            // Shift melody ribbon trail
            _m.timerB += dt;
            if (_m.timerB >= 0.032f) {
                _m.timerB -= 0.032f;
                for (int i = 7; i > 0; --i) _m.ey[i] = _m.ey[i - 1];
                _m.ey[0] = _m.py;
            }

            float ramp = clampf(_mgTime / 0.55f, 0.0f, 1.0f);
            float center = 55.0f + sinf(_mgTime * _m.valueB + _m.valueC) * _m.valueD * ramp;
            bool inside = fabsf(_m.py - center) <= _m.valueA;

            if (_mgTime > 0.35f) {
                if (!inside) {
                    _m.timerA += dt;
                    if (_m.timerA >= 0.42f / spdScale) {
                        resolveOutcome(false, "OFF KEY!");
                        return;
                    }
                } else {
                    _m.timerA -= dt * 1.6f;
                    if (_m.timerA < 0.0f) _m.timerA = 0.0f;
                    if ((esp_random() % 7) == 0) {
                        spawnBurst(84.0f, _m.py, 1, C_CYAN, C_GOLD, 12.0f, 40.0f, false, 1);
                    }
                }
            }

            if (_mgTime >= _mgDuration) {
                addHitstop(0.06f);
                spawnBurst(84.0f, _m.py, 26, C_GOLD, C_CYAN, 40.0f, 130.0f, true, 2);
                resolveOutcome(true, "HOWL-ELUJAH!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 148. MG_U_CLAP_CAMP
        // -----------------------------------------------------------------
        case MG_U_CLAP_CAMP: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (_m.cooldown > 0.0f)    _m.cooldown -= dt;
            if (_m.timerB > 0.0f)      _m.timerB -= dt;

            for (int i = 0; i < 3; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ex[i] -= _m.valueA * dt;
                if (_m.ex[i] < 18.0f - _m.valueB - 3.5f) {
                    resolveOutcome(false, "MISSED CLAP!");
                    return;
                }
            }

            if (_mgTime > 0.16f && _m.cooldown <= 0.0f && in.justPressed) {
                int hitIdx = -1;
                float bestD = 999.0f;
                for (int i = 0; i < 3; ++i) {
                    if (!_m.eAlive[i]) continue;
                    float d = fabsf(_m.ex[i] - 18.0f);
                    if (d <= _m.valueB && d < bestD) { bestD = d; hitIdx = i; }
                }
                if (hitIdx >= 0) {
                    _m.eAlive[hitIdx] = false;
                    _m.count++;
                    _m.actionTimer = 0.22f;
                    addShake(2.5f);
                    spawnBurst(CANVAS_CX, 46.0f, 18, C_GOLD, C_ORANGE, 35.0f, 115.0f, false, 2);
                    if (_m.count >= _m.targetCount) {
                        addHitstop(0.07f);
                        spawnBurst(CANVAS_CX, 46.0f, 28, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                        resolveOutcome(true, "CAMPFIRE JAM!");
                        return;
                    }
                } else {
                    _m.cooldown = 0.22f / _speedMult;
                    _m.timerB   = 0.18f;
                    addShake(1.4f);
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "FIRE FADED!");
            break;
        }

        // -----------------------------------------------------------------
        // 149. MG_U_BELL_TOWER
        // -----------------------------------------------------------------
        case MG_U_BELL_TOWER: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                _m.valueD  = sinf(_m.valueA) * 0.85f;
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    if (fabsf(_m.valueD) <= _m.valueC) {
                        _m.valueD = 0.0f;
                        addHitstop(0.08f);
                        addShake(5.5f);
                        addFlash(C_GOLD, 0.09f);
                        spawnBurst(CANVAS_CX, 78.0f, 34, C_GOLD, C_WHITE, 50.0f, 160.0f, true, 2);
                        resolveOutcome(true, "BONG!! XII!");
                    } else {
                        addShake(2.5f);
                        resolveOutcome(false, "OFF CHIME!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "NO CHIME!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 150. MG_U_RECORD_STOP
        // -----------------------------------------------------------------
        case MG_U_RECORD_STOP: {
            if (_m.step == 0) {
                _m.valueA += _m.valueB * dt;
                if (_m.valueA >= 6.283185f) _m.valueA -= 6.283185f;
                if (_mgTime > 0.18f && in.justPressed) {
                    _m.step = 1;
                    if (musicAngleDiff(_m.valueA, 0.0f) <= _m.valueC) {
                        addHitstop(0.07f);
                        addShake(3.0f);
                        spawnBurst(164.0f, 56.0f, 30, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                        resolveOutcome(true, "GROOVY HIT!");
                    } else {
                        addShake(3.0f);
                        spawnBurst(164.0f, 56.0f, 16, C_CRIMSON, C_STONE, 30.0f, 95.0f, true, 1);
                        resolveOutcome(false, "SCRATCHED!");
                    }
                    return;
                }
                if (_mgTime >= _mgDuration) resolveOutcome(false, "VINYL ENDED!");
            }
            break;
        }

        // -----------------------------------------------------------------
        // 151. MG_U_ECHO_CAVE
        // -----------------------------------------------------------------
        case MG_U_ECHO_CAVE: {
            if (_m.timerA > 0.0f) _m.timerA -= dt;
            if (_m.step == 0) {
                if (_mgTime >= _m.valueB) {
                    _m.step  = 1;
                    _m.ex[0] = 62.0f;
                    spawnBurst(62.0f, 56.0f, 12, C_CYAN, C_WHITE, 25.0f, 80.0f, false, 2);
                }
            } else if (_m.step == 1) {
                _m.ex[0] += _m.evx[0] * dt;
                if (_m.ex[0] >= 238.0f) {
                    _m.ex[0]  = 238.0f;
                    _m.evx[0] = -fabsf(_m.evx[0]);
                    _m.step   = 2;
                    _m.timerA = 0.28f;
                    addShake(2.8f);
                    spawnBurst(240.0f, 56.0f, 18, C_CYAN, C_GOLD, 35.0f, 110.0f, false, 2);
                }
            } else if (_m.step == 2) {
                _m.ex[0] += _m.evx[0] * dt;
                if (_m.ex[0] < 54.0f - _m.valueA - 6.0f) {
                    resolveOutcome(false, "ECHO PASSED!");
                    return;
                }
            }

            if (_mgTime > 0.24f && in.justPressed && _m.step < 3) {
                if (_m.step == 2 && fabsf(_m.ex[0] - 54.0f) <= _m.valueA) {
                    _m.step = 3;
                    addHitstop(0.07f);
                    addShake(4.0f);
                    spawnBurst(54.0f, 56.0f, 32, C_CYAN, C_GOLD, 45.0f, 150.0f, true, 2);
                    resolveOutcome(true, "ECHO CAUGHT!");
                } else {
                    resolveOutcome(false, "TOO EARLY!");
                }
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "SILENT CAVE!");
            break;
        }

        default: break;
    }
}

void RedWareGame::renderStageMusic(GfxCanvas& gfx) {
    switch (_curMg) {
        // -----------------------------------------------------------------
        // 140. MG_U_DRUM_MARCH
        // -----------------------------------------------------------------
        case MG_U_DRUM_MARCH: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Cobblestone parade avenue
            gfx.fillRect(0, 82, CANVAS_W, 24, C_STONE_DK);
            gfx.drawHLine(0, 82, CANVAS_W, C_GOLD);
            int pOff = ((int)(_mgTime * 68.0f * _speedMult)) % 24;
            for (int x = -24; x < CANVAS_W + 24; x += 24) {
                gfx.fillRect(x - pOff, 86, 16, 6, C_STONE);
                gfx.fillRect(x - pOff + 10, 95, 16, 6, C_STONE);
            }

            // Marching Pip & Red with strapped bass drum!
            int bob = (int)(fabsf(sinf(_mgTime * 9.0f * _speedMult)) * 3.0f);
            int kick = (_m.actionTimer > 0.0f) ? 3 : 0;
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _mgTime * 1.9f);
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_RUN, _mgTime * 1.9f);
            gfx.fillEllipseShadow(56, 98, 14, 3);
            gfx.fillEllipseShadow(218, 98, 14, 3);
            gfx.drawSpriteFeet(SPR_RED, rFr, 56, 98 - bob, 1, false);
            gfx.drawSpriteFeet(SPR_PIP, pFr, 218, 98 - bob, 1, false);
            // Red's strapped marching drum
            drawMarchDrum(gfx, 70 + kick, 84 - bob, 8 + (kick > 0 ? 1 : 0), C_CRIMSON, kick > 0);

            // Rhythm parade track (y = 26..62)
            gfx.fillRectBlend50(12, 26, 244, 36, C_NIGHT);
            gfx.drawRect(12, 26, 244, 36, C_GOLD);
            gfx.drawHLine(16, 44, 236, rgb565BE(120, 96, 44));

            bool beatHot = false;
            for (int i = 0; i < 3; ++i) {
                if (_m.eAlive[i] && fabsf(_m.ex[i] - (float)CANVAS_CX) <= _m.valueA) {
                    beatHot = true;
                    break;
                }
            }

            // Glowing golden center strike bar!
            uint16_t barCol = (_m.timerB > 0.0f) ? C_RED_BRIGHT :
                              ((_m.actionTimer > 0.0f || beatHot) ? C_EMERALD : C_GOLD);
            int halfW = (int)_m.valueA;
            gfx.fillRectBlend50(CANVAS_CX - halfW, 27, halfW * 2, 34, barCol);
            gfx.drawVLine(CANVAS_CX - 1, 26, 36, barCol);
            gfx.drawVLine(CANVAS_CX,     26, 36, C_WHITE);
            gfx.drawVLine(CANVAS_CX + 1, 26, 36, barCol);
            gfx.fillTriangle(CANVAS_CX, 27, CANVAS_CX - 6, 21, CANVAS_CX + 6, 21, barCol);
            gfx.fillTriangle(CANVAS_CX, 61, CANVAS_CX - 6, 67, CANVAS_CX + 6, 67, barCol);

            // Gliding marching drum beats!
            for (int i = 0; i < 3; ++i) {
                if (!_m.eAlive[i]) continue;
                int bx = (int)_m.ex[i];
                if (bx < 14 || bx > 256) continue;
                bool hot = fabsf(_m.ex[i] - (float)CANVAS_CX) <= _m.valueA;
                drawMarchDrum(gfx, bx, 44, hot ? 12 : 10, hot ? C_EMERALD : C_CRIMSON, hot);
            }

            if (_m.actionTimer > 0.0f) {
                int rRing = (int)((0.24f - _m.actionTimer) * 110.0f) + 12;
                gfx.drawRingThick(CANVAS_CX, 44, rRing, 2, C_GOLD);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 12, "BOOM!", C_GOLD, C_CRIMSON, 1);
            }

            // 3 beat progress medallions
            for (int i = 0; i < 3; ++i) {
                int sx = 114 + i * 20;
                bool hit = (i < _m.count);
                gfx.fillCircle(sx, 78, 6, hit ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(sx, 78, 6, hit ? C_WHITE : C_STONE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 141. MG_U_FLUTE_HOLD
        // -----------------------------------------------------------------
        case MG_U_FLUTE_HOLD: {
            MgScenes::drawBg(gfx, BG_DAWN_CANYON, _mgTime);

            // Musical staff ribbon backdrop
            gfx.fillRectBlend50(64, 28, 194, 44, C_NIGHT);
            gfx.drawRect(64, 28, 194, 44, C_AMBER);
            for (int l = 0; l < 5; ++l) {
                gfx.drawHLine(68, 34 + l * 8, 186, rgb565BE(96, 86, 122));
            }

            // Glowing musical ribbon!
            int rx0 = (int)_m.ex[0];
            int rx1 = (int)_m.ex[1];
            int cx0 = rx0 < 66 ? 66 : rx0;
            int cx1 = rx1 > 256 ? 256 : rx1;
            bool onRib = (_m.ex[0] <= 84.0f + _m.valueB && _m.ex[1] >= 84.0f - _m.valueB);
            bool playingGood = (onRib && _btnDownVisual);
            if (cx1 > cx0) {
                uint16_t ribOuter = playingGood ? C_EMERALD : C_CYAN;
                uint16_t ribInner = playingGood ? C_GOLD : C_WHITE;
                gfx.fillRectBlend50(cx0, 38, cx1 - cx0, 24, ribOuter);
                gfx.fillRect(cx0, 44, cx1 - cx0, 12, ribOuter);
                gfx.drawHLine(cx0, 44, cx1 - cx0, C_WHITE);
                gfx.drawHLine(cx0, 55, cx1 - cx0, C_TEAL);
                // Animated sine melody wave inside ribbon!
                for (int x = cx0; x < cx1 - 2; x += 4) {
                    int wy = 50 + (int)(sinf((float)x * 0.14f - _mgTime * 10.0f) * 4.0f);
                    gfx.fillRect(x, wy - 1, 3, 2, ribInner);
                }
                if (rx0 >= 66 && rx0 <= 254) {
                    gfx.fillCircle(rx0, 50, 7, C_GOLD);
                    gfx.drawCircle(rx0, 50, 7, C_WHITE);
                }
                if (rx1 >= 66 && rx1 <= 254) {
                    gfx.fillCircle(rx1, 50, 7, C_CRIMSON);
                    gfx.drawCircle(rx1, 50, 7, C_WHITE);
                }
            }

            // Red's flute strike marker at x = 84
            uint16_t mCol = playingGood ? C_EMERALD : (onRib ? C_GOLD : C_WHITE);
            gfx.drawVLine(83, 26, 48, mCol);
            gfx.drawVLine(84, 26, 48, C_WHITE);
            gfx.drawVLine(85, 26, 48, mCol);
            gfx.drawRingThick(84, 50, _btnDownVisual ? 11 : 9, 2, mCol);

            // Red on left playing golden flute!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _btnDownVisual ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            gfx.fillEllipseShadow(34, 94, 15, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, 34, 94, 2, false);
            // Golden wooden flute extending toward marker
            gfx.drawLine(44, 62, 74, 54, C_GOLD, 3);
            gfx.drawLine(44, 62, 74, 54, C_CREAM, 1);
            for (int k = 0; k < 3; ++k) gfx.putPixel(54 + k * 6, 59 - k, C_OUTLINE);

            // Listening Wren perched right
            uint8_t wFr = GfxCanvas::animFrame(SPR_WREN, playingGood ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_WREN, wFr, 232, 94, 1, true);
            if (playingGood) {
                drawMusicNote(gfx, 76, 30 - ((int)(_mgTime * 24.0f) % 10), C_GOLD, true);
            }

            // Dynamic hold/release cue badge!
            if (_outcome == Outcome::PENDING) {
                if (_m.ex[1] <= 84.0f + _m.valueB + 14.0f && _m.flagA) {
                    gfx.drawTextOutlinedCentered(164, 82, "LET GO!", C_RED_BRIGHT, C_OUTLINE, 2);
                } else if (onRib) {
                    gfx.drawTextOutlinedCentered(164, 82, "HOLD!!", C_EMERALD, C_OUTLINE, 2);
                } else {
                    gfx.drawTextOutlinedCentered(164, 84, "WAIT...", C_CREAM, C_OUTLINE, 1);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 142. MG_U_HARP_PLUCK
        // -----------------------------------------------------------------
        case MG_U_HARP_PLUCK: {
            MgScenes::drawBg(gfx, BG_CHAPEL_GLASS, _mgTime);

            // Giant golden Celtic harp frame!
            // Soundbox base
            gfx.fillRoundedRect(64, 84, 140, 12, C_WOOD);
            gfx.drawRect(64, 84, 140, 12, C_GOLD);
            // Left pillar & right curved column
            gfx.fillRect(68, 22, 8, 66, C_GOLD);
            gfx.drawRect(68, 22, 8, 66, C_WOOD_DARK);
            gfx.fillRect(192, 32, 8, 56, C_AMBER);
            gfx.drawRect(192, 32, 8, 56, C_WOOD_DARK);
            // Curved ornate top arch connecting (72,22) to (196,34)
            gfx.drawLine(72, 22, 134, 15, C_GOLD, 6);
            gfx.drawLine(134, 15, 196, 33, C_GOLD, 6);
            gfx.drawLine(72, 22, 134, 15, C_CREAM, 2);
            gfx.drawLine(134, 15, 196, 33, C_CREAM, 2);

            // 3 shimmering vertical harp strings!
            static const int STR_TOP[3] = { 21, 18, 28 };
            for (int i = 0; i < 3; ++i) {
                int sx = (int)_m.ex[i];
                int topY = STR_TOP[i];
                bool plucked = !_m.eAlive[i];
                bool hot = _m.eAlive[i] && (fabsf(_m.px - _m.ex[i]) <= _m.valueA);
                uint16_t sCol = plucked ? C_GOLD : (hot ? C_EMERALD : C_CYAN);

                // Twang vibration when plucked!
                if (_m.evy[i] > 0.0f) {
                    for (int y = topY; y < 84; y += 2) {
                        float frac = (float)(y - topY) / (float)(84 - topY);
                        int off = (int)(sinf(frac * 3.14159f) * sinf(_mgTime * 55.0f) * _m.evy[i] * 9.0f);
                        gfx.fillRect(sx + off - 1, y, 3, 2, C_GOLD);
                        gfx.putPixel(sx + off, y, C_WHITE);
                    }
                } else {
                    if (hot) gfx.fillRectBlend50(sx - 5, topY, 11, 84 - topY, C_EMERALD);
                    gfx.drawVLine(sx - 1, topY, 84 - topY, sCol);
                    gfx.drawVLine(sx,     topY, 84 - topY, C_WHITE);
                    gfx.drawVLine(sx + 1, topY, 84 - topY, sCol);
                }
                // Tuning peg & floating note if plucked
                gfx.fillCircle(sx, topY, 3, plucked ? C_GOLD : C_CREAM);
                if (plucked) {
                    drawMusicNote(gfx, sx - 4, 46 - ((int)(_mgTime * 16.0f + i * 7) % 12), C_GOLD);
                }
            }

            // Sweeping golden fairy spark!
            int spx = (int)_m.px;
            int spy = 56 + (int)(sinf(_mgTime * 8.0f) * 3.0f);
            bool anyHot = false;
            for (int i = 0; i < 3; ++i) {
                if (_m.eAlive[i] && fabsf(_m.px - _m.ex[i]) <= _m.valueA) { anyHot = true; break; }
            }
            uint16_t spCol = (_m.timerB > 0.0f) ? C_RED_BRIGHT : (anyHot ? C_EMERALD : C_GOLD);
            gfx.fillCircleBlend50(spx, spy, 11, spCol);
            gfx.fillCircle(spx, spy, 5, spCol);
            gfx.fillCircle(spx, spy, 2, C_WHITE);
            gfx.drawLine(spx - 8, spy, spx + 8, spy, C_WHITE, 1);
            gfx.drawLine(spx, spy - 8, spx, spy + 8, C_WHITE, 1);

            // Red & Wren enjoying the recital
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WREN, ANIM_IDLE, _mgTime * 1.6f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 30, 96, 1, false);
            gfx.drawSpriteFeet(SPR_WREN, wFr, 238, 96, 1, true);
            break;
        }

        // -----------------------------------------------------------------
        // 143. MG_U_FROG_CHOIR
        // -----------------------------------------------------------------
        case MG_U_FROG_CHOIR: {
            MgScenes::drawBg(gfx, BG_RIVER_BROOK, _mgTime);

            // Dark tranquil lily pond lower basin
            gfx.fillGradientV(58, 106, 18, 72, 128, 10, 36, 78);
            for (int i = 0; i < 6; ++i) {
                int rx = 18 + i * 44 + ((int)(_mgTime * 18.0f) % 20);
                gfx.drawHLine(rx, 66 + (i & 1) * 24, 14, C_TEAL);
            }

            // Rhythm guide bar across top (1 -> 2 -> YOU!)
            static const int FX[3] = { 58, 134, 210 };
            gfx.drawHLine(FX[0], 24, FX[2] - FX[0], C_TEAL);
            for (int i = 0; i < 3; ++i) {
                bool active = (_m.step == i + 1);
                bool done   = (_m.step > i + 1);
                uint16_t c  = (i == 2) ? (active ? C_GOLD : C_CRIMSON) : (active ? C_EMERALD : (done ? C_CYAN : C_STONE));
                gfx.fillCircle(FX[i], 24, active ? 7 : 5, c);
                gfx.drawCircle(FX[i], 24, active ? 7 : 5, C_WHITE);
            }
            // Bouncing conductor note hopping in exact rhythm!
            float beatProg = (_mgTime - _m.valueA) / _m.valueB; // 0 at beat 1, 1 at beat 2, 2 at beat 3
            if (beatProg >= -0.6f && beatProg <= 2.3f) {
                float cl = clampf(beatProg, 0.0f, 2.0f);
                int nx = FX[0] + (int)(cl * (float)(FX[1] - FX[0]));
                float arc = fabsf(sinf(cl * 3.14159f));
                int ny = 24 - (int)(arc * 12.0f);
                gfx.fillCircle(nx, ny, 4, C_GOLD);
                gfx.putPixel(nx, ny, C_WHITE);
            }

            // 3 Choir Frogs!
            bool p0 = (_mgTime >= _m.valueA && _mgTime < _m.valueA + _m.valueB * 0.65f);
            bool p1 = (_mgTime >= _m.valueA + _m.valueB && _mgTime < _m.valueA + _m.valueB * 1.65f);
            bool p2 = (_mgTime >= _m.valueC && _mgTime <= _m.valueD) || (_outcome == Outcome::WON);

            drawPondFrog(gfx, FX[0], 80, C_GRASS,   C_GRASS_HI, p0, false, false);
            drawPondFrog(gfx, FX[1], 80, C_TEAL,    C_CYAN,     p1, false, false);
            drawPondFrog(gfx, FX[2], 80, p2 ? C_GOLD : C_EMERALD, C_CREAM, p2, true, p2);

            if (p0) gfx.drawTextOutlinedCentered(FX[0], 42, "1!", C_EMERALD, C_OUTLINE, 2);
            if (p1) gfx.drawTextOutlinedCentered(FX[1], 42, "2!", C_CYAN, C_OUTLINE, 2);
            if (p2) {
                gfx.drawTextOutlinedCentered(FX[2], 38, "YOU!", C_GOLD, C_CRIMSON, 2);
                drawMusicNote(gfx, FX[2] + 22, 54, C_GOLD, true);
            } else {
                gfx.drawTextOutlinedCentered(FX[2], 44, "YOU", C_CREAM, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 144. MG_U_WOODPECKER
        // -----------------------------------------------------------------
        case MG_U_WOODPECKER: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Tall textured oak tree trunk on right (x = 184..262)
            gfx.fillRect(184, 0, 78, 106, C_WOOD);
            gfx.fillRect(184, 0, 10, 106, C_WOOD_DARK);
            gfx.fillRect(250, 0, 12, 106, C_WOOD_DARK);
            for (int y = 6; y < 104; y += 14) {
                gfx.drawVLine(204, y, 8, C_WOOD_DARK);
                gfx.drawVLine(226, y + 4, 9, C_WOOD_DARK);
                gfx.drawVLine(240, y + 1, 7, C_AMBER);
            }
            // Carved peck notch deepening with hits!
            int notchW = 4 + _m.count * 5;
            gfx.fillTriangle(184, 46, 184 + notchW, 54, 184, 62, C_CREAM);
            gfx.drawLine(184, 46, 184 + notchW, 54, C_WOOD_DARK, 1);
            gfx.drawLine(184, 62, 184 + notchW, 54, C_WOOD_DARK, 1);

            // Vibrant red-crested Woodpecker perched on trunk!
            bool peck = (_m.actionTimer > 0.0f);
            int wx = peck ? 174 : 166;
            int wy = 58;
            // Tail feathers braced on bark
            gfx.fillTriangle(wx - 4, wy + 10, wx + 8, wy + 24, wx + 12, wy + 12, C_NIGHT);
            // White & black body
            gfx.fillCircle(wx, wy + 4, 10, C_WHITE);
            gfx.fillTriangle(wx - 10, wy + 2, wx - 2, wy - 4, wx + 2, wy + 14, C_NIGHT);
            gfx.drawCircle(wx, wy + 4, 10, C_OUTLINE);
            // Head & bright crimson crest
            int hx = wx + (peck ? 8 : 3);
            int hy = wy - (peck ? 5 : 9);
            gfx.fillCircle(hx, hy, 7, C_WHITE);
            gfx.fillTriangle(hx - 6, hy - 4, hx - 9, hy - 13, hx + 4, hy - 6, C_RED_BRIGHT);
            gfx.drawCircle(hx, hy, 7, C_OUTLINE);
            gfx.putPixel(hx + 2, hy - 2, C_BLACK);
            // Sharp golden pecking beak!
            gfx.fillTriangle(hx + 6, hy - 2, hx + 18, hy + 1, hx + 6, hy + 4, C_GOLD);
            gfx.drawLine(hx + 6, hy - 2, hx + 18, hy + 1, C_OUTLINE, 1);
            if (peck) {
                gfx.drawTextOutlined(192, 30, "PECK!", C_GOLD, C_OUTLINE, 1);
            }

            // Tree Bark Rhythm Bar on left (x = 18..150, y = 44..68)
            gfx.fillRoundedRect(18, 44, 132, 24, C_WOOD_DARK);
            gfx.drawRect(18, 44, 132, 24, C_AMBER);
            gfx.drawHLine(24, 56, 120, C_WOOD);

            bool inRing = fabsf(_m.px - 84.0f) <= _m.valueA;
            int rx = (int)_m.valueA;
            uint16_t ringCol = (_m.timerB > 0.0f) ? C_RED_BRIGHT :
                               ((inRing && !_m.flagA) ? C_EMERALD : C_GOLD);
            gfx.fillRectBlend50(84 - rx, 45, rx * 2, 22, ringCol);
            gfx.drawRingThick(84, 56, 11, 2, ringCol);
            gfx.drawVLine(84, 44, 24, C_WHITE);

            // Sweeping golden beak pointer on bar!
            int px = (int)_m.px;
            gfx.fillTriangle(px, 43, px - 6, 33, px + 6, 33, C_GOLD);
            gfx.drawLine(px - 6, 33, px, 43, C_OUTLINE, 1);
            gfx.drawLine(px + 6, 33, px, 43, C_OUTLINE, 1);
            gfx.fillRect(px - 2, 44, 5, 24, inRing ? C_WHITE : C_RED_BRIGHT);

            // 3 progress notches below bar
            for (int i = 0; i < 3; ++i) {
                int bx = 58 + i * 26;
                bool done = (i < _m.count);
                gfx.fillCircle(bx, 84, 7, done ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(bx, 84, 7, done ? C_WHITE : C_STONE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 145. MG_U_CYMBAL_CRASH
        // -----------------------------------------------------------------
        case MG_U_CYMBAL_CRASH: {
            // Grand symphony stage velvet curtains!
            gfx.fillGradientV(0, 106, 48, 8, 22, 16, 4, 14);
            for (int x = 0; x < CANVAS_W; x += 18) {
                gfx.fillRect(x, 0, 8, 92, rgb565BE(78, 12, 28));
            }
            gfx.fillRect(0, 88, CANVAS_W, 18, C_WOOD_DARK);
            gfx.drawHLine(0, 88, CANVAS_W, C_GOLD);
            // Overhead warm symphony spotlight
            gfx.fillTriangle(CANVAS_CX, 0, CANVAS_CX - 66, 92, CANVAS_CX + 66, 92, C_GOLD, true);

            // Red & Pip on stage watching!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 2) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            uint8_t pFr = GfxCanvas::animFrame(SPR_PIP, ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 28, 92, 1, false);
            gfx.drawSpriteFeet(SPR_PIP, pFr, 240, 92, 1, true);

            bool hot = (_m.valueA <= _m.valueC);
            // Center meeting guide line
            gfx.drawDottedLine(CANVAS_CX, 16, CANVAS_CX, 90, hot ? C_EMERALD : C_GOLD, 4);
            if (hot && _outcome == Outcome::PENDING) {
                gfx.fillCircleBlend50(CANVAS_CX, 54, 24, C_EMERALD);
                gfx.drawTextOutlinedCentered(CANVAS_CX, 12, "NOW!!", C_EMERALD, C_OUTLINE, 1);
            }

            // Two giant gleaming orchestral brass cymbals!
            int gap = (int)_m.valueA;
            int lx = CANVAS_CX - gap;
            int rx = CANVAS_CX + gap;
            auto drawCymbal = [&](int x, int dir) {
                // Leather hand-strap on outer back
                gfx.fillRoundedRect(x + dir * 10 - 5, 48, 10, 12, C_WOOD);
                gfx.drawRect(x + dir * 10 - 5, 48, 10, 12, C_OUTLINE);
                // Brass bell dome
                gfx.fillCircle(x + dir * 5, 54, 11, C_AMBER);
                gfx.drawCircle(x + dir * 5, 54, 11, C_OUTLINE);
                // Tall shiny cymbal plate
                gfx.fillRoundedRect(x - 5, 22, 10, 64, C_GOLD);
                gfx.drawVLine(x - dir * 3, 24, 60, C_WHITE);
                gfx.drawVLine(x + dir * 2, 24, 60, C_AMBER);
                gfx.drawRect(x - 5, 22, 10, 64, C_OUTLINE);
            };
            drawCymbal(lx - 5, -1);
            drawCymbal(rx + 5,  1);

            if (_m.step == 2) {
                // Blinding metallic CRASH shockwaves!
                for (int r = 16; r <= 44; r += 12) {
                    gfx.drawRingThick(CANVAS_CX, 54, r, 2, (r == 28) ? C_WHITE : C_GOLD);
                }
            }
            break;
        }

        // -----------------------------------------------------------------
        // 146. MG_U_CAT_MEOW
        // -----------------------------------------------------------------
        case MG_U_CAT_MEOW: {
            MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);

            // Brick rooftop ledge
            gfx.fillRect(0, 86, CANVAS_W, 20, C_BRICK);
            gfx.fillRect(0, 84, CANVAS_W, 4, C_STONE);
            for (int x = 0; x < CANVAS_W; x += 22) {
                gfx.drawVLine(x, 88, 18, C_WOOD_DARK);
            }

            // Moonbeam spotlight on active slot!
            int selX = 54 + _m.step * 80;
            gfx.fillTriangle(selX, 4, selX - 32, 86, selX + 32, 86, C_GOLD, true);

            for (int i = 0; i < 3; ++i) {
                int sx = 54 + i * 80;
                bool lit = (i == _m.step);
                gfx.fillEllipseShadow(sx, 86, 16, 3);
                if (i == _m.count) {
                    AnimId anim = (_outcome == Outcome::WON) ? ANIM_SPECIAL : (lit ? ANIM_RUN : ANIM_IDLE);
                    uint8_t cFr = GfxCanvas::animFrame(SPR_CAT_WOMAN, anim, _mgTime * 1.8f);
                    gfx.drawSpriteFeet(SPR_CAT_WOMAN, cFr, sx, 88, 1, false);
                    if (lit && _outcome == Outcome::PENDING) {
                        drawMusicNote(gfx, sx + 18, 48, C_PINK, true);
                    }
                } else {
                    int decOrd = (i < _m.count) ? i : (i - 1);
                    uint16_t fur = ((decOrd == 0) != _m.flagA) ? rgb565BE(36, 34, 52) : rgb565BE(196, 114, 48);
                    bool hissed = (_outcome == Outcome::LOST && lit);
                    drawAlleyCat(gfx, sx, 86, fur, hissed, _mgTime);
                }
            }

            // Bouncing spotlight indicator arrow
            if (_outcome == Outcome::PENDING) {
                int abob = (int)(fabsf(sinf(_mgTime * 12.0f)) * 4.0f);
                gfx.fillTriangle(selX, 26 - abob, selX - 8, 14 - abob, selX + 8, 14 - abob, C_GOLD);
                gfx.drawRect(selX - 26, 30, 52, 56, C_GOLD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 147. MG_U_WOLF_WHISTLE
        // -----------------------------------------------------------------
        case MG_U_WOLF_WHISTLE: {
            drawNightForestBg(gfx, _mgTime * 34.0f, C_CYAN);

            // Glowing wavy melody tunnel across x = 50..264!
            float spdScale = 0.85f + 0.15f * _speedMult;
            int halfH = (int)_m.valueA;
            float rampNow = clampf(_mgTime / 0.55f, 0.0f, 1.0f);
            float centerAtNote = 55.0f + sinf(_mgTime * _m.valueB + _m.valueC) * _m.valueD * rampNow;
            bool inside = fabsf(_m.py - centerAtNote) <= _m.valueA;
            uint16_t railCol = inside ? C_GOLD : C_RED_BRIGHT;
            uint16_t bandCol = inside ? C_TEAL : C_CRIMSON;

            for (int x = 50; x < 264; x += 4) {
                float dtAhead = (float)(x - 84) / (92.0f * spdScale);
                float tSample = _mgTime + dtAhead;
                float rSample = clampf(tSample / 0.55f, 0.0f, 1.0f);
                int cy = (int)(55.0f + sinf(tSample * _m.valueB + _m.valueC) * _m.valueD * rSample);
                int yTop = cy - halfH;
                int yBot = cy + halfH;
                if (yTop < 10) yTop = 10;
                if (yBot > 98) yBot = 98;
                gfx.fillRectBlend50(x, yTop, 4, yBot - yTop, bandCol);
                gfx.fillRect(x, yTop - 1, 4, 2, railCol);
                gfx.fillRect(x, yBot - 1, 4, 2, railCol);
            }

            // Wolf whistling on left!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, _btnDownVisual ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            gfx.fillEllipseShadow(24, 92, 14, 3);
            gfx.drawSpriteFeet(SPR_WOLF, wFr, 24, 92, 1, false);

            // Glowing pitch trail behind the note!
            for (int i = 7; i >= 1; --i) {
                int tx = 84 - i * 5;
                int ty = (int)_m.ey[i];
                gfx.fillCircle(tx, ty, (i < 4) ? 3 : 2, inside ? C_CYAN : C_ORANGE);
            }

            // Floating pitch note orb at x = 84!
            int ny = (int)_m.py;
            gfx.fillCircleBlend50(84, ny, 11, inside ? C_EMERALD : C_RED_BRIGHT);
            gfx.fillCircle(84, ny, 6, inside ? C_GOLD : C_RED_BRIGHT);
            gfx.drawCircle(84, ny, 6, C_WHITE);
            drawMusicNote(gfx, 82, ny + 2, C_WHITE);
            break;
        }

        // -----------------------------------------------------------------
        // 148. MG_U_CLAP_CAMP
        // -----------------------------------------------------------------
        case MG_U_CLAP_CAMP: {
            drawNightForestBg(gfx, 0.0f, C_GOLD);

            // Cozy crackling campfire in bottom-center!
            gfx.fillCircleBlend50(CANVAS_CX, 84, 32, C_AMBER);
            gfx.drawLine(118, 92, 150, 86, C_WOOD_DARK, 4);
            gfx.drawLine(118, 86, 150, 92, C_WOOD, 4);
            int flick = ((int)(_mgTime * 16.0f) & 1) ? 3 : -2;
            gfx.fillTriangle(122, 88, 134 + flick, 68, 146, 88, C_ORANGE);
            gfx.fillTriangle(126, 88, 134 - flick, 73, 142, 88, C_GOLD);
            gfx.fillCircle(134, 84, 4, C_WHITE);

            // Red & Woodcutter clapping by the fire!
            int clapHop = (_m.actionTimer > 0.0f) ? 6 : (int)(fabsf(sinf(_mgTime * 6.0f)) * 2.0f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.6f);
            gfx.fillEllipseShadow(44, 94, 15, 4);
            gfx.fillEllipseShadow(224, 94, 15, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, 44, 94 - clapHop, 2, false);
            gfx.drawSpriteFeet(SPR_WOODCUTTER, wFr, 224, 94 - clapHop, 2, true);

            // Target clap ring centered above fire at (134, 46)
            bool anyHot = false;
            for (int i = 0; i < 3; ++i) {
                if (_m.eAlive[i] && fabsf(_m.ex[i] - 18.0f) <= _m.valueB) { anyHot = true; break; }
            }
            uint16_t tgtCol = (_m.timerB > 0.0f) ? C_RED_BRIGHT :
                              ((_m.actionTimer > 0.0f || anyHot) ? C_EMERALD : C_WHITE);
            if (anyHot) gfx.fillCircleBlend50(CANVAS_CX, 46, 18, C_EMERALD);
            gfx.drawRingThick(CANVAS_CX, 46, 18, 2, tgtCol);
            gfx.drawCircle(CANVAS_CX, 46, 18 + (int)_m.valueB, rgb565BE(110, 120, 145));
            gfx.drawCircle(CANVAS_CX, 46, 18 - (int)_m.valueB, rgb565BE(110, 120, 145));

            // Shrinking bright gold clapping rings!
            for (int i = 0; i < 3; ++i) {
                if (!_m.eAlive[i]) continue;
                int r = (int)_m.ex[i];
                if (r > 56 || r < 4) continue;
                bool hot = fabsf(_m.ex[i] - 18.0f) <= _m.valueB;
                gfx.drawRingThick(CANVAS_CX, 46, r, hot ? 3 : 2, hot ? C_WHITE : C_GOLD);
            }

            if (_m.actionTimer > 0.0f) {
                gfx.drawTextOutlinedCentered(CANVAS_CX, 40, "CLAP!", C_GOLD, C_OUTLINE, 1);
            }

            // 3 musical clap stars at top
            for (int i = 0; i < 3; ++i) {
                int sx = 114 + i * 20;
                bool hit = (i < _m.count);
                gfx.fillCircle(sx, 14, 5, hit ? C_GOLD : C_STONE_DK);
                gfx.drawCircle(sx, 14, 5, hit ? C_WHITE : C_STONE);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 149. MG_U_BELL_TOWER
        // -----------------------------------------------------------------
        case MG_U_BELL_TOWER: {
            MgScenes::drawBg(gfx, BG_CHAPEL_GLASS, _mgTime);

            // Stone grandfather clock housing frame
            gfx.fillRoundedRect(74, 8, 120, 92, C_WOOD_DARK);
            gfx.fillRect(82, 14, 104, 80, rgb565BE(22, 16, 36));
            gfx.drawRect(74, 8, 120, 92, C_GOLD);

            // Rotating brass clockwork gears inside casing!
            int gx0 = 104, gy0 = 42, gx1 = 164, gy1 = 44;
            gfx.drawCircle(gx0, gy0, 12, C_AMBER);
            gfx.drawCircle(gx1, gy1, 10, C_AMBER);
            for (int k = 0; k < 6; ++k) {
                float a = _mgTime * 1.4f + k * 1.0472f;
                gfx.drawLine(gx0, gy0, gx0 + (int)(cosf(a) * 14.0f), gy0 + (int)(sinf(a) * 14.0f), C_GOLD, 1);
                gfx.drawLine(gx1, gy1, gx1 + (int)(cosf(-a) * 12.0f), gy1 + (int)(sinf(-a) * 12.0f), C_GOLD, 1);
            }

            // Top Roman XII midnight plaque!
            bool atMidnight = fabsf(_m.valueD) <= _m.valueC;
            gfx.fillRoundedRect(108, 10, 52, 16, atMidnight ? C_EMERALD : C_NIGHT);
            gfx.drawRect(108, 10, 52, 16, C_GOLD);
            gfx.drawTextOutlinedCentered(CANVAS_CX, 14, "XII", atMidnight ? C_WHITE : C_GOLD, C_OUTLINE, 1);

            // Bottom dead-center golden target bracket showing exact legal zone!
            int pivotX = CANVAS_CX, pivotY = 24, len = 58;
            int zoneHalf = (int)(sinf(_m.valueC) * (float)len);
            gfx.fillRectBlend50(pivotX - zoneHalf, 72, zoneHalf * 2, 18, atMidnight ? C_EMERALD : C_GOLD);
            gfx.drawVLine(pivotX, 68, 24, atMidnight ? C_WHITE : C_GOLD);
            gfx.drawVLine(pivotX - zoneHalf, 74, 14, C_GOLD);
            gfx.drawVLine(pivotX + zoneHalf, 74, 14, C_GOLD);

            // Swinging brass pendulum rod & gleaming bob!
            int bx = pivotX + (int)(sinf(_m.valueD) * (float)len);
            int by = pivotY + (int)(cosf(_m.valueD) * (float)len);
            gfx.drawLine(pivotX, pivotY, bx, by, C_OUTLINE, 5);
            gfx.drawLine(pivotX, pivotY, bx, by, C_GOLD, 3);
            gfx.drawLine(pivotX, pivotY, bx, by, C_WHITE, 1);
            if (atMidnight) gfx.fillCircleBlend50(bx, by, 15, C_EMERALD);
            gfx.fillCircle(bx, by, 10, atMidnight ? C_EMERALD : C_GOLD);
            gfx.drawRingThick(bx, by, 10, 2, C_AMBER);
            gfx.drawCircle(bx, by, 10, C_OUTLINE);
            gfx.fillCircle(bx - 3, by - 3, 3, C_WHITE);
            // Pivot jewel
            gfx.fillCircle(pivotX, pivotY, 4, C_GOLD);
            gfx.drawCircle(pivotX, pivotY, 4, C_OUTLINE);

            // Chime shockwave on win!
            if (_outcome == Outcome::WON) {
                int sr = 14 + (int)(_outcomeTime * 68.0f);
                gfx.drawRingThick(CANVAS_CX, 80, sr, 2, C_GOLD);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 150. MG_U_RECORD_STOP
        // -----------------------------------------------------------------
        case MG_U_RECORD_STOP: {
            MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);

            // Red grooving on the left!
            int bob = (int)(fabsf(sinf(_mgTime * 8.0f)) * 3.0f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 2.0f);
            gfx.fillEllipseShadow(34, 94, 14, 3);
            gfx.drawSpriteFeet(SPR_RED, rFr, 34, 94 - bob, 2, false);

            // Giant spinning woodland vinyl stump platter!
            int cx = 128, cy = 54, R = 39;
            bool inGold = (musicAngleDiff(_m.valueA, 0.0f) <= _m.valueC);
            gfx.fillCircle(cx, cy, R + 4, C_WOOD_DARK);
            gfx.drawRingThick(cx, cy, R + 3, 2, inGold ? C_EMERALD : C_AMBER);
            gfx.fillCircle(cx, cy, R, rgb565BE(26, 22, 32));
            // Concentric spinning tree-ring vinyl grooves
            gfx.drawCircle(cx, cy, 32, rgb565BE(46, 42, 58));
            gfx.drawCircle(cx, cy, 24, rgb565BE(46, 42, 58));
            gfx.drawCircle(cx, cy, 17, rgb565BE(46, 42, 58));

            // Spinning GOLDEN SONG GROOVE WEDGE (4 smooth sub-triangles)
            for (int s = 0; s < 4; ++s) {
                float a0 = (_m.valueA - _m.valueC) + (2.0f * _m.valueC) * ((float)s / 4.0f);
                float a1 = (_m.valueA - _m.valueC) + (2.0f * _m.valueC) * ((float)(s + 1) / 4.0f);
                int x1 = cx + (int)(cosf(a0) * R), y1 = cy + (int)(sinf(a0) * R);
                int x2 = cx + (int)(cosf(a1) * R), y2 = cy + (int)(sinf(a1) * R);
                gfx.fillTriangle(cx, cy, x1, y1, x2, y2, inGold ? C_EMERALD : C_GOLD);
            }
            // Musical icon in golden wedge
            int mx = cx + (int)(cosf(_m.valueA) * 25.0f);
            int my = cy + (int)(sinf(_m.valueA) * 25.0f);
            gfx.fillCircle(mx, my, 3, C_WHITE);

            // Center crimson record label & brass spindle
            gfx.fillCircle(cx, cy, 12, C_CRIMSON);
            gfx.drawCircle(cx, cy, 12, C_GOLD);
            gfx.fillCircle(cx, cy, 3, C_GOLD);

            // Wooden phonograph tonearm & needle on right pointing onto angle = 0 (cx + R, cy)!
            gfx.fillRoundedRect(204, 18, 22, 22, C_WOOD_DARK);
            gfx.drawRect(204, 18, 22, 22, C_GOLD);
            gfx.fillCircle(215, 29, 6, C_GOLD);
            int tipX = cx + R - (_m.step == 1 ? 6 : 2);
            int tipY = cy;
            gfx.drawLine(215, 29, 200, 56, C_STONE, 4);
            gfx.drawLine(200, 56, tipX, tipY, C_GOLD, 3);
            gfx.fillCircle(tipX, tipY, 4, inGold ? C_EMERALD : C_RED_BRIGHT);
            gfx.drawCircle(tipX, tipY, 4, C_WHITE);
            if (inGold && _m.step == 0) {
                gfx.drawTextOutlined(182, 68, "DROP!", C_EMERALD, C_OUTLINE, 1);
            }
            break;
        }

        // -----------------------------------------------------------------
        // 151. MG_U_ECHO_CAVE
        // -----------------------------------------------------------------
        case MG_U_ECHO_CAVE: {
            // Deep bioluminescent crystal cavern backdrop
            gfx.fillGradientV(0, 106, 8, 12, 30, 16, 26, 52);
            // Ceiling stalactites
            for (int x = 14; x < 244; x += 34) {
                int h = 14 + ((x * 3) % 14);
                gfx.fillTriangle(x - 8, 0, x, h, x + 8, 0, C_STONE_DK);
            }
            // Cavern floor
            gfx.fillRect(0, 90, CANVAS_W, 16, C_STONE_DK);
            gfx.drawHLine(0, 90, CANVAS_W, C_TEAL);

            // Glowing crystal wall on right (x = 240..268)
            uint16_t wallCol = (_m.timerA > 0.0f) ? C_CYAN : C_STONE;
            gfx.fillRect(242, 0, 26, 106, C_STONE_DK);
            gfx.drawVLine(242, 0, 106, wallCol);
            // Crystal shards embedded in right wall
            gfx.fillTriangle(242, 34, 228, 44, 242, 52, (_m.timerA > 0.0f) ? C_WHITE : C_TEAL);
            gfx.fillTriangle(242, 56, 226, 62, 242, 72, (_m.timerA > 0.0f) ? C_GOLD : C_CYAN);
            if (_m.timerA > 0.0f) {
                gfx.drawTextOutlined(192, 24, "ECHO!", C_CYAN, C_OUTLINE, 1);
            }

            // Target catch zone around Red (x = 54, y = 56)
            bool inZone = (_m.step == 2 && fabsf(_m.ex[0] - 54.0f) <= _m.valueA);
            if (_m.step == 2) {
                gfx.drawRingThick(54, 56, (int)_m.valueA, inZone ? 2 : 1, inZone ? C_EMERALD : C_TEAL);
                if (inZone) {
                    gfx.fillCircleBlend50(54, 56, (int)_m.valueA, C_EMERALD);
                    gfx.drawTextOutlinedCentered(54, 18, "NOW!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Red standing on left cave ledge!
            AnimId rAnim = (_m.step == 0 || _m.step == 3) ? ANIM_SPECIAL : ANIM_IDLE;
            uint8_t rFr  = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
            gfx.fillEllipseShadow(44, 92, 16, 4);
            gfx.drawSpriteFeet(SPR_RED, rFr, 44, 92, 2, false);
            if (_m.step == 0) {
                gfx.drawTextOutlined(66, 36, "HEY!!", C_CYAN, C_OUTLINE, 1);
            }

            // Traveling cyan sound ring (outbound -> right, echo -> gold-cyan left!)
            if (_m.step == 1 || _m.step == 2) {
                int rx = (int)_m.ex[0];
                int ry = 56;
                uint16_t ringCol = (_m.step == 1) ? C_CYAN : (inZone ? C_EMERALD : C_GOLD);
                gfx.fillCircleBlend50(rx, ry, 14, ringCol);
                gfx.drawRingThick(rx, ry, 13, 2, ringCol);
                gfx.drawRingThick(rx, ry, 7,  2, C_WHITE);
                // Directional sound-wave chevrons
                int dir = (_m.step == 1) ? 1 : -1;
                gfx.drawLine(rx - dir * 18, ry - 8, rx - dir * 13, ry, ringCol, 2);
                gfx.drawLine(rx - dir * 13, ry, rx - dir * 18, ry + 8, ringCol, 2);
            }
            break;
        }

        default: break;
    }
}
