#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>

// =========================================================================
//   PACK 12: DEEP LANTERN WOODS (IDs 104..115 -> 12 Microgames)
// =========================================================================

static inline float mossHillY(float x) {
    return 70.0f + (x - 40.0f) * 0.10f;
}

bool RedWareGame::initStageWoods2() {
    switch (_curMg) {
        // ---- 104. MG_D_ACORN_CATCH ----
        case MG_D_ACORN_CATCH: {
            _cmdText       = "CATCH ACORNS!";
            _hintText      = "TAP ACORN! SKIP THORN!";
            _m.targetCount = 2; // catch 2 golden acorns
            int thornCnt   = (_diffLevel == 1) ? 1 : 2;
            int total      = _m.targetCount + thornCnt; // 3 or 4 (<= 8)
            _m.step        = total;
            _m.count       = 0;

            for (int i = 0; i < total; ++i) {
                _m.eType[i]  = (i < _m.targetCount) ? 1u : 0u; // 1=golden acorn, 0=dark thorn
                _m.eAlive[i] = true;
            }
            for (int i = total - 1; i > 0; --i) {
                int j = (int)(esp_random() % (uint32_t)(i + 1));
                uint8_t tmp  = _m.eType[i];
                _m.eType[i]  = _m.eType[j];
                _m.eType[j]  = tmp;
            }

            float spd     = (64.0f + (_diffLevel - 1) * 13.0f) * (0.80f + 0.20f * _speedMult);
            float spacing = 58.0f;
            _m.valueA     = spd;
            for (int i = 0; i < total; ++i) {
                _m.ex[i] = (float)CANVAS_CX;
                _m.ey[i] = -6.0f - (float)i * spacing;
            }
            float travel   = (86.0f - _m.ey[total - 1]);
            _mgDuration    = travel / spd + 0.65f / _speedMult;
            _m.actionTimer = 0.0f;
            _m.flagA       = false; // basket currently extended
            _m.flagB       = false; // start-hold guard
            return true;
        }

        // ---- 105. MG_D_VINE_SWING ----
        case MG_D_VINE_SWING: {
            _cmdText       = "VINE SWING!";
            _hintText      = "TAP AT FORWARD PEAK!";
            _mgDuration    = 4.1f / _speedMult;
            _m.step        = 0; // 0=swinging, 1=airborne launch
            _m.valueB      = -1.15f; // starts back-left swinging forward!
            _m.valueA      = sinf(_m.valueB) * 1.10f;
            _m.valueC      = (2.55f + (_diffLevel - 1) * 0.36f) * (0.82f + 0.18f * _speedMult);
            _m.valueD      = 0.42f + (_diffLevel - 1) * 0.06f; // min forward launch angle rad
            _m.px          = 110.0f + sinf(_m.valueA) * 58.0f;
            _m.py          = 4.0f   + cosf(_m.valueA) * 58.0f;
            _m.pvx         = 0.0f;
            _m.pvy         = 0.0f;
            _m.flagA       = false; // launched in green peak
            return true;
        }

        // ---- 106. MG_D_FROG_LILY ----
        case MG_D_FROG_LILY: {
            _cmdText       = "HOP LILYPADS!";
            _hintText      = "TAP WHEN PAD IS GREEN!";
            _mgDuration    = 4.7f / (0.84f + 0.16f * _speedMult);
            _m.targetCount = 3;
            _m.count       = 0; // pads cleared (0..3)
            _m.step        = 0; // 0=standing, 1=hopping
            _m.px          = 36.0f;
            _m.py          = 82.0f;
            _m.valueA      = (2.65f + (_diffLevel - 1) * 0.42f) * (0.82f + 0.18f * _speedMult);
            _m.valueB      = -0.15f + (_diffLevel - 1) * 0.14f; // green bob threshold
            float baseP    = randf(0.0f, 3.14f);
            _m.ex[0]       = baseP + 0.2f;
            _m.ex[1]       = baseP + 2.3f;
            _m.ex[2]       = baseP + 4.4f;
            _m.timerA      = 0.0f; // hop progress 0..1
            _m.valueC      = 36.0f; // hop start X
            _m.valueD      = 88.0f; // hop end X
            _m.flagA       = true;  // snapshot whether target pad was green
            return true;
        }

        // ---- 107. MG_D_FIREFLY_JAR ----
        case MG_D_FIREFLY_JAR: {
            _cmdText       = "CATCH 3+!";
            _hintText      = "TAP WHEN 3+ IN JAR!";
            _mgDuration    = 4.1f / _speedMult;
            _m.count       = 0; // live fireflies currently inside jar
            _m.flagA       = false; // lid snapped shut
            _m.valueA      = randf(1.10f, 1.65f) / _speedMult; // guaranteed cluster peak time
            float spd      = (0.86f + (_diffLevel - 1) * 0.16f) * (0.85f + 0.15f * _speedMult);
            _m.valueB      = spd;
            // Per-firefly orbit params: evx = freqX, evy = jitter phase
            static const float FX[5] = { 1.75f, 2.05f, 2.35f, 1.90f, 2.60f };
            static const float JT[5] = { -0.16f, 0.04f, 0.18f, -0.05f, 1.35f };
            for (int i = 0; i < 5; ++i) {
                _m.evx[i]    = FX[i] * spd;
                _m.evy[i]    = JT[i];
                _m.eAlive[i] = true;
                float t0     = -_m.valueA;
                _m.ex[i]     = (float)CANVAS_CX + sinf(_m.evx[i] * t0 + _m.evy[i]) * (72.0f + (float)i * 6.0f);
                _m.ey[i]     = 64.0f + sinf(_m.evx[i] * 0.78f * t0 + _m.evy[i] * 1.4f) * (24.0f + (float)(i & 1) * 8.0f);
            }
            return true;
        }

        // ---- 108. MG_D_BEE_SWARM ----
        case MG_D_BEE_SWARM: {
            _cmdText       = "HOLD TO HIDE!";
            _hintText      = "HOLD WHILE BEES PASS!";
            _mgDuration    = 4.3f / _speedMult;
            _m.step        = 0; // 0=hive buzz warning, 1=swarm sweeping overhead
            _m.timerA      = 0.85f / _speedMult;
            _m.valueA      = 264.0f; // swarm center X
            _m.valueB      = (124.0f + (_diffLevel - 1) * 18.0f) * _speedMult;
            _m.hiding      = false;
            return true;
        }

        // ---- 109. MG_D_LOG_ROLL ----
        case MG_D_LOG_ROLL: {
            _cmdText       = "BALANCE LOG!";
            _hintText      = "HOLD=RIGHT  LET GO=LEFT";
            _mgDuration    = 3.9f / _speedMult;
            _m.valueA      = 0.0f;               // tilt degrees (-36..+36)
            _m.valueB      = randf(-10.0f, 10.0f); // angular vel
            _m.valueC      = -52.0f - (float)_diffLevel * 8.0f; // base leftward roll
            _m.valueD      = 0.0f;               // visual log spin phase
            return true;
        }

        // ---- 110. MG_D_OWL_BLINK ----
        case MG_D_OWL_BLINK: {
            _cmdText       = "DASH ON BLINK!";
            _hintText      = "TAP WHEN EYES CLOSE!";
            _mgDuration    = 4.3f / _speedMult;
            _m.step        = 0; // 0=staring open, 1=blinking closed!
            _m.timerA      = randf(0.85f, 1.55f) / _speedMult;
            _m.valueA      = (0.74f - (_diffLevel - 1) * 0.11f) / (0.78f + 0.22f * _speedMult); // blink duration
            _m.timerB      = 0.0f;
            _m.px          = 36.0f;
            return true;
        }

        // ---- 111. MG_D_CAPE_GLIDE ----
        case MG_D_CAPE_GLIDE: {
            _cmdText       = "GLIDE TO STUMP!";
            _hintText      = "HOLD TO PARACHUTE!";
            _mgDuration    = 4.2f / _speedMult;
            _m.px          = 34.0f;
            _m.py          = 20.0f;
            _m.ex[0]       = randf(138.0f, 186.0f);         // mossy stump center X
            _m.ex[1]       = 28.0f - (_diffLevel - 1) * 4.0f; // stump half-width (28, 24, 20)
            _m.flagA       = false; // parachute open visual
            return true;
        }

        // ---- 112. MG_D_BUSH_SHAKE ----
        case MG_D_BUSH_SHAKE: {
            _cmdText       = "SHAKE BUSH!";
            _hintText      = "MASH TO DROP BERRIES!";
            _mgDuration    = 4.0f / (0.76f + 0.24f * _speedMult);
            _m.targetCount = 8 + (_diffLevel - 1) * 2; // 8, 10, 12 mashes
            _m.count       = 0;
            _m.actionTimer = 0.0f;
            for (int i = 0; i < 8; ++i) _m.eAlive[i] = false;
            return true;
        }

        // ---- 113. MG_D_WOLF_HOWL ----
        case MG_D_WOLF_HOWL: {
            _cmdText       = "HOWL AT MOON!";
            _hintText      = "HOLD TO MATCH RING!";
            _mgDuration    = 4.2f / _speedMult;
            _m.valueA      = 0.14f; // current pitch height 0..1
            _m.valueB      = randf(0.48f, 0.66f); // target moon-ring height
            _m.valueC      = 0.20f - (_diffLevel - 1) * 0.025f; // ring tolerance half-height
            _m.valueD      = 0.0f;  // harmony charge 0..1
            return true;
        }

        // ---- 114. MG_D_SQUIRREL_RACE ----
        case MG_D_SQUIRREL_RACE: {
            _cmdText       = "OUTRUN IT!";
            _hintText      = "MASH TO SPRINT!";
            _mgDuration    = 4.2f / (0.76f + 0.24f * _speedMult);
            _m.px          = 28.0f;
            _m.pvx         = 0.0f;
            _m.ex[0]       = 38.0f; // squirrel starts slightly ahead!
            _m.evx[0]      = (52.0f + (_diffLevel - 1) * 8.0f) * (0.76f + 0.24f * _speedMult);
            _m.valueA      = 21.0f - (_diffLevel - 1) * 1.2f; // Red stride boost per tap
            _m.actionTimer = 0.0f;
            return true;
        }

        // ---- 115. MG_D_MOSS_SLIDE ----
        case MG_D_MOSS_SLIDE: {
            _cmdText       = "LEAP BOULDERS!";
            _hintText      = "TAP TO JUMP OVER!";
            float spdScale = 0.82f + 0.18f * _speedMult;
            _mgDuration    = 4.3f / spdScale;
            _m.px          = 68.0f;
            _m.py          = 0.0f; // height offset above slope (<=0 is up!)
            _m.pvy         = 0.0f;
            _m.onGround    = true;
            _m.count       = 0;    // boulders cleared
            _m.valueA      = (138.0f + (_diffLevel - 1) * 20.0f) * spdScale; // boulder scroll px/s
            float jumpT    = 0.56f / (0.85f + 0.15f * _speedMult);
            float jumpH    = 38.0f;
            _m.valueB      = 8.0f * jumpH / (jumpT * jumpT); // gravity
            _m.valueC      = -4.0f * jumpH / jumpT;          // jump vy0
            float spacing  = 182.0f - (_diffLevel - 1) * 16.0f; // 182, 166, 150
            _m.ex[0]       = 244.0f;
            _m.ex[1]       = 244.0f + spacing;
            _m.eAlive[0]   = true; // not yet counted cleared
            _m.eAlive[1]   = true;
            _m.timerB      = 0.0f; // jump input buffer
            return true;
        }

        default: return false;
    }
}

// =========================================================================
//                             UPDATE DISPATCH
// =========================================================================

void RedWareGame::updateStageWoods2(float dt, const InputState& in) {
    switch (_curMg) {
        // ---- 104. MG_D_ACORN_CATCH ----
        case MG_D_ACORN_CATCH: {
            if (!in.down || _mgTime > 0.14f) _m.flagB = true;
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
            if (in.justPressed && _mgTime > 0.08f) _m.actionTimer = 0.24f;

            bool basketOut = (_m.actionTimer > 0.0f) || (in.down && _m.flagB);
            _m.flagA       = basketOut;

            for (int i = 0; i < _m.step; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.ey[i] += _m.valueA * dt;

                if (_m.eType[i] == 1u) {
                    // Golden acorn!
                    if (basketOut && _m.ey[i] >= 58.0f && _m.ey[i] <= 84.0f) {
                        _m.eAlive[i] = false;
                        _m.count++;
                        addShake(2.4f);
                        spawnBurst((float)CANVAS_CX, 74.0f, 16, C_GOLD, C_AMBER, 32.0f, 110.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.06f);
                            resolveOutcome(true, "GOLDEN NUTS!");
                            return;
                        }
                    } else if (_m.ey[i] > 92.0f) {
                        spawnBurst((float)CANVAS_CX, 92.0f, 12, C_AMBER, C_WOOD, 25.0f, 80.0f, true, 1);
                        resolveOutcome(false, "DROPPED ONE!");
                        return;
                    }
                } else {
                    // Dark prickly thorn!
                    if (basketOut && _m.ey[i] >= 64.0f && _m.ey[i] <= 80.0f) {
                        addShake(5.0f);
                        spawnBurst((float)CANVAS_CX, 74.0f, 22, C_VIOLET, C_CRIMSON, 40.0f, 125.0f, true, 2);
                        resolveOutcome(false, "THORN PRICK!");
                        return;
                    } else if (_m.ey[i] > 96.0f) {
                        _m.eAlive[i] = false; // safely dodged!
                    }
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // ---- 105. MG_D_VINE_SWING ----
        case MG_D_VINE_SWING: {
            if (_m.step == 0) {
                _m.valueB += _m.valueC * dt;
                _m.valueA  = sinf(_m.valueB) * 1.10f;
                _m.px      = 110.0f + sinf(_m.valueA) * 58.0f;
                _m.py      = 4.0f   + cosf(_m.valueA) * 58.0f;

                if (in.justPressed && _mgTime > 0.16f) {
                    _m.step    = 1;
                    bool sweet = (_m.valueA >= _m.valueD && cosf(_m.valueB) >= -0.45f);
                    _m.flagA   = sweet;
                    float g    = 360.0f;
                    if (sweet) {
                        // Clean ballistic arc right onto the far mossy ledge (220, 70)!
                        float T = 0.50f / (0.85f + 0.15f * _speedMult);
                        _m.pvx  = (220.0f - _m.px) / T;
                        _m.pvy  = (70.0f - _m.py - 0.5f * g * T * T) / T;
                        addShake(2.2f);
                        spawnBurst(_m.px, _m.py, 14, C_EMERALD, C_GOLD, 28.0f, 95.0f, true, 2);
                    } else {
                        // Short / backwards tumble straight toward the briar pit!
                        float targetX = clampf(_m.px + cosf(_m.valueB) * 56.0f, 76.0f, 158.0f);
                        float T       = 0.44f / (0.85f + 0.15f * _speedMult);
                        _m.pvx        = (targetX - _m.px) / T;
                        _m.pvy        = (90.0f - _m.py - 0.5f * g * T * T) / T;
                    }
                }
            } else {
                _m.pvy += 360.0f * dt;
                _m.px  += _m.pvx * dt;
                _m.py  += _m.pvy * dt;

                if (_m.flagA && _m.px >= 184.0f && _m.py >= 68.0f && _m.pvy > 0.0f) {
                    _m.py = 70.0f;
                    addHitstop(0.06f);
                    addShake(2.8f);
                    spawnBurst(_m.px, 70.0f, 24, C_EMERALD, C_GOLD, 40.0f, 125.0f, true, 2);
                    resolveOutcome(true, "VINE ACE!!");
                    return;
                }
                if (_m.py >= 89.0f) {
                    spawnBurst(_m.px, 88.0f, 24, C_CRIMSON, C_VIOLET, 40.0f, 130.0f, true, 2);
                    resolveOutcome(false, "BRIAR PIT!!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                if (_m.step == 0) resolveOutcome(false, "STILL SWINGIN!");
                else if (_mgTime >= _mgDuration + 0.55f) resolveOutcome(_m.flagA, _m.flagA ? "VINE ACE!!" : "BRIAR PIT!!");
            }
            break;
        }

        // ---- 106. MG_D_FROG_LILY ----
        case MG_D_FROG_LILY: {
            static const float PAD_X[3] = { 88.0f, 136.0f, 184.0f };

            if (_m.step == 0) {
                if (in.justPressed && _mgTime > 0.14f) {
                    float bob  = sinf(_mgTime * _m.valueA + _m.ex[_m.count]);
                    _m.flagA   = (bob > _m.valueB);
                    _m.step    = 1;
                    _m.timerA  = 0.0f;
                    _m.valueC  = _m.px;
                    _m.valueD  = PAD_X[_m.count];
                }
            } else {
                _m.timerA += dt * (6.2f * (0.85f + 0.15f * _speedMult));
                float t    = clampf(_m.timerA, 0.0f, 1.0f);
                _m.px      = _m.valueC + (_m.valueD - _m.valueC) * t;
                _m.py      = 82.0f - sinf(t * 3.141593f) * 26.0f;

                if (_m.timerA >= 1.0f) {
                    _m.px   = _m.valueD;
                    _m.py   = 82.0f;
                    _m.step = 0;
                    if (_m.flagA) {
                        _m.count++;
                        addShake(2.2f);
                        spawnBurst(_m.px, 82.0f, 14, C_EMERALD, C_CYAN, 28.0f, 95.0f, true, 2);
                        if (_m.count >= _m.targetCount) {
                            addHitstop(0.06f);
                            resolveOutcome(true, "DRY FEET!!");
                            return;
                        }
                    } else {
                        spawnBurst(_m.px, 84.0f, 26, C_CYAN, C_WHITE, 40.0f, 130.0f, true, 2);
                        resolveOutcome(false, "SPLASHED!!");
                        return;
                    }
                }
            }

            if (_mgTime >= _mgDuration && !(_m.step == 1 && _m.flagA && _m.count == _m.targetCount - 1)) {
                resolveOutcome(false, "POND STUCK!");
            }
            break;
        }

        // ---- 107. MG_D_FIREFLY_JAR ----
        case MG_D_FIREFLY_JAR: {
            if (!_m.flagA) {
                int inside = 0;
                float relT = _mgTime - _m.valueA;
                for (int i = 0; i < 5; ++i) {
                    float ax = 72.0f + (float)i * 6.0f;
                    float ay = 24.0f + (float)(i & 1) * 8.0f;
                    _m.ex[i] = (float)CANVAS_CX + sinf(_m.evx[i] * relT + _m.evy[i]) * ax;
                    _m.ey[i] = 64.0f + sinf(_m.evx[i] * 0.78f * relT + _m.evy[i] * 1.4f) * ay;
                    if (_m.ex[i] >= 102.0f && _m.ex[i] <= 166.0f &&
                        _m.ey[i] >= 36.0f  && _m.ey[i] <= 92.0f) {
                        inside++;
                    }
                }
                _m.count = inside;

                if (in.justPressed && _mgTime > 0.16f) {
                    _m.flagA = true;
                    addShake(3.0f);
                    if (_m.count >= 3) {
                        addHitstop(0.07f);
                        spawnBurst((float)CANVAS_CX, 60.0f, 28, C_GOLD, C_CYAN, 40.0f, 135.0f, false, 2);
                        resolveOutcome(true, "LANTERN LIT!");
                    } else {
                        spawnBurst((float)CANVAS_CX, 38.0f, 12, C_STONE, C_WHITE, 25.0f, 80.0f, true, 1);
                        resolveOutcome(false, "NEED 3+!!");
                    }
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "FLEW AWAY!");
            break;
        }

        // ---- 108. MG_D_BEE_SWARM ----
        case MG_D_BEE_SWARM: {
            _m.hiding = in.down;

            if (_m.step == 0) {
                _m.timerA -= dt;
                if ((esp_random() % 5) == 0) {
                    spawnBurst(226.0f + randf(-8.0f, 8.0f), 32.0f, 1, C_GOLD, C_ORANGE, 12.0f, 38.0f, false, 1);
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1;
                    _m.valueA = 258.0f;
                    addShake(2.6f);
                }
            } else {
                _m.valueA -= _m.valueB * dt;

                // Danger window while swarm sweeps over Red (at x=76)!
                if (_m.valueA >= 32.0f && _m.valueA <= 130.0f) {
                    if (!in.down) {
                        addShake(5.5f);
                        spawnBurst(76.0f, 64.0f, 26, C_GOLD, C_RED_BRIGHT, 45.0f, 140.0f, true, 2);
                        resolveOutcome(false, "STUNG! OUCH!");
                        return;
                    }
                }

                if (_m.valueA <= -24.0f) {
                    addHitstop(0.06f);
                    spawnBurst(76.0f, 76.0f, 22, C_EMERALD, C_GOLD, 35.0f, 115.0f, true, 2);
                    resolveOutcome(true, "SAFE & SOUND!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) {
                resolveOutcome(true, "SAFE & SOUND!");
            }
            break;
        }

        // ---- 109. MG_D_LOG_ROLL ----
        case MG_D_LOG_ROLL: {
            float wave = sinf(_mgTime * 3.8f) * (14.0f + (float)_diffLevel * 5.0f);
            float acc  = in.down ? (116.0f + (float)_diffLevel * 14.0f) : _m.valueC;
            _m.valueB += (acc + wave) * dt;
            _m.valueB *= clampf(1.0f - 1.55f * dt, 0.2f, 1.0f);
            _m.valueA += _m.valueB * dt;
            _m.valueD += (5.0f + _m.valueB * 0.08f) * dt;

            if ((esp_random() % 4) == 0) {
                spawnBurst((float)CANVAS_CX + randf(-30.0f, 30.0f), 88.0f, 1, C_CYAN, C_WHITE, 12.0f, 36.0f, false, 1);
            }

            if (fabsf(_m.valueA) > 35.0f) {
                float sx = (float)CANVAS_CX + (_m.valueA > 0.0f ? 26.0f : -26.0f);
                spawnBurst(sx, 86.0f, 28, C_CYAN, C_WHITE, 45.0f, 140.0f, true, 2);
                resolveOutcome(false, "SPLASHED!!");
                return;
            }

            if (_mgTime >= _mgDuration) {
                addHitstop(0.06f);
                spawnBurst((float)CANVAS_CX, 64.0f, 24, C_GOLD, C_EMERALD, 38.0f, 125.0f, true, 2);
                resolveOutcome(true, "LOG PRO!!");
                return;
            }
            break;
        }

        // ---- 110. MG_D_OWL_BLINK ----
        case MG_D_OWL_BLINK: {
            if (_m.step == 0) {
                _m.timerA -= dt;
                if (in.justPressed && _mgTime > 0.18f) {
                    addShake(5.0f);
                    spawnBurst((float)CANVAS_CX, 46.0f, 22, C_RED_BRIGHT, C_GOLD, 40.0f, 130.0f, false, 2);
                    resolveOutcome(false, "SPOTTED!!");
                    return;
                }
                if (_m.timerA <= 0.0f) {
                    _m.step   = 1; // BLINK!
                    _m.timerB = 0.0f;
                }
            } else {
                _m.timerB += dt;
                if (in.justPressed) {
                    _m.px = 232.0f;
                    addHitstop(0.07f);
                    addShake(3.2f);
                    spawnBurst(134.0f, 84.0f, 24, C_CRIMSON, C_GOLD, 45.0f, 140.0f, false, 2);
                    resolveOutcome(true, "SNUCK PAST!");
                    return;
                }
                if (_m.timerB >= _m.valueA) {
                    _m.step   = 0; // Owl opens eyes again!
                    _m.timerA = randf(0.60f, 1.05f) / _speedMult;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // ---- 111. MG_D_CAPE_GLIDE ----
        case MG_D_CAPE_GLIDE: {
            _m.flagA = in.down;
            float vx = (in.down ? 84.0f : 36.0f) * _speedMult;
            float vy = (in.down ? 26.0f : 72.0f) * _speedMult;
            _m.px   += vx * dt;
            _m.py   += vy * dt;

            if (in.down && (esp_random() % 4) == 0) {
                spawnBurst(_m.px - 8.0f, _m.py - 8.0f, 1, C_CRIMSON, C_WHITE, 12.0f, 34.0f, false, 1);
            }

            if (_m.py >= 84.0f) {
                _m.py = 84.0f;
                if (fabsf(_m.px - _m.ex[0]) <= _m.ex[1]) {
                    addHitstop(0.06f);
                    addShake(2.6f);
                    spawnBurst(_m.px, 84.0f, 24, C_EMERALD, C_GOLD, 38.0f, 125.0f, true, 2);
                    resolveOutcome(true, "SOFT LANDING!");
                } else {
                    spawnBurst(_m.px, 86.0f, 22, C_CRIMSON, C_VIOLET, 35.0f, 115.0f, true, 2);
                    resolveOutcome(false, (_m.px < _m.ex[0]) ? "TOO SHORT!" : "OVERSHOT!!");
                }
                return;
            }

            if (_m.px > 264.0f) {
                resolveOutcome(false, "BLEW AWAY!");
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // ---- 112. MG_D_BUSH_SHAKE ----
        case MG_D_BUSH_SHAKE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            // Update falling shaken berries into basket
            for (int i = 0; i < 8; ++i) {
                if (!_m.eAlive[i]) continue;
                _m.evy[i] += 360.0f * dt;
                _m.ey[i]  += _m.evy[i] * dt;
                if (_m.ey[i] >= 84.0f) {
                    _m.eAlive[i] = false;
                }
            }

            if (in.justPressed && _mgTime > 0.08f) {
                _m.count++;
                _m.actionTimer = 0.14f;
                addShake(2.0f);
                float bx = (float)CANVAS_CX + randf(-34.0f, 34.0f);
                float by = 34.0f + randf(-10.0f, 14.0f);
                spawnBurst(bx, by, 6, C_GRASS_HI, C_RED_BRIGHT, 25.0f, 85.0f, true, 1);

                // Spawn falling berry visual
                for (int i = 0; i < 8; ++i) {
                    if (!_m.eAlive[i]) {
                        _m.eAlive[i] = true;
                        _m.ex[i]     = (float)CANVAS_CX + randf(-22.0f, 22.0f);
                        _m.ey[i]     = by;
                        _m.evy[i]    = 20.0f;
                        break;
                    }
                }

                if (_m.count >= _m.targetCount) {
                    addHitstop(0.07f);
                    spawnBurst((float)CANVAS_CX, 78.0f, 28, C_RED_BRIGHT, C_GOLD, 45.0f, 140.0f, true, 2);
                    resolveOutcome(true, "FULL BASKET!");
                    return;
                }
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "NEED MORE!");
            break;
        }

        // ---- 113. MG_D_WOLF_HOWL ----
        case MG_D_WOLF_HOWL: {
            float spd = (0.88f + 0.12f * _speedMult);
            if (in.down) {
                _m.valueA += 0.90f * spd * dt;
            } else {
                _m.valueA -= 0.70f * spd * dt;
            }
            _m.valueA = clampf(_m.valueA, 0.05f, 0.95f);

            float targetH = _m.valueB;
            if (_diffLevel == 3) {
                targetH += sinf(_mgTime * 2.8f) * 0.08f;
            }

            bool inRing = (fabsf(_m.valueA - targetH) <= _m.valueC);
            if (inRing) {
                float fillRate = (0.72f - (_diffLevel - 1) * 0.06f) * _speedMult;
                _m.valueD     += fillRate * dt;
                if ((esp_random() % 3) == 0) {
                    float ry = 84.0f - targetH * 62.0f;
                    spawnBurst(198.0f + randf(-12.0f, 12.0f), ry, 1, C_GOLD, C_CYAN, 16.0f, 48.0f, false, 1);
                }
                if (_m.valueD >= 1.0f) {
                    _m.valueD = 1.0f;
                    addHitstop(0.07f);
                    spawnBurst(198.0f, 44.0f, 28, C_GOLD, C_CYAN, 45.0f, 145.0f, false, 2);
                    resolveOutcome(true, "AWOOOOO!!");
                    return;
                }
            } else {
                _m.valueD = clampf(_m.valueD - 0.10f * dt, 0.0f, 1.0f);
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "VOICE CRACK!");
            break;
        }

        // ---- 114. MG_D_SQUIRREL_RACE ----
        case MG_D_SQUIRREL_RACE: {
            if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

            // Squirrel dashes steadily toward finish acorn (x=232)!
            _m.ex[0] += _m.evx[0] * dt;
            if ((esp_random() % 5) == 0) {
                spawnBurst(_m.ex[0] - 8.0f, 56.0f, 1, C_CREAM, C_AMBER, 12.0f, 34.0f, false, 1);
            }

            // Smooth burst velocity decay for Red
            _m.px  += _m.pvx * dt;
            _m.pvx *= clampf(1.0f - 8.5f * dt, 0.1f, 1.0f);

            if (in.justPressed && _mgTime > 0.08f) {
                _m.actionTimer = 0.14f;
                _m.px         += _m.valueA * 0.55f;
                _m.pvx         = _m.valueA * 4.2f;
                addShake(1.4f);
                spawnBurst(_m.px - 10.0f, 90.0f, 4, C_CREAM, C_GOLD, 18.0f, 58.0f, false, 1);
            }

            if (_m.px >= 228.0f) {
                addHitstop(0.07f);
                spawnBurst(232.0f, 70.0f, 28, C_GOLD, C_EMERALD, 45.0f, 140.0f, true, 2);
                resolveOutcome(true, "SPEED DEMON!");
                return;
            }
            if (_m.ex[0] >= 228.0f) {
                spawnBurst(232.0f, 52.0f, 20, C_AMBER, C_CRIMSON, 35.0f, 115.0f, true, 2);
                resolveOutcome(false, "OUTRUN!!");
                return;
            }
            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        // ---- 115. MG_D_MOSS_SLIDE ----
        case MG_D_MOSS_SLIDE: {
            if (_m.timerB > 0.0f) _m.timerB -= dt;
            if (in.justPressed && _mgTime > 0.10f) _m.timerB = 0.11f;

            // Execute buffered jump on ground!
            if (_m.onGround && _m.timerB > 0.0f) {
                _m.onGround = false;
                _m.pvy      = _m.valueC;
                _m.timerB   = 0.0f;
                addShake(1.8f);
                spawnBurst(_m.px - 6.0f, mossHillY(_m.px), 10, C_GRASS_HI, C_GOLD, 22.0f, 74.0f, true, 1);
            }

            if (!_m.onGround) {
                _m.pvy += _m.valueB * dt;
                _m.py  += _m.pvy * dt;
                if (_m.py >= 0.0f) {
                    _m.py       = 0.0f;
                    _m.pvy      = 0.0f;
                    _m.onGround = true;
                    spawnBurst(_m.px, mossHillY(_m.px), 8, C_GRASS, C_CREAM, 18.0f, 58.0f, true, 1);
                }
            } else if ((esp_random() % 4) == 0) {
                spawnBurst(_m.px - 10.0f, mossHillY(_m.px), 1, C_GRASS_HI, C_EMERALD, 14.0f, 40.0f, false, 1);
            }

            // Scroll 2 mossy boulders up the downhill track toward Red!
            for (int i = 0; i < 2; ++i) {
                _m.ex[i] -= _m.valueA * dt;
                if (fabsf(_m.ex[i] - _m.px) < 13.0f && _m.py > -16.0f) {
                    addShake(5.5f);
                    spawnBurst(_m.px, mossHillY(_m.px) - 8.0f, 26, C_WOOD, C_CRIMSON, 45.0f, 145.0f, true, 2);
                    resolveOutcome(false, "WIPEOUT!!");
                    return;
                }
                if (_m.eAlive[i] && _m.ex[i] < _m.px - 18.0f) {
                    _m.eAlive[i] = false;
                    _m.count++;
                }
            }

            if (_m.count >= 2 && _m.ex[1] < 32.0f) {
                addHitstop(0.06f);
                spawnBurst(_m.px + 12.0f, mossHillY(_m.px) - 10.0f, 24, C_EMERALD, C_GOLD, 40.0f, 125.0f, true, 2);
                resolveOutcome(true, "SLED MASTER!");
                return;
            }

            if (_mgTime >= _mgDuration) resolveOutcome(false, "TOO SLOW!");
            break;
        }

        default: break;
    }
}

// =========================================================================
//                             RENDER DISPATCH
// =========================================================================

void RedWareGame::renderStageWoods2(GfxCanvas& gfx) {
    switch (_curMg) {
        // ---- 104. MG_D_ACORN_CATCH ----
        case MG_D_ACORN_CATCH: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            // Lush oak branch canopy across top
            gfx.fillRect(0, 0, CANVAS_W, 10, C_PINE);
            for (int x = 10; x < CANVAS_W; x += 28) {
                gfx.fillCircle(x, 8, 12, (x & 32) ? C_GRASS : C_PINE);
            }

            // Dotted drop lane + glowing catch zone at (134, 74)
            gfx.drawDottedLine(CANVAS_CX, 16, CANVAS_CX, 90, C_CREAM, 5);
            gfx.drawRingThick(CANVAS_CX, 74, 15, _m.flagA ? 2 : 1, _m.flagA ? C_EMERALD : C_GOLD);

            // Red standing left of chute, thrusting wicker basket out when active!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.flagA ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 84, 94, 2, false);

            int bkx = _m.flagA ? CANVAS_CX : 104;
            int bky = 74;
            gfx.drawLine(92, 74, bkx - 12, bky, C_CRIMSON, 3); // outstretched arm/cloak
            gfx.fillRoundedRect(bkx - 14, bky - 5, 28, 13, C_AMBER);
            gfx.drawRect(bkx - 14, bky - 5, 28, 13, C_WOOD_DARK);
            for (int gx = bkx - 8; gx <= bkx + 8; gx += 6) {
                gfx.drawVLine(gx, bky - 4, 11, C_WOOD_DARK);
            }
            for (int c = 0; c < _m.count; ++c) {
                gfx.fillCircle(bkx - 4 + c * 8, bky - 5, 3, C_GOLD);
            }

            // Falling golden acorns & dark prickly thorns!
            for (int i = 0; i < _m.step; ++i) {
                if (!_m.eAlive[i]) continue;
                int ix = (int)_m.ex[i], iy = (int)_m.ey[i];
                if (iy < -10 || iy > 100) continue;
                if (_m.eType[i] == 1u) {
                    gfx.fillCircleBlend50(ix, iy, 10, C_GOLD);
                    MgScenes::drawAcorn(gfx, ix, iy);
                } else {
                    // Spiky dark violet-black bramble thorn!
                    gfx.fillCircle(ix, iy, 6, C_NIGHT);
                    gfx.drawCircle(ix, iy, 6, C_VIOLET);
                    gfx.fillTriangle(ix, iy - 11, ix - 3, iy - 4, ix + 3, iy - 4, C_CRIMSON);
                    gfx.fillTriangle(ix, iy + 11, ix - 3, iy + 4, ix + 3, iy + 4, C_CRIMSON);
                    gfx.fillTriangle(ix - 11, iy, ix - 4, iy - 3, ix - 4, iy + 3, C_CRIMSON);
                    gfx.fillTriangle(ix + 11, iy, ix + 4, iy - 3, ix + 4, iy + 3, C_CRIMSON);
                    gfx.putPixel(ix - 2, iy - 1, C_RED_BRIGHT);
                    gfx.putPixel(ix + 2, iy - 1, C_RED_BRIGHT);
                }
            }

            // Acorn count top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/2", _m.count);
            gfx.drawTextOutlined(226, 6, buf, C_GOLD, C_OUTLINE, 1);
            break;
        }

        // ---- 105. MG_D_VINE_SWING ----
        case MG_D_VINE_SWING: {
            drawNightForestBg(gfx, _mgTime * 12.0f, C_CREAM);

            // Thorny briar chasm along bottom (x=48..184, y=86..105)
            gfx.fillRect(48, 88, 136, 17, C_NIGHT);
            for (int bx = 54; bx < 180; bx += 14) {
                gfx.fillTriangle(bx, 96, bx + 6, 80, bx + 12, 96, C_VIOLET);
                gfx.fillTriangle(bx + 3, 96, bx + 7, 84, bx + 11, 96, C_CRIMSON);
            }

            // Left cliff edge & far mossy landing ledge (x=184..268, y=70..105)
            gfx.fillRect(0, 74, 50, 31, C_WOOD_DARK);
            gfx.fillRect(0, 72, 50, 5, C_GRASS);
            gfx.fillRect(184, 70, 84, 35, C_STONE_DK);
            gfx.fillRect(184, 68, 84, 6, C_EMERALD);
            gfx.drawHLine(184, 68, 84, C_GRASS_HI);
            // Glowing lantern post on far mossy ledge!
            gfx.drawVLine(246, 46, 22, C_WOOD);
            gfx.fillCircleBlend50(246, 44, 10, C_GOLD);
            gfx.fillRect(243, 41, 6, 7, C_GOLD);

            // Forward peak launch ring indicator!
            bool sweet = (_m.step == 0 && _m.valueA >= _m.valueD && cosf(_m.valueB) >= -0.45f);
            int peakX  = 110 + (int)(sinf(0.82f) * 58.0f);
            int peakY  = 4   + (int)(cosf(0.82f) * 58.0f);
            if (_m.step == 0 && _outcome == Outcome::PENDING) {
                gfx.drawRingThick(peakX, peakY, 13, sweet ? 3 : 1, sweet ? C_EMERALD : C_GOLD);
                if (sweet) gfx.drawTextOutlinedCentered(peakX + 8, peakY - 22, "JUMP!", C_EMERALD, C_OUTLINE, 1);
            }

            // Hanging leafy woodland vine!
            int vx = (_m.step == 0) ? (int)_m.px : (110 + (int)(sinf(_m.valueA) * 58.0f));
            int vy = (_m.step == 0) ? (int)_m.py : (4   + (int)(cosf(_m.valueA) * 58.0f));
            gfx.drawLine(110, 0, vx, vy, C_GRASS, 3);
            gfx.drawLine(110, 0, vx, vy, C_GRASS_HI, 1);
            gfx.fillCircle((110 + vx) / 2, vy / 2, 3, C_EMERALD);

            // Red swinging or flying across!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((_m.step == 1) ? ANIM_SPECIAL : ANIM_RUN);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
            gfx.drawSprite(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false,
                           (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            break;
        }

        // ---- 106. MG_D_FROG_LILY ----
        case MG_D_FROG_LILY: {
            // Moonlit deep-forest pond scene!
            gfx.fillGradientV(0, 68, 8, 12, 32, 18, 34, 62);
            gfx.fillCircleBlend50(218, 22, 18, C_CREAM);
            gfx.fillCircle(218, 22, 12, C_CREAM);
            gfx.fillGradientV(68, 105, 12, 48, 86, 8, 24, 52);
            // Shimmering moonlit water ripples
            for (int x = 16; x < 252; x += 34) {
                int rx = x + (int)(sinf(_mgTime * 2.5f + (float)x) * 4.0f);
                gfx.drawHLine(rx, 74 + (x & 12), 14, C_TEAL);
            }
            // Left and right mossy banks
            gfx.fillRoundedRect(-4, 72, 60, 33, C_PINE);
            gfx.fillRect(0, 72, 54, 5, C_GRASS);
            gfx.fillRoundedRect(216, 72, 56, 33, C_PINE);
            gfx.fillRect(218, 72, 50, 5, C_GRASS);

            // 3 bobbing lilypads at x = 88, 136, 184!
            static const int PAD_X[3] = { 88, 136, 184 };
            for (int i = 0; i < 3; ++i) {
                float bob    = sinf(_mgTime * _m.valueA + _m.ex[i]);
                bool isGreen = (bob > _m.valueB);
                int px       = PAD_X[i];
                int py       = 84 - (int)(bob * 5.0f);
                if (isGreen) {
                    // Buoyant bright EMERALD lilypad above water!
                    gfx.fillRoundedRect(px - 17, py - 4, 34, 9, C_EMERALD);
                    gfx.drawRect(px - 17, py - 4, 34, 9, C_GRASS_HI);
                    gfx.fillTriangle(px + 10, py, px + 17, py - 3, px + 17, py + 3, rgb565BE(12, 48, 86)); // notch
                    // Cute pink lotus bud on side
                    gfx.fillCircle(px - 10, py - 5, 3, C_PINK);
                } else {
                    // Submerged dark pad with blue ripple rings!
                    gfx.drawHLine(px - 16, 86, 32, C_CYAN);
                    gfx.fillRoundedRect(px - 13, 87, 26, 5, C_PINE);
                    gfx.drawHLine(px - 10, 91, 20, C_TEAL);
                }
                // Highlight next target lilypad!
                if (i == _m.count && _m.step == 0 && _outcome == Outcome::PENDING) {
                    uint16_t aCol = isGreen ? C_EMERALD : C_RED_BRIGHT;
                    gfx.fillTriangle(px, 60, px - 5, 52, px + 5, 52, aCol);
                    if (isGreen) gfx.drawTextOutlinedCentered(px, 40, "HOP!", C_EMERALD, C_OUTLINE, 1);
                }
            }

            // Cute tiny green frog sitting on far bank cheering Red!
            gfx.fillCircle(236, 68, 5, C_EMERALD);
            gfx.fillCircle(234, 63, 2, C_WHITE);
            gfx.fillCircle(238, 63, 2, C_WHITE);
            gfx.putPixel(234, 63, C_BLACK);
            gfx.putPixel(238, 63, C_BLACK);

            // Red hopping across!
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((_m.step == 1) ? ANIM_SPECIAL : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CYAN : TINT_NONE);

            // Pad progress top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/3", _m.count);
            gfx.drawTextOutlined(226, 6, buf, C_EMERALD, C_OUTLINE, 1);
            break;
        }

        // ---- 107. MG_D_FIREFLY_JAR ----
        case MG_D_FIREFLY_JAR: {
            drawNightForestBg(gfx, _mgTime * 6.0f, C_CREAM);

            // Red watching eagerly on left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.5f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 42, 94, 2, false);

            // Giant crystal mason jar centered at (134, 64), x=102..166, y=36..92!
            bool ready = (_m.count >= 3);
            if (ready || _outcome == Outcome::WON) {
                gfx.fillRectBlend50(104, 38, 60, 52, C_GOLD);
            } else {
                gfx.fillRectBlend50(104, 38, 60, 52, C_NIGHT);
            }
            // Glass rim & bright reflection streaks
            gfx.drawRect(102, 36, 64, 56, ready ? C_EMERALD : C_CYAN);
            gfx.drawRect(103, 37, 62, 54, C_WHITE);
            gfx.drawVLine(108, 42, 42, C_WHITE);
            gfx.drawVLine(110, 44, 22, C_CYAN);
            // Jar neck collar
            gfx.fillRect(108, 32, 52, 5, C_CYAN);
            gfx.drawRect(108, 32, 52, 5, C_WHITE);

            // Hovering brass lid (snaps shut on tap!)
            int lidY = _m.flagA ? 28 : 16;
            gfx.fillRoundedRect(104, lidY, 60, 7, C_AMBER);
            gfx.fillRect(108, lidY + 1, 52, 2, C_GOLD);
            gfx.drawRect(104, lidY, 60, 7, C_WOOD_DARK);

            // 5 swirling glowing fireflies!
            for (int i = 0; i < 5; ++i) {
                int fx = (int)_m.ex[i], fy = (int)_m.ey[i];
                bool inJar = (fx >= 102 && fx <= 166 && fy >= 36 && fy <= 92);
                gfx.fillCircleBlend50(fx, fy, inJar ? 9 : 7, inJar ? C_GOLD : C_CYAN);
                gfx.fillCircle(fx, fy, 3, inJar ? C_GOLD : C_EMERALD);
                gfx.putPixel(fx, fy, C_WHITE);
                int wingY = (((int)(_mgTime * 36.0f) + i) & 1) ? -3 : 2;
                gfx.drawLine(fx - 4, fy + wingY, fx + 4, fy + wingY, C_WHITE, 1);
            }

            // Live firefly count badge!
            char buf[16];
            if (ready) snprintf(buf, sizeof(buf), "%d/3 TAP!", _m.count);
            else       snprintf(buf, sizeof(buf), "%d/3", _m.count);
            gfx.drawTextOutlinedCentered(CANVAS_CX, 6, buf, ready ? C_EMERALD : C_GOLD, C_OUTLINE, 1);
            break;
        }

        // ---- 108. MG_D_BEE_SWARM ----
        case MG_D_BEE_SWARM: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Oak branch & striped golden beehive upper-right!
            gfx.drawLine(188, 12, 268, 8, C_WOOD_DARK, 6);
            int hiveShake = (_m.step == 0) ? ((((int)(_mgTime * 40.0f)) & 1) ? 2 : -2) : 0;
            int hx = 226 + hiveShake, hy = 28;
            gfx.fillCircle(hx, hy, 14, C_AMBER);
            gfx.fillRect(hx - 13, hy - 5, 26, 4, C_GOLD);
            gfx.fillRect(hx - 14, hy + 2, 28, 4, C_GOLD);
            gfx.drawCircle(hx, hy, 14, C_WOOD_DARK);
            gfx.fillCircle(hx, hy + 5, 4, C_BLACK); // hive hole

            // Red standing or crouched deep in tall grass at x=76!
            if (_m.hiding && _outcome != Outcome::LOST) {
                // Crouched tiny hood peeking out of grass!
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_IDLE, _mgTime * 0.5f);
                gfx.drawSpriteFeet(SPR_RED, rFr, 76, 102, 1, false);
                gfx.drawTextOutlinedCentered(76, 62, "SHH...", C_EMERALD, C_OUTLINE, 1);
            } else {
                uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::LOST) ? ANIM_HIT : ANIM_IDLE, _mgTime * 1.8f);
                gfx.drawSpriteFeet(SPR_RED, rFr, 76, 94, 2, false,
                                   (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);
            }

            // Lush tall swaying emerald grass blades along foreground (y=74..102)
            for (int gx = 10; gx < CANVAS_W; gx += 12) {
                int sway = (int)(sinf(_mgTime * 3.5f + (float)gx * 0.1f) * 2.0f);
                gfx.fillTriangle(gx - 4, 98, gx + sway, 76 + (gx & 7), gx + 4, 98, (gx & 16) ? C_GRASS : C_GRASS_HI);
            }

            // Buzzing angry bee swarm!
            if (_m.step == 0) {
                if (!(_m.hiding) && _outcome == Outcome::PENDING) {
                    bool blink = (((int)(_mgTime * 16.0f)) & 1) == 0;
                    gfx.drawTextOutlinedCentered(168, 22, "BZZZ! HOLD!", blink ? C_GOLD : C_RED_BRIGHT, C_OUTLINE, 1);
                }
                for (int i = 0; i < 3; ++i) {
                    int bx = hx - 16 + (int)(cosf(_mgTime * 12.0f + (float)i * 2.1f) * 14.0f);
                    int by = hy + (int)(sinf(_mgTime * 15.0f + (float)i * 2.1f) * 10.0f);
                    gfx.fillCircle(bx, by, 3, C_GOLD);
                    gfx.drawVLine(bx, by - 3, 6, C_BLACK);
                }
            } else {
                // Cloud of 7 zooming striped bees at head height!
                static const int OX[7] = { -28, -14, 0, 12, 24, -6, 16 };
                static const int OY[7] = {  -8,   6, -4, 8, -6,  4, -10 };
                for (int i = 0; i < 7; ++i) {
                    int bx = (int)_m.valueA + OX[i];
                    int by = 56 + OY[i] + (int)(sinf(_mgTime * 18.0f + (float)i * 1.7f) * 4.0f);
                    if (bx < -12 || bx > CANVAS_W + 12) continue;
                    // Wings
                    int wf = (((int)(_mgTime * 42.0f) + i) & 1) ? -4 : -1;
                    gfx.fillCircle(bx + 1, by + wf - 3, 2, C_WHITE);
                    // Yellow & black striped bee body
                    gfx.fillRoundedRect(bx - 5, by - 3, 10, 6, C_GOLD);
                    gfx.drawVLine(bx - 2, by - 3, 6, C_BLACK);
                    gfx.drawVLine(bx + 1, by - 3, 6, C_BLACK);
                    gfx.drawRect(bx - 5, by - 3, 10, 6, C_OUTLINE);
                    gfx.putPixel(bx - 3, by - 1, C_RED_BRIGHT); // angry eye!
                }
            }
            break;
        }

        // ---- 109. MG_D_LOG_ROLL ----
        case MG_D_LOG_ROLL: {
            MgScenes::drawBg(gfx, BG_RIVER_BROOK, _mgTime);

            // Rolling river timber log centered at (134, 80)!
            const int logX = CANVAS_CX, logY = 82;
            gfx.fillRoundedRect(logX - 48, logY - 11, 96, 22, C_WOOD);
            gfx.drawRect(logX - 48, logY - 11, 96, 22, C_WOOD_DARK);
            // Scrolling bark ridges to show live roll rotation!
            int barkOff = ((int)(_m.valueD * 6.0f) % 18 + 18) % 18;
            for (int r = -1; r <= 1; ++r) {
                int by = logY - 10 + ((barkOff + r * 6 + 18) % 18);
                gfx.drawHLine(logX - 44, by, 88, C_WOOD_DARK);
                gfx.drawHLine(logX - 38, by + 1, 76, C_AMBER);
            }
            // Cut timber end-ring on right
            gfx.fillCircle(logX + 46, logY, 10, C_CREAM);
            gfx.drawCircle(logX + 46, logY, 10, C_WOOD_DARK);
            gfx.drawCircle(logX + 46, logY, 5, C_AMBER);
            // White frothy river splash along bottom of log
            for (int sx = logX - 42; sx <= logX + 42; sx += 14) {
                int sp = ((int)(_mgTime * 14.0f + (float)sx) & 3);
                gfx.fillCircle(sx, logY + 11 - sp / 2, 3, C_WHITE);
            }

            // Red balancing dynamically on top of the rolling log!
            int shiftX = (int)(_m.valueA * 0.72f);
            int dropY  = (int)(fabsf(_m.valueA) * 0.20f);
            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           ((fabsf(_m.valueA) > 22.0f) ? ANIM_RUN : ANIM_IDLE);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, logX + shiftX, logY - 9 + dropY, 2, (_m.valueA < -8.0f),
                               (_outcome == Outcome::LOST) ? TINT_CYAN : TINT_NONE);

            // Crisp Balance Gauge across top (x=74..194, y=12..21)!
            int mx = 74, my = 12, mw = 120, mh = 9;
            gfx.fillRect(mx, my, mw, mh, C_OUTLINE);
            gfx.fillRect(mx + 2, my + 2, 22, mh - 4, C_CRIMSON);
            gfx.fillRect(mx + mw - 24, my + 2, 22, mh - 4, C_CRIMSON);
            gfx.fillRect(mx + 24, my + 2, mw - 48, mh - 4, C_EMERALD);
            gfx.drawVLine(CANVAS_CX, my, mh, C_WHITE);
            float norm = clampf((_m.valueA + 35.0f) / 70.0f, 0.0f, 1.0f);
            int nx     = mx + 2 + (int)(norm * (float)(mw - 4));
            gfx.fillRect(nx - 2, my - 2, 5, mh + 4, C_GOLD);
            gfx.drawRect(mx, my, mw, mh, C_WHITE);
            break;
        }

        // ---- 110. MG_D_OWL_BLINK ----
        case MG_D_OWL_BLINK: {
            drawNightForestBg(gfx, 0.0f, C_CREAM);

            // Thick moonlit oak branch across center!
            gfx.fillRect(0, 62, CANVAS_W, 8, C_WOOD_DARK);
            gfx.drawHLine(0, 62, CANVAS_W, C_WOOD);

            // GIANT feathered forest Owl perched dead-center at (134, 44)!
            const int ox = CANVAS_CX, oy = 44;
            // Ear feather tufts
            gfx.fillTriangle(ox - 28, oy - 26, ox - 16, oy - 16, ox - 26, oy - 8, C_WOOD_DARK);
            gfx.fillTriangle(ox + 28, oy - 26, ox + 16, oy - 16, ox + 26, oy - 8, C_WOOD_DARK);
            // Round plumed Owl body & scalloped chest
            gfx.fillCircle(ox, oy + 4, 24, C_WOOD);
            gfx.fillCircle(ox, oy - 8, 20, C_WOOD);
            gfx.drawCircle(ox, oy + 4, 24, C_OUTLINE);
            gfx.fillCircle(ox, oy + 12, 14, C_CREAM);
            for (int fx = ox - 8; fx <= ox + 8; fx += 8) {
                gfx.drawHLine(fx - 2, oy + 12, 4, C_WOOD);
                gfx.drawHLine(fx - 2, oy + 17, 4, C_WOOD);
            }
            // Talons gripping branch
            gfx.fillRect(ox - 12, 60, 6, 5, C_GOLD);
            gfx.fillRect(ox + 6,  60, 6, 5, C_GOLD);
            // Curved golden beak
            gfx.fillTriangle(ox - 4, oy - 2, ox + 4, oy - 2, ox, oy + 6, C_GOLD);
            gfx.drawLine(ox - 4, oy - 2, ox, oy + 6, C_OUTLINE, 1);

            // GIANT EYES (wide glowing amber stare vs cute closed BLINK!)
            if (_m.step == 0) {
                bool spot = (_outcome == Outcome::LOST);
                uint16_t iris = spot ? C_RED_BRIGHT : C_GOLD;
                gfx.fillCircle(ox - 10, oy - 10, 9, iris);
                gfx.fillCircle(ox + 10, oy - 10, 9, iris);
                gfx.drawCircle(ox - 10, oy - 10, 9, C_OUTLINE);
                gfx.drawCircle(ox + 10, oy - 10, 9, C_OUTLINE);
                gfx.fillCircle(ox - 10, oy - 10, 4, C_BLACK);
                gfx.fillCircle(ox + 10, oy - 10, 4, C_BLACK);
                gfx.putPixel(ox - 12, oy - 12, C_WHITE);
                gfx.putPixel(ox + 8,  oy - 12, C_WHITE);
                if (spot) {
                    // Red glare cone down at Red!
                    gfx.fillTriangle(ox - 10, oy - 10, 18, 94, 56, 94, C_RED_BRIGHT, true);
                }
            } else {
                // CLOSED BLINKING EYELIDS!
                gfx.fillCircle(ox - 10, oy - 10, 9, C_WOOD_DARK);
                gfx.fillCircle(ox + 10, oy - 10, 9, C_WOOD_DARK);
                gfx.drawLine(ox - 17, oy - 10, ox - 3, oy - 10, C_CREAM, 2);
                gfx.drawLine(ox + 3,  oy - 10, ox + 17, oy - 10, C_CREAM, 2);
                if (_outcome == Outcome::PENDING) {
                    gfx.drawTextOutlinedCentered(CANVAS_CX, 6, "BLINK!! GO!", C_EMERALD, C_OUTLINE, 2);
                }
            }

            // Red on moonlit path below (dashes right across on win!)
            if (_outcome == Outcome::WON) {
                gfx.drawLine(36, 84, 224, 84, C_CRIMSON, 3);
                gfx.drawLine(46, 80, 224, 80, C_WHITE, 1);
            }
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_outcome == Outcome::WON) ? ANIM_RUN : ANIM_IDLE, _mgTime * 2.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 94, 2, false);
            break;
        }

        // ---- 111. MG_D_CAPE_GLIDE ----
        case MG_D_CAPE_GLIDE: {
            MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);

            // Prickly brambles covering the forest floor outside the stump!
            int stX = (int)_m.ex[0];
            int stW = (int)_m.ex[1];
            for (int bx = 8; bx < CANVAS_W; bx += 14) {
                if (bx > stX - stW - 6 && bx < stX + stW + 6) continue;
                gfx.fillTriangle(bx, 96, bx + 6, 83, bx + 12, 96, C_PINE_DARK);
                gfx.putPixel(bx + 6, 85, C_CRIMSON);
            }

            // Wide mossy landing tree stump!
            gfx.fillRoundedRect(stX - stW, 84, stW * 2, 16, C_WOOD);
            gfx.drawRect(stX - stW, 84, stW * 2, 16, C_WOOD_DARK);
            gfx.fillRoundedRect(stX - stW - 2, 81, stW * 2 + 4, 6, C_EMERALD);
            gfx.drawHLine(stX - stW, 81, stW * 2, C_GRASS_HI);
            gfx.drawTextOutlinedCentered(stX, 90, "LAND", C_GOLD, C_OUTLINE, 1);

            // Subtle predicted glide preview dot line so hold-steering feels crystal clear!
            if (_outcome == Outcome::PENDING) {
                float remY = 84.0f - _m.py;
                float vx   = _m.flagA ? 84.0f : 36.0f;
                float vy   = _m.flagA ? 26.0f : 72.0f;
                int predX  = (int)(_m.px + (remY / vy) * vx);
                bool onTgt = (fabsf((float)predX - _m.ex[0]) <= _m.ex[1]);
                gfx.drawDottedLine((int)_m.px, (int)_m.py + 8, predX, 82, onTgt ? C_EMERALD : C_CREAM, 5);
            }

            // Red parachuting with giant billowed crimson cape!
            int rx = (int)_m.px, ry = (int)_m.py;
            if (_m.flagA) {
                // Big inflated crimson cape parachute canopy (clean dome ribs, no bg overwrite!)
                gfx.drawLine(rx - 14, ry - 11, rx - 3, ry - 2, C_CREAM, 1);
                gfx.drawLine(rx,      ry - 11, rx,     ry - 2, C_CREAM, 1);
                gfx.drawLine(rx + 14, ry - 11, rx + 3, ry - 2, C_CREAM, 1);
                gfx.fillTriangle(rx - 17, ry - 11, rx, ry - 26, rx + 17, ry - 11, C_CRIMSON);
                gfx.fillCircle(rx - 9, ry - 15, 7, C_CRIMSON);
                gfx.fillCircle(rx + 9, ry - 15, 7, C_CRIMSON);
                gfx.fillCircle(rx,     ry - 18, 9, C_RED_BRIGHT);
                gfx.fillRoundedRect(rx - 16, ry - 16, 32, 6, C_CRIMSON);
                gfx.drawHLine(rx - 15, ry - 10, 30, C_GOLD);
            }
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, _m.flagA ? ANIM_SPECIAL : ANIM_RUN, _mgTime * 2.0f);
            gfx.drawSprite(SPR_RED, rFr, rx, ry, 1, false);
            break;
        }

        // ---- 112. MG_D_BUSH_SHAKE ----
        case MG_D_BUSH_SHAKE: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Red shaking trunk on left!
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.4f);
            gfx.drawSpriteFeet(SPR_RED, rFr, 46, 94, 2, false);

            // Giant berry bush trunk & rattling lush canopy centered at (134, 42)!
            int shakeX = (_m.actionTimer > 0.0f) ? ((((int)(_mgTime * 52.0f)) & 1) ? 5 : -5) : 0;
            int bx = CANVAS_CX + shakeX;
            gfx.fillRect(bx - 10, 56, 20, 34, C_WOOD_DARK);
            gfx.fillCircle(bx - 24, 44, 20, C_PINE);
            gfx.fillCircle(bx + 24, 44, 20, C_PINE);
            gfx.fillCircle(bx,      34, 24, C_GRASS);
            gfx.fillCircle(bx - 16, 40, 18, C_GRASS);
            gfx.fillCircle(bx + 16, 40, 18, C_GRASS_HI);

            // Ripe berries still clinging to the bush (shrinks as you mash!)
            int remain = _m.targetCount - _m.count;
            static const int BX[12] = { -26, -10, 8, 24, -18, 0, 16, -28, 28, -4, 12, -14 };
            static const int BY[12] = {  38,  26, 28, 38,  48, 42, 48,  46, 46, 20, 36,  34 };
            for (int i = 0; i < remain && i < 12; ++i) {
                gfx.fillCircle(bx + BX[i], BY[i], 4, C_RED_BRIGHT);
                gfx.putPixel(bx + BX[i] - 1, BY[i] - 1, C_WHITE);
            }

            // Animated falling red berries!
            for (int i = 0; i < 8; ++i) {
                if (!_m.eAlive[i]) continue;
                gfx.fillCircle((int)_m.ex[i], (int)_m.ey[i], 4, C_RED_BRIGHT);
                gfx.drawCircle((int)_m.ex[i], (int)_m.ey[i], 4, C_OUTLINE);
            }

            // Wide wicker basket underneath filling up with crimson berries!
            gfx.fillRoundedRect(CANVAS_CX - 28, 78, 56, 18, C_AMBER);
            gfx.drawRect(CANVAS_CX - 28, 78, 56, 18, C_WOOD_DARK);
            for (int gx = CANVAS_CX - 20; gx <= CANVAS_CX + 20; gx += 8) {
                gfx.drawVLine(gx, 79, 16, C_WOOD_DARK);
            }
            for (int c = 0; c < _m.count && c < 12; ++c) {
                int cx = CANVAS_CX - 20 + (c % 6) * 8;
                int cy = 77 - (c / 6) * 5;
                gfx.fillCircle(cx, cy, 4, C_RED_BRIGHT);
                gfx.putPixel(cx - 1, cy - 1, C_WHITE);
            }

            // Progress bar top-right
            float p = clampf((float)_m.count / (float)_m.targetCount, 0.0f, 1.0f);
            MgScenes::drawMeterBar(gfx, 184, 8, 66, 9, p, (p >= 0.85f) ? C_EMERALD : C_RED_BRIGHT);
            break;
        }

        // ---- 113. MG_D_WOLF_HOWL ----
        case MG_D_WOLF_HOWL: {
            drawNightForestBg(gfx, 0.0f, C_GOLD);

            // Wolf & Red howling up toward the glowing moon!
            uint8_t wFr = GfxCanvas::animFrame(SPR_WOLF, _btnDownVisual ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED,  _btnDownVisual ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.8f);
            gfx.drawSpriteFeet(SPR_WOLF, wFr, 42, 94, 2, false);
            gfx.drawSpriteFeet(SPR_RED,  rFr, 86, 94, 2, false);

            // Target Moon-Ring pitch zone on right!
            float targetH = _m.valueB + ((_diffLevel == 3) ? sinf(_mgTime * 2.8f) * 0.08f : 0.0f);
            int targetY   = (int)(84.0f - targetH * 62.0f);
            int halfPx    = (int)(_m.valueC * 62.0f);
            bool inRing   = (fabsf(_m.valueA - targetH) <= _m.valueC);

            // Translucent moon-ring target band
            gfx.fillRectBlend50(124, targetY - halfPx, 110, halfPx * 2, inRing ? C_EMERALD : C_GOLD);
            gfx.drawHLine(124, targetY - halfPx, 110, inRing ? C_EMERALD : C_GOLD);
            gfx.drawHLine(124, targetY + halfPx, 110, inRing ? C_EMERALD : C_GOLD);
            gfx.drawRingThick(198, targetY, halfPx, inRing ? 3 : 2, inRing ? C_EMERALD : C_GOLD);

            // Live howl pitch wave emanating from Wolf/Red across the moon ring!
            int waveY = (int)(84.0f - _m.valueA * 62.0f);
            uint16_t wCol = inRing ? C_EMERALD : (_btnDownVisual ? C_CYAN : C_WHITE);
            int prevX = 94, prevY = 62;
            for (int x = 104; x <= 232; x += 8) {
                float frac = clampf((float)(x - 94) / 56.0f, 0.0f, 1.0f);
                int ny     = (int)(62.0f * (1.0f - frac) + (float)waveY * frac + sinf(_mgTime * 18.0f - (float)x * 0.14f) * (inRing ? 4.0f : 2.5f));
                gfx.drawLine(prevX, prevY, x, ny, wCol, inRing ? 3 : 2);
                prevX = x;
                prevY = ny;
            }
            gfx.fillCircle(198, waveY, 5, inRing ? C_WHITE : C_CYAN);
            gfx.drawCircle(198, waveY, 5, C_OUTLINE);

            // Harmony charge progress bar at top-center
            MgScenes::drawMeterBar(gfx, 86, 8, 96, 9, _m.valueD, inRing ? C_EMERALD : C_CYAN);
            if (inRing && _outcome == Outcome::PENDING) {
                gfx.drawTextOutlined(186, 8, "HOWL!", C_EMERALD, C_OUTLINE, 1);
            }
            break;
        }

        // ---- 114. MG_D_SQUIRREL_RACE ----
        case MG_D_SQUIRREL_RACE: {
            MgScenes::drawBg(gfx, BG_SUNNY_MEADOW, _mgTime);

            // Two-lane forest sprint track (y=50..96)
            gfx.fillRect(0, 50, CANVAS_W, 46, C_DIRT);
            gfx.drawHLine(0, 50, CANVAS_W, C_GRASS_HI);
            gfx.drawDottedLine(0, 72, CANVAS_W, 72, C_CREAM, 6);

            // Checkered finish line & giant glowing golden acorn trophy at x=232!
            for (int fy = 50; fy < 96; fy += 6) {
                gfx.fillRect(230, fy, 4, 3, ((fy / 6) & 1) ? C_WHITE : C_BLACK);
                gfx.fillRect(234, fy, 4, 3, ((fy / 6) & 1) ? C_BLACK : C_WHITE);
            }
            gfx.drawVLine(232, 34, 18, C_WOOD_DARK);
            gfx.fillCircleBlend50(232, 30, 12, C_GOLD);
            MgScenes::drawAcorn(gfx, 232, 30);

            // Fast forest Squirrel in upper lane (y=60)!
            int sx   = (int)_m.ex[0];
            int hop  = (int)(fabsf(sinf(_mgTime * 16.0f)) * 5.0f);
            int sy   = 62 - hop;
            // Big bushy curved chestnut tail!
            gfx.fillCircle(sx - 10, sy - 6, 7, C_AMBER);
            gfx.fillCircle(sx - 12, sy - 11, 5, C_ORANGE);
            gfx.drawCircle(sx - 10, sy - 6, 7, C_WOOD_DARK);
            // Squirrel body & head
            gfx.fillRoundedRect(sx - 6, sy - 5, 14, 9, C_WOOD);
            gfx.fillRect(sx - 2, sy, 8, 4, C_CREAM);
            gfx.fillCircle(sx + 8, sy - 4, 5, C_WOOD);
            gfx.fillTriangle(sx + 6, sy - 9, sx + 9, sy - 13, sx + 11, sy - 8, C_AMBER);
            gfx.putPixel(sx + 10, sy - 5, C_BLACK);
            gfx.putPixel(sx + 12, sy - 4, C_PINK);

            // Red sprinting hard in lower lane (y=94)!
            if (_m.actionTimer > 0.0f) {
                gfx.drawLine((int)_m.px - 24, 78, (int)_m.px - 10, 78, C_WHITE, 2);
                gfx.drawLine((int)_m.px - 28, 86, (int)_m.px - 12, 86, C_GOLD, 1);
            }
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, ANIM_RUN, _mgTime * 3.0f);
            gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 95, 2, false);
            break;
        }

        // ---- 115. MG_D_MOSS_SLIDE ----
        case MG_D_MOSS_SLIDE: {
            // Twilight woodland sky & rushing parallax pine trees!
            gfx.fillGradientV(0, 105, 16, 26, 52, 42, 74, 86);
            int pOff = ((int)(_mgTime * 90.0f * _speedMult)) % 44;
            for (int x = -44; x < CANVAS_W + 44; x += 44) {
                int tx = x - pOff;
                int hy = (int)mossHillY((float)tx);
                gfx.fillTriangle(tx + 16, hy - 36, tx + 2, hy + 2, tx + 30, hy + 2, C_PINE);
            }

            // Steep downhill mossy woodland slope!
            for (int x = 0; x < CANVAS_W; x += 4) {
                int hy = (int)mossHillY((float)x);
                gfx.fillRect(x, hy, 4, 105 - hy, C_DIRT);
                gfx.fillRect(x, hy, 4, 5, C_GRASS);
                gfx.drawHLine(x, hy, 4, C_GRASS_HI);
            }
            // Speed moss streaks rushing down the hill
            int sOff = ((int)(_mgTime * _m.valueA)) % 36;
            for (int x = 0; x < CANVAS_W + 36; x += 36) {
                int sx = x - sOff;
                int sy = (int)mossHillY((float)sx) + 8;
                if (sy < 102) gfx.drawLine(sx, sy, sx + 12, sy + 1, C_DIRT_TOP, 1);
            }

            // 2 chunky mossy boulders!
            for (int i = 0; i < 2; ++i) {
                int bx = (int)_m.ex[i];
                if (bx < -20 || bx > CANVAS_W + 20) continue;
                int by = (int)mossHillY((float)bx);
                gfx.fillCircle(bx, by - 8, 11, C_STONE);
                gfx.fillCircle(bx + 4, by - 5, 8, C_STONE_DK);
                gfx.drawCircle(bx, by - 8, 11, C_OUTLINE);
                // Thick bright emerald moss cap on boulder!
                gfx.fillRoundedRect(bx - 10, by - 19, 20, 6, C_EMERALD);
                gfx.drawHLine(bx - 8, by - 19, 16, C_GRASS_HI);
            }

            // Red sledding / leaping on crimson wooden toboggan!
            int rx     = (int)_m.px;
            int ry     = (int)(mossHillY(_m.px) + _m.py);
            int shadow = (int)mossHillY(_m.px);
            gfx.fillEllipseShadow(rx, shadow + 1, _m.onGround ? 14 : 8, 3);
            // Wooden sled with curled runner
            gfx.drawLine(rx - 14, ry - 1, rx + 12, ry + 1, C_CRIMSON, 3);
            gfx.drawLine(rx + 12, ry + 1, rx + 17, ry - 4, C_GOLD, 2);
            gfx.drawLine(rx - 12, ry - 4, rx + 10, ry - 2, C_WOOD, 2);

            AnimId rAnim = (_outcome == Outcome::LOST) ? ANIM_HIT :
                           (_m.onGround ? ANIM_RUN : ANIM_SPECIAL);
            uint8_t rFr = GfxCanvas::animFrame(SPR_RED, rAnim, _mgTime * 2.2f);
            gfx.drawSpriteFeet(SPR_RED, rFr, rx, ry - 2, 2, false,
                               (_outcome == Outcome::LOST) ? TINT_CRIMSON : TINT_NONE);

            // Boulder clear counter top-right
            char buf[12];
            snprintf(buf, sizeof(buf), "%d/2", _m.count);
            gfx.drawTextOutlined(226, 6, buf, C_EMERALD, C_OUTLINE, 1);
            break;
        }

        default: break;
    }
}
