#include "game.h"
#include "game_colors.h"
#include "mg_scenes.h"
#include <Arduino.h>
#include <math.h>

bool RedWareGame::initBosses() {
    switch (_curMg) {
        case MG_BOSS_WOLF: {
            _cmdText    = "BOSS: PARRY!";
            _hintText   = "TAP WHEN WOLF LUNGES";
            _mgDuration = 11.5f;
            _m.count    = 3;
            _m.px       = 42.0f;
            _m.ex[0]    = 206.0f;
            _m.step     = 0;
            _m.timerA   = 0.95f;
            return true;
        }
        case MG_BOSS_WIDOW: {
            _cmdText    = "BOSS: REFLECT!";
            _hintText   = "BAT ORBS BACK!";
            _mgDuration = 12.0f;
            _m.count    = 3;
            _m.px       = 42.0f;
            _m.ex[0]    = 208.0f;
            _m.step     = 0;
            _m.timerA   = 0.85f;
            return true;
        }
        case MG_BOSS_TOLLKEEPER: {
            _cmdText    = "BOSS: TOLLKEEPER!";
            _hintText   = "JUMP WAVES -> SMASH!";
            _mgDuration = 14.0f;
            _m.count    = 3;
            _m.px       = 48.0f;
            _m.py       = 92.0f;
            _m.onGround = true;
            _m.ex[0]    = 206.0f;
            _m.step     = 0;
            _m.timerA   = 0.85f;
            return true;
        }
        case MG_BOSS_HART: {
            _cmdText    = "BOSS: BRIAR HART!";
            _hintText   = "JUMP -> MASH CLASH!";
            _mgDuration = 15.0f;
            _m.count    = 3;
            _m.px       = 48.0f;
            _m.py       = 94.0f;
            _m.onGround = true;
            _m.ex[0]    = 194.0f;
            _m.step     = 0;
            _m.timerA   = 0.85f;
            return true;
        }
        case MG_BOSS_WITCH_BREW: {
            _cmdText    = "BOSS: MEGA WITCH!";
            _hintText   = "DUCK HEX -> TIP POT!";
            _mgDuration = 14.0f;
            _m.count    = 3; // 3 cauldron tips
            _m.px       = 48.0f;
            _m.ex[0]    = 208.0f; // Witch X
            _m.step     = 0;      // 0=charge hex, 1=hex bolt flying, 2=cauldron vulnerable!, 3=recoil
            _m.timerA   = 0.85f;
            return true;
        }
        case MG_BOSS_HUNTER_DUEL: {
            _cmdText    = "BOSS: 3X DUEL!";
            _hintText   = "TAP ONLY ON ! FLASH";
            _mgDuration = 13.5f;
            _m.count    = 3; // 3 quick-draw rounds!
            _m.px       = 56.0f;
            _m.ex[0]    = 212.0f;
            _m.step     = 0; // 0=staredown wait, 1=DRAW!, 2=round win reset
            _m.timerA   = randf(0.95f, 1.75f);
            _m.timerB   = 0.62f;
            return true;
        }
        case MG_BOSS_RETRO_MECHA: {
            _cmdText    = "BOSS: MECHA WOLF!";
            _hintText   = "TAP TO BLAST CORE!";
            _mgDuration = 13.0f;
            _m.count    = 4; // 4 retro laser hits!
            _m.px       = 40.0f;  // Red ship X (auto-sweeps left-right!)
            _m.pvx      = 128.0f;
            _m.ex[0]    = 134.0f; // Mecha Wolf boss X at top
            _m.evx[0]   = 78.0f;
            _m.eAlive[1]= false;  // player laser
            _m.eAlive[2]= false;  // boss plasma drop
            _m.timerA   = 1.2f;
            return true;
        }
        case MG_BOSS_FINAL_WOLF: {
            _cmdText    = "FINAL BOSS: ALPHA!";
            _hintText   = "PARRY -> MASH -> SLASH!";
            _mgDuration = 16.0f;
            _m.count    = 3;
            _m.px       = 46.0f;
            _m.ex[0]    = 208.0f;
            _m.step     = 0;
            _m.timerA   = 0.85f;
            return true;
        }
        case MG_BOSS_BEAR_KING: {
            _cmdText    = "BOSS: BEAR KING!";
            _hintText   = "HOLD=RUN FREEZE -> BONK!";
            _mgDuration = 14.5f;
            _m.count    = 3; // 3 honey-pot bonks!
            _m.px       = 30.0f;
            _m.step     = 0; // 0=sleep, 1=warn, 2=awake glare, 3=recoil reset
            _m.timerA   = 0.90f;
            _m.timerB   = 0.0f;
            return true;
        }
        case MG_BOSS_TREE_TITAN: {
            _cmdText    = "BOSS: TREE TITAN!";
            _hintText   = "3 GOLD CHOPS!";
            _mgDuration = 13.0f;
            _m.count    = 3; // 3 sweet-spot cleaves!
            _m.valueA   = 34.0f;
            _m.valueB   = 220.0f;
            _m.ex[0]    = 108.0f; // zone left
            _m.ex[1]    = 48.0f;  // zone width
            _m.step     = 0;      // 0=aiming, 1=hit flash recoil
            _m.timerA   = 0.0f;
            return true;
        }
        case MG_BOSS_GHOST_KING: {
            _cmdText    = "BOSS: GHOST KING!";
            _hintText   = "FLASH 5 SPIRITS!";
            _mgDuration = 13.5f;
            _m.count    = 5;
            _m.targetCount = 5;
            _m.valueA   = 0.0f;
            _m.valueB   = 2.6f;
            for (int i = 0; i < 5; ++i) {
                _m.ex[i] = 0.6f + i * 1.2566f;
                _m.eAlive[i] = true;
            }
            return true;
        }
        case MG_BOSS_CAT_CHASE: {
            _cmdText    = "BOSS: ROOF CHASE!";
            _hintText   = "JUMP 4 CHIMNEYS!";
            _mgDuration = 13.0f;
            _m.px       = 54.0f;
            _m.py       = 88.0f;
            _m.onGround = true;
            _m.count    = 4; // 4 chimneys + golden bell!
            for (int i = 0; i < 4; ++i) {
                _m.ex[i] = 240.0f + i * 125.0f;
                _m.eAlive[i] = true;
            }
            _m.ex[4] = 240.0f + 4 * 125.0f; // Golden Bell finish!
            return true;
        }
        case MG_BOSS_MEGA_MIX: {
            _cmdText    = "BOSS: GRAND MIX!";
            _hintText   = "JUMP->BAT->MASH->SLASH!";
            _mgDuration = 18.0f;
            _m.count    = 4; // 4 distinct WarioWare boss phases!
            _m.px       = 46.0f;
            _m.py       = 94.0f;
            _m.onGround = true;
            _m.ex[0]    = 200.0f;
            _m.ex[1]    = 210.0f; // wave/orb X
            _m.step     = 0;
            _m.timerA   = 0.75f;
            return true;
        }
        default: return false;
    }
}

void RedWareGame::updateBosses(float dt, const InputState& in) {
    switch (_curMg) {
        case MG_BOSS_WOLF:        updateMgBossWolf(dt, in); break;
        case MG_BOSS_WIDOW:       updateMgBossWidow(dt, in); break;
        case MG_BOSS_TOLLKEEPER:  updateMgBossTollkeeper(dt, in); break;
        case MG_BOSS_HART:        updateMgBossHart(dt, in); break;
        case MG_BOSS_WITCH_BREW:  updateMgBossWitchBrew(dt, in); break;
        case MG_BOSS_HUNTER_DUEL: updateMgBossHunterDuel(dt, in); break;
        case MG_BOSS_RETRO_MECHA: updateMgBossRetroMecha(dt, in); break;
        case MG_BOSS_FINAL_WOLF:  updateMgBossFinalWolf(dt, in); break;
        case MG_BOSS_BEAR_KING:   updateMgBossBearKing(dt, in); break;
        case MG_BOSS_TREE_TITAN:  updateMgBossTreeTitan(dt, in); break;
        case MG_BOSS_GHOST_KING:  updateMgBossGhostKing(dt, in); break;
        case MG_BOSS_CAT_CHASE:   updateMgBossCatChase(dt, in); break;
        case MG_BOSS_MEGA_MIX:    updateMgBossMegaMix(dt, in); break;
        default: break;
    }
}

void RedWareGame::renderBosses(GfxCanvas& gfx) {
    switch (_curMg) {
        case MG_BOSS_WOLF:        renderMgBossWolf(gfx); break;
        case MG_BOSS_WIDOW:       renderMgBossWidow(gfx); break;
        case MG_BOSS_TOLLKEEPER:  renderMgBossTollkeeper(gfx); break;
        case MG_BOSS_HART:        renderMgBossHart(gfx); break;
        case MG_BOSS_WITCH_BREW:  renderMgBossWitchBrew(gfx); break;
        case MG_BOSS_HUNTER_DUEL: renderMgBossHunterDuel(gfx); break;
        case MG_BOSS_RETRO_MECHA: renderMgBossRetroMecha(gfx); break;
        case MG_BOSS_FINAL_WOLF:  renderMgBossFinalWolf(gfx); break;
        case MG_BOSS_BEAR_KING:   renderMgBossBearKing(gfx); break;
        case MG_BOSS_TREE_TITAN:  renderMgBossTreeTitan(gfx); break;
        case MG_BOSS_GHOST_KING:  renderMgBossGhostKing(gfx); break;
        case MG_BOSS_CAT_CHASE:   renderMgBossCatChase(gfx); break;
        case MG_BOSS_MEGA_MIX:    renderMgBossMegaMix(gfx); break;
        default: break;
    }
}

// ---------- BOSS 1: BIG BAD WOLF BOSS ----------
void RedWareGame::updateMgBossWolf(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.evx[0] = -(225.0f + (3 - _m.count) * 32.0f) * (0.9f + 0.1f * _speedMult);
            addShake(2.2f);
        }
    } else if (_m.step == 1) {
        _m.ex[0] += _m.evx[0] * dt;
        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.22f;
            if (_m.ex[0] >= 52.0f && _m.ex[0] <= 126.0f) {
                _m.count--;
                addHitstop(0.09f); addFlash(C_WHITE, 0.08f); addShake(5.5f);
                spawnBurst(_m.ex[0] - 10.0f, 66.0f, 30, C_GOLD, C_RED_BRIGHT, 60.0f, 165.0f, true, 2);
                if (_m.count <= 0) { resolveOutcome(true, "WOLF KO!!"); return; }
                _m.step = 2; _m.timerA = 0.55f; return;
            } else { _m.cooldown = 0.24f; }
        }
        if (_m.ex[0] < 52.0f) { resolveOutcome(false, "MAULED!"); return; }
    } else if (_m.step == 2) {
        _m.ex[0] += (206.0f - _m.ex[0]) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.ex[0] = 206.0f; _m.step = 0; _m.timerA = randf(0.55f, 0.90f); }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossWolf(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 30, 4, 24, 58, 10, 26);
    gfx.fillCircleBlend50(CANVAS_CX, 44, 38, rgb565BE(130, 14, 30));
    gfx.fillCircle(CANVAS_CX, 44, 30, rgb565BE(152, 18, 34));
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(34, 18, 28));
    gfx.drawHLine(0, 94, CANVAS_W, C_CRIMSON);

    gfx.drawTextOutlined(168, 4, "WOLF", C_RED_BRIGHT, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_RED_BRIGHT : rgb565BE(46, 32, 48));
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }
    bool wolfInZone = (_m.step == 1 && _m.ex[0] >= 52.0f && _m.ex[0] <= 126.0f);
    gfx.fillRectBlend50(58, 89, 54, 6, wolfInZone ? C_EMERALD : C_GOLD);
    gfx.drawRect(58, 89, 54, 6, wolfInZone ? C_WHITE : C_GOLD);
    if (wolfInZone) gfx.drawTextOutlined(66, 22, "NOW!!", C_EMERALD, C_OUTLINE, 2);

    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE), _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 10, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false, (_m.cooldown > 0.0f) ? TINT_SILHOUETTE : TINT_NONE);
    if (_m.actionTimer > 0.08f) gfx.drawRingThick((int)_m.px + 18, 76, 16, 2, C_GOLD);

    AnimId bAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 2 ? ANIM_HIT : (_m.step == 1 ? ANIM_ATTACK : (_m.timerA < 0.35f ? ANIM_SPECIAL : ANIM_IDLE)));
    uint8_t bFr = GfxCanvas::animFrame(SPR_WOLF_BOSS, bAnim, _mgTime * 1.6f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow((int)_m.ex[0], 96, 28, 6);
    gfx.drawSpriteFeet(SPR_WOLF_BOSS, bFr, (int)_m.ex[0], 96, 2, true, (_m.step == 2 && _m.timerA > 0.42f) ? TINT_WHITE : TINT_NONE);
    if (_m.step == 0 && _m.timerA < 0.36f) gfx.drawTextOutlined((int)_m.ex[0] - 8, 16, "!", C_GOLD, C_OUTLINE, 2);
}

// ---------- BOSS 2: BELL WIDOW ----------
void RedWareGame::updateMgBossWidow(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1; _m.ex[1] = 176.0f; _m.ey[1] = 72.0f;
            _m.evx[1] = -(172.0f + (3 - _m.count) * 26.0f) * (0.9f + 0.1f * _speedMult);
            addShake(1.8f);
        }
    } else if (_m.step == 1) {
        _m.ex[1] += _m.evx[1] * dt;
        if (_m.count <= 2) _m.ey[1] = 72.0f + sinf(_mgTime * 9.0f) * 8.0f;
        if ((esp_random() % 2) == 0) spawnBurst(_m.ex[1], _m.ey[1], 1, C_VIOLET, C_GOLD, 8.0f, 26.0f, false, 1);
        if (_m.cooldown <= 0.0f && in.justPressed) {
            _m.actionTimer = 0.22f;
            if (_m.ex[1] >= 44.0f && _m.ex[1] <= 108.0f) {
                _m.step = 2; _m.evx[1] = 350.0f;
                addHitstop(0.08f); addFlash(C_WHITE, 0.07f); addShake(4.0f);
                spawnBurst(_m.ex[1], _m.ey[1], 22, C_GOLD, C_CYAN, 50.0f, 145.0f, false, 2);
                return;
            } else { _m.cooldown = 0.24f; }
        }
        if (_m.ex[1] < 38.0f) { resolveOutcome(false, "CURSED!"); return; }
    } else if (_m.step == 2) {
        _m.ex[1] += _m.evx[1] * dt;
        _m.ey[1] += (64.0f - _m.ey[1]) * clampf(dt * 10.0f, 0.0f, 1.0f);
        if (_m.ex[1] >= 184.0f) {
            _m.count--; addHitstop(0.08f); addShake(5.5f);
            spawnBurst(198.0f, 64.0f, 32, C_GOLD, C_VIOLET, 60.0f, 165.0f, true, 2);
            if (_m.count <= 0) { resolveOutcome(true, "SHATTERED!"); return; }
            _m.step = 3; _m.timerA = 0.55f;
        }
    } else if (_m.step == 3) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = randf(0.50f, 0.80f); }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossWidow(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 18, 6, 36, 38, 12, 62);
    for (int x = 24; x < CANVAS_W; x += 64) {
        gfx.drawCircle(x, 42, 22, rgb565BE(60, 26, 86));
        gfx.drawVLine(x - 22, 42, 54, rgb565BE(60, 26, 86));
        gfx.drawVLine(x + 22, 42, 54, rgb565BE(60, 26, 86));
    }
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(26, 16, 40));
    gfx.drawHLine(0, 94, CANVAS_W, C_VIOLET);

    gfx.drawTextOutlined(162, 4, "WIDOW", C_VIOLET, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_VIOLET : rgb565BE(40, 30, 52));
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }
    bool orbInZone = (_m.step == 1 && _m.ex[1] >= 44.0f && _m.ex[1] <= 108.0f);
    gfx.drawRingThick(72, 74, 18, 2, orbInZone ? C_EMERALD : C_CYAN);
    if (orbInZone) gfx.drawTextOutlined(56, 22, "HIT!!", C_GOLD, C_OUTLINE, 2);

    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_ATTACK : (_outcome == Outcome::LOST ? ANIM_HIT : ANIM_IDLE), _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 96, 10, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 96, 1, false, (_m.cooldown > 0.0f) ? TINT_SILHOUETTE : TINT_NONE);

    AnimId bAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 3 ? ANIM_HIT : (_m.step == 0 && _m.timerA < 0.32f ? ANIM_ATTACK : ANIM_IDLE));
    uint8_t bFr = GfxCanvas::animFrame(SPR_BELL_WIDOW, bAnim, _mgTime * 1.5f, _outcome != Outcome::WON);
    gfx.drawSpriteFeet(SPR_BELL_WIDOW, bFr, (int)_m.ex[0], 96 - (int)(sinf(_mgTime * 3.5f) * 4.0f), 2, true,
                       (_m.step == 3 && _m.timerA > 0.40f) ? TINT_WHITE : TINT_NONE);
    if (_m.step == 1 || _m.step == 2) {
        int ox = (int)_m.ex[1], oy = (int)_m.ey[1];
        gfx.fillCircleBlend50(ox, oy, 13, (_m.step == 2) ? C_GOLD : C_VIOLET);
        gfx.fillCircle(ox, oy, 8, (_m.step == 2) ? C_GOLD : C_VIOLET);
        gfx.fillCircle(ox, oy, 5, (_m.step == 2) ? C_RED_BRIGHT : C_PINK);
        gfx.fillCircle(ox, oy, 2, C_WHITE);
    }
}

// ---------- BOSS 3: THE TOLLKEEPER ----------
void RedWareGame::updateMgBossTollkeeper(float dt, const InputState& in) {
    const float groundY = 92.0f;
    if ((_m.step == 0 || _m.step == 1) && in.justPressed && _m.onGround) {
        _m.pvy = -220.0f; _m.onGround = false;
        spawnBurst(_m.px, groundY, 6, C_GOLD, C_CREAM, 18.0f, 55.0f, true, 1);
    }
    if (!_m.onGround) {
        _m.pvy += 640.0f * dt; _m.py += _m.pvy * dt;
        if (_m.py >= groundY) { _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true; }
    }
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            float spd = (148.0f + (3 - _m.count) * 20.0f) * (0.92f + 0.08f * _speedMult);
            _m.ex[1] = 176.0f; _m.evx[1] = -spd; _m.eAlive[1] = true;
            _m.ex[2] = 274.0f; _m.evx[2] = -spd; _m.eAlive[2] = (_m.count <= 2);
            addShake(3.8f); addFlash(C_GOLD, 0.05f);
        }
    } else if (_m.step == 1) {
        bool anyWave = false;
        for (int i = 1; i <= 2; ++i) {
            if (!_m.eAlive[i]) continue;
            _m.ex[i] += _m.evx[i] * dt;
            if (_m.ex[i] > -12.0f) anyWave = true; else _m.eAlive[i] = false;
            if (fabsf(_m.ex[i] - _m.px) < 10.0f && _m.py > groundY - 13.0f) { resolveOutcome(false, "SHOCKED!"); return; }
        }
        if (!anyWave) { _m.step = 2; _m.timerA = 1.55f; }
    } else if (_m.step == 2) {
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.count--; _m.px = 148.0f;
            addHitstop(0.09f); addFlash(C_WHITE, 0.08f); addShake(5.5f);
            spawnBurst(182.0f, 68.0f, 34, C_GOLD, C_CYAN, 55.0f, 165.0f, true, 2);
            if (_m.count <= 0) { resolveOutcome(true, "TOLL PAID!!"); return; }
            _m.step = 3; _m.timerA = 0.62f; return;
        }
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = 0.65f; }
    } else if (_m.step == 3) {
        _m.px += (48.0f - _m.px) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.px = 48.0f; _m.step = 0; _m.timerA = 0.68f; }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossTollkeeper(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_STORM_CLIFF, _mgTime);
    gfx.drawTextOutlined(146, 4, "KEEPER", C_GOLD, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_GOLD : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }
    for (int i = 1; i <= 2; ++i) {
        if (!_m.eAlive[i]) continue;
        int wx = (int)_m.ex[i];
        gfx.fillCircleBlend50(wx, 86, 12, C_GOLD);
        gfx.fillTriangle(wx - 8, 92, wx, 74, wx + 8, 92, C_GOLD);
        gfx.fillTriangle(wx - 4, 92, wx, 78, wx + 4, 92, C_WHITE);
    }
    if (_m.step == 2 && _outcome == Outcome::PENDING) {
        int pulse = ((int)(_mgTime * 14.0f) & 1) ? 14 : 11;
        gfx.fillCircleBlend50(146, 74, pulse + 5, C_GOLD);
        gfx.fillCircle(146, 74, pulse, C_GOLD);
        gfx.drawRingThick(146, 74, pulse + 2, 2, C_WHITE);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "SMASH!! TAP!", C_EMERALD, C_OUTLINE, 2);
    }
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 3) ? ANIM_ATTACK : (_m.onGround ? ANIM_IDLE : ANIM_SPECIAL), _mgTime * 2.0f);
    gfx.fillEllipseShadow((int)_m.px, 94, _m.onGround ? 10 : 6, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, (int)_m.py, 1, false);

    AnimId bAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 3 ? ANIM_HIT : (_m.step == 2 ? ANIM_SPECIAL : (_m.step == 0 && _m.timerA < 0.35f ? ANIM_ATTACK : ANIM_IDLE)));
    uint8_t bFr = GfxCanvas::animFrame(SPR_TOLLKEEPER, bAnim, _mgTime * 1.5f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow((int)_m.ex[0], 94, 24, 5);
    gfx.drawSpriteFeet(SPR_TOLLKEEPER, bFr, (int)_m.ex[0], 94, 2, true, (_m.step == 3 && _m.timerA > 0.45f) ? TINT_WHITE : TINT_NONE);
}

// ---------- BOSS 4: 96x96 BRIAR HART ----------
void RedWareGame::updateMgBossHart(float dt, const InputState& in) {
    const float groundY = 94.0f;
    if ((_m.step == 0 || _m.step == 1) && in.justPressed && _m.onGround) {
        _m.pvy = -222.0f; _m.onGround = false;
        spawnBurst(_m.px, groundY, 6, C_EMERALD, C_GOLD, 18.0f, 55.0f, true, 1);
    }
    if (!_m.onGround) {
        _m.pvy += 640.0f * dt; _m.py += _m.pvy * dt;
        if (_m.py >= groundY) { _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true; }
    }
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1; _m.ex[1] = 166.0f; _m.evx[1] = -(152.0f + (3 - _m.count) * 22.0f); _m.eAlive[1] = true;
            addShake(3.2f);
        }
    } else if (_m.step == 1) {
        if (_m.eAlive[1]) {
            _m.ex[1] += _m.evx[1] * dt;
            if (fabsf(_m.ex[1] - _m.px) < 11.0f && _m.py > groundY - 14.0f) { resolveOutcome(false, "THORNED!"); return; }
            if (_m.ex[1] < -14.0f) _m.eAlive[1] = false;
        }
        if (!_m.eAlive[1]) {
            _m.step = 2; _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true;
            _m.targetCount = 0; _m.timerA = 1.65f; _m.ex[0] = 140.0f;
            addShake(4.2f); addFlash(C_EMERALD, 0.07f);
        }
    } else if (_m.step == 2) {
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.targetCount++; addShake(3.0f);
            spawnBurst(96.0f, 68.0f, 10, C_GOLD, C_EMERALD, 40.0f, 120.0f, false, 2);
            if (_m.targetCount >= 5) {
                _m.count--; addHitstop(0.10f); addFlash(C_WHITE, 0.10f); addShake(6.5f);
                spawnBurst(154.0f, 56.0f, 42, C_EMERALD, C_GOLD, 65.0f, 175.0f, true, 2);
                if (_m.count <= 0) { resolveOutcome(true, "HART FREED!!"); return; }
                _m.step = 3; _m.timerA = 0.65f; return;
            }
        }
        if (_m.timerA <= 0.0f) { resolveOutcome(false, "OVERPOWERED!"); return; }
    } else if (_m.step == 3) {
        _m.ex[0] += (194.0f - _m.ex[0]) * clampf(dt * 7.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.ex[0] = 194.0f; _m.step = 0; _m.timerA = 0.72f; }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossHart(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 10, 22, 18, 28, 12, 34);
    gfx.fillCircleBlend50(118, 36, 32, C_EMERALD);
    gfx.fillCircle(118, 36, 22, C_EMERALD);
    gfx.fillCircle(118, 36, 18, C_NIGHT);
    gfx.fillRect(0, 94, CANVAS_W, 14, rgb565BE(22, 36, 26));
    gfx.drawHLine(0, 94, CANVAS_W, C_EMERALD);

    gfx.drawTextOutlined(162, 4, "HART", C_EMERALD, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_EMERALD : rgb565BE(26, 42, 34));
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }
    if (_m.step == 1 && _m.eAlive[1]) {
        int bx = (int)_m.ex[1];
        gfx.fillCircleBlend50(bx, 86, 12, C_EMERALD);
        uint8_t brFr = GfxCanvas::animFrame(SPR_BRAMBLE, ANIM_ATTACK, _mgTime * 2.2f);
        gfx.drawSpriteFeet(SPR_BRAMBLE, brFr, bx, 94, 1, true, TINT_GREEN);
    }
    int clashJit = (_m.step == 2) ? (((int)(_mgTime * 48.0f) & 1) ? 2 : -2) : 0;
    AnimId hAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 3 ? ANIM_HIT : (_m.step == 2 ? ANIM_SPECIAL : (_m.step == 0 && _m.timerA < 0.35f ? ANIM_ATTACK : ANIM_IDLE)));
    uint8_t hFr = GfxCanvas::animFrame(SPR_BRIAR_HART, hAnim, _mgTime * 1.4f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow((int)_m.ex[0], 96, 36, 6);
    gfx.drawSpriteFeet(SPR_BRIAR_HART, hFr, (int)_m.ex[0] + clashJit, 98, 1, true, (_m.step == 3 && _m.timerA > 0.48f) ? TINT_WHITE : TINT_NONE);

    int rx = (_m.step == 2) ? (76 - clashJit) : (int)_m.px;
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 2) ? ANIM_ATTACK : (_m.onGround ? ANIM_IDLE : ANIM_SPECIAL), _mgTime * 2.2f);
    gfx.fillEllipseShadow(rx, 96, _m.onGround ? 10 : 6, 3);
    gfx.drawSpriteFeet(SPR_RED, rFr, rx, (int)_m.py, 1, false);

    if (_m.step == 2 && _outcome == Outcome::PENDING) {
        gfx.fillCircleBlend50(96, 72, 16, C_GOLD);
        gfx.fillCircle(96, 72, 6, C_WHITE);
        MgScenes::drawMeterBar(gfx, 42, 18, 108, 12, (float)_m.targetCount / 5.0f, C_EMERALD);
        bool blink = (((int)(_mgTime * 14.0f)) & 1) == 0;
        gfx.drawTextOutlined(48, 34, "CLASH! MASH!!", blink ? C_GOLD : C_WHITE, C_OUTLINE, 2);
    }
}

// ---------- BOSS 5: MEGA WITCH CAULDRON ----------
void RedWareGame::updateMgBossWitchBrew(float dt, const InputState& in) {
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;

    if ((_m.step == 0 || _m.step == 1) && in.justPressed && _m.cooldown <= 0.0f) {
        _m.actionTimer = 0.44f; // duck under high hex beam!
        _m.cooldown    = 0.48f;
    }

    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.ex[1] = 176.0f;
            _m.evx[1] = -(210.0f + (3 - _m.count) * 28.0f);
            _m.flagA = false;
            addShake(2.2f);
        }
    } else if (_m.step == 1) {
        _m.ex[1] += _m.evx[1] * dt;
        if (_m.ex[1] >= _m.px - 10.0f && _m.ex[1] <= _m.px + 12.0f) {
            if (_m.actionTimer <= 0.0f) { resolveOutcome(false, "HEXED!!"); return; }
            else if (!_m.flagA) { _m.flagA = true; spawnBurst(_m.px, 56.0f, 12, C_EMERALD, C_WHITE, 25.0f, 80.0f, false, 1); }
        }
        if (_m.ex[1] < -14.0f) {
            _m.step = 2; _m.timerA = 1.55f; // Cauldron exposed! TAP TO TIP IT!
        }
    } else if (_m.step == 2) {
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.count--; _m.px = 132.0f;
            addHitstop(0.09f); addFlash(C_EMERALD, 0.08f); addShake(5.5f);
            spawnBurst(154.0f, 76.0f, 36, C_EMERALD, C_VIOLET, 55.0f, 165.0f, true, 2);
            if (_m.count <= 0) { resolveOutcome(true, "BREW SPILLED!"); return; }
            _m.step = 3; _m.timerA = 0.62f; return;
        }
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = 0.65f; }
    } else if (_m.step == 3) {
        _m.px += (48.0f - _m.px) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.px = 48.0f; _m.step = 0; _m.timerA = 0.65f; }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossWitchBrew(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_WITCH_LAB, _mgTime);
    gfx.drawTextOutlined(156, 4, "WITCH", C_EMERALD, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_EMERALD : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    MgScenes::drawCauldron(gfx, 154, 76, _mgTime, (_m.step == 2) ? C_GOLD : C_EMERALD);
    if (_m.step == 2 && _outcome == Outcome::PENDING) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "TIP POT!! TAP!", C_GOLD, C_OUTLINE, 2);
    }

    uint8_t wFr = GfxCanvas::animFrame(SPR_WITCH, (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 3 ? ANIM_HIT : ANIM_ATTACK), _mgTime * 1.6f, _outcome != Outcome::WON);
    gfx.drawSpriteFeet(SPR_WITCH, wFr, (int)_m.ex[0], 92, 2, true, (_m.step == 3 && _m.timerA > 0.45f) ? TINT_WHITE : TINT_NONE);

    if (_m.step == 0 && _m.timerA < 0.30f) {
        gfx.drawDottedLine(176, 56, 16, 56, C_VIOLET, 5);
        gfx.drawTextOutlined(170, 26, "DUCK!", C_PINK, C_OUTLINE, 1);
    }
    if (_m.step == 1) {
        int bx = (int)_m.ex[1];
        gfx.fillCircleBlend50(bx, 56, 11, C_VIOLET);
        gfx.fillCircle(bx, 56, 6, C_PINK);
        gfx.fillCircle(bx, 56, 3, C_WHITE);
    }

    bool ducking = (_m.actionTimer > 0.0f && (_m.step == 0 || _m.step == 1));
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 3) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
    if (ducking) gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 108, 1, false);
    else         gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 92, 2, false);
}

// ---------- BOSS 6: ROGUE HUNTER 3-ROUND QUICK-DRAW ----------
void RedWareGame::updateMgBossHunterDuel(float dt, const InputState& in) {
    if (_m.step == 0) {
        _m.timerA -= dt;
        if (_mgTime > 0.28f && in.justPressed) {
            resolveOutcome(false, "FOUL DRAW!");
            return;
        }
        if (_m.timerA <= 0.0f) {
            _m.step = 1;
            _m.timerB = 0.62f - (3 - _m.count) * 0.09f;
            addFlash(C_WHITE, 0.07f);
            addShake(3.0f);
        }
    } else if (_m.step == 1) {
        _m.timerB -= dt;
        if (in.justPressed) {
            _m.count--;
            _m.px = 186.0f;
            addHitstop(0.09f); addFlash(C_GOLD, 0.08f); addShake(5.0f);
            spawnBurst(208.0f, 64.0f, 30, C_GOLD, C_WHITE, 55.0f, 160.0f, false, 2);
            if (_m.count <= 0) { resolveOutcome(true, "DUEL MASTER!"); return; }
            _m.step = 2; _m.timerA = 0.72f;
            return;
        }
        if (_m.timerB <= 0.0f) { resolveOutcome(false, "OUTDRAWN!"); return; }
    } else if (_m.step == 2) {
        _m.px += (56.0f - _m.px) * clampf(dt * 7.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.px = 56.0f; _m.step = 0; _m.timerA = randf(0.85f, 1.65f);
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossHunterDuel(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_DAWN_CANYON, _mgTime);
    gfx.fillRect(0, 0, CANVAS_W, 13, C_BLACK);
    gfx.fillRect(0, 92, CANVAS_W, 15, C_BLACK);

    gfx.drawTextOutlined(146, 3, "HUNTER", C_AMBER, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 6, 4, (i < _m.count) ? C_AMBER : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 6, 5, C_WHITE);
    }

    uint8_t rFr = GfxCanvas::animFrame(SPR_RED,    (_m.step == 2) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.6f);
    uint8_t hFr = GfxCanvas::animFrame(SPR_HUNTER, (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 2 ? ANIM_HIT : ANIM_SPECIAL), _mgTime * 1.5f, _outcome != Outcome::WON);
    gfx.drawSpriteFeet(SPR_RED,    rFr, (int)_m.px,    92, 2, false);
    gfx.drawSpriteFeet(SPR_HUNTER, hFr, (int)_m.ex[0], 92, 2, true, (_m.step == 2 && _m.timerA > 0.55f) ? TINT_WHITE : TINT_NONE);

    if (_m.step == 1 && _outcome == Outcome::PENDING) {
        gfx.fillCircle(CANVAS_CX, 50, 20, C_CRIMSON);
        gfx.drawRingThick(CANVAS_CX, 50, 21, 2, C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 39, "!", C_WHITE, C_OUTLINE, 3);
    } else if (_m.step == 0 && _bannerTimer <= 0.0f) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 22, "WAIT FOR !", C_CREAM, C_OUTLINE, 1);
    }
}

// ---------- BOSS 7: 8-BIT MECHA WOLF (RETRO SHOOTER BOSS!) ----------
void RedWareGame::updateMgBossRetroMecha(float dt, const InputState& in) {
    // Player cannon sweeps left-right smoothly along bottom; tap fires vertical neon bolt!
    _m.px += _m.pvx * dt;
    if (_m.px > 236.0f) { _m.px = 236.0f; _m.pvx = -fabsf(_m.pvx); }
    if (_m.px < 32.0f)  { _m.px = 32.0f;  _m.pvx =  fabsf(_m.pvx); }

    // Mecha Wolf patrols across top!
    _m.ex[0] += _m.evx[0] * dt;
    if (_m.ex[0] > 220.0f) { _m.ex[0] = 220.0f; _m.evx[0] = -fabsf(_m.evx[0]); }
    if (_m.ex[0] < 48.0f)  { _m.ex[0] = 48.0f;  _m.evx[0] =  fabsf(_m.evx[0]); }

    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (in.justPressed && !_m.eAlive[1]) {
        _m.eAlive[1] = true;
        _m.ex[1] = _m.px;
        _m.ey[1] = 86.0f;
        spawnBurst(_m.px, 86.0f, 5, C_CYAN, C_WHITE, 15.0f, 45.0f, false, 1);
    }
    if (_m.eAlive[1]) {
        _m.ey[1] -= 235.0f * dt;
        if (fabsf(_m.ex[1] - _m.ex[0]) < 24.0f && _m.ey[1] <= 46.0f) {
            _m.eAlive[1] = false;
            _m.count--;
            _m.actionTimer = 0.25f;
            addHitstop(0.07f); addShake(4.5f);
            spawnBurst(_m.ex[0], 34.0f, 28, C_CYAN, C_GOLD, 50.0f, 150.0f, false, 2);
            if (_m.count <= 0) { resolveOutcome(true, "MECHA KO!!"); return; }
            _m.evx[0] *= 1.18f;
        } else if (_m.ey[1] < 4.0f) {
            _m.eAlive[1] = false;
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossRetroMecha(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_RETRO_CRT, _mgTime);
    gfx.drawTextOutlined(146, 5, "MECHA", C_CYAN, C_OUTLINE, 1);
    for (int i = 0; i < 4; ++i) {
        gfx.fillRect(192 + i * 14, 5, 10, 6, (i < _m.count) ? C_EMERALD : C_STONE_DK);
    }

    // Giant 8-bit Mecha Wolf Boss at top!
    uint8_t bFr = GfxCanvas::animFrame(SPR_WOLF_BOSS, (_outcome == Outcome::WON) ? ANIM_DEATH : ANIM_ATTACK, _mgTime * 1.8f, _outcome != Outcome::WON);
    gfx.drawSprite(SPR_WOLF_BOSS, bFr, (int)_m.ex[0], 34, 1, false, (_m.actionTimer > 0.0f) ? TINT_WHITE : TINT_CYAN);
    gfx.drawRect((int)_m.ex[0] - 24, 14, 48, 36, C_CYAN);

    // Player neon laser bolt
    if (_m.eAlive[1]) {
        gfx.fillRect((int)_m.ex[1] - 2, (int)_m.ey[1] - 6, 4, 12, C_GOLD);
        gfx.drawVLine((int)_m.ex[1], (int)_m.ey[1] - 8, 16, C_WHITE);
    }

    // Red's arcade starfighter cannon at bottom!
    int sx = (int)_m.px;
    gfx.fillTriangle(sx, 82, sx - 12, 98, sx + 12, 98, C_RED_BRIGHT);
    gfx.fillRect(sx - 3, 86, 6, 10, C_WHITE);
    gfx.drawDottedLine(sx, 80, sx, 48, C_GOLD, 6);
}

// ---------- BOSS 8: FINAL BLOOD-MOON ALPHA (PARRY -> CLASH -> SLASH FINALE!) ----------
void RedWareGame::updateMgBossFinalWolf(float dt, const InputState& in) {
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;

    if (_m.count == 3) {
        // PHASE 1: Lunge Parry!
        if (_m.step == 0) {
            _m.timerA -= dt;
            if (_m.timerA <= 0.0f) { _m.step = 1; _m.evx[0] = -255.0f; addShake(2.5f); }
        } else {
            _m.ex[0] += _m.evx[0] * dt;
            if (_m.cooldown <= 0.0f && in.justPressed) {
                _m.actionTimer = 0.22f;
                if (_m.ex[0] >= 50.0f && _m.ex[0] <= 128.0f) {
                    _m.count = 2; _m.step = 0; _m.targetCount = 0; _m.timerA = 1.75f; _m.ex[0] = 128.0f;
                    addHitstop(0.10f); addFlash(C_WHITE, 0.09f); addShake(5.5f);
                    spawnBurst(108.0f, 66.0f, 30, C_GOLD, C_RED_BRIGHT, 60.0f, 165.0f, true, 2);
                    return;
                } else { _m.cooldown = 0.24f; }
            }
            if (_m.ex[0] < 50.0f) { resolveOutcome(false, "CRUSHED!"); return; }
        }
    } else if (_m.count == 2) {
        // PHASE 2: Rapid Mash Power Clash (6 mashes)!
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.targetCount++; addShake(3.0f);
            spawnBurst(96.0f, 68.0f, 10, C_GOLD, C_CRIMSON, 45.0f, 130.0f, false, 2);
            if (_m.targetCount >= 6) {
                _m.count = 1; _m.step = 0; _m.ex[0] = 208.0f;
                _m.timerA = randf(0.85f, 1.45f); _m.timerB = 0.56f;
                addHitstop(0.10f); addFlash(C_GOLD, 0.09f); addShake(6.0f);
                return;
            }
        }
        if (_m.timerA <= 0.0f) { resolveOutcome(false, "OVERPOWERED!"); return; }
    } else if (_m.count == 1) {
        // PHASE 3: Quick-Draw Blood Moon Finisher!
        if (_m.step == 0) {
            _m.timerA -= dt;
            if (_m.timerA <= 0.0f) { _m.step = 1; addFlash(C_WHITE, 0.07f); addShake(3.0f); }
        } else {
            _m.timerB -= dt;
            if (in.justPressed) {
                _m.count = 0; _m.px = 232.0f;
                addHitstop(0.12f); addFlash(C_WHITE, 0.14f); addShake(8.0f);
                spawnBurst(204.0f, 62.0f, 52, C_GOLD, C_RED_BRIGHT, 70.0f, 190.0f, true, 2);
                resolveOutcome(true, "LEGENDARY!!");
                return;
            }
            if (_m.timerB <= 0.0f) { resolveOutcome(false, "TOO SLOW!"); return; }
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossFinalWolf(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 46, 4, 18, 92, 12, 28);
    gfx.fillCircleBlend50(CANVAS_CX, 46, 44, C_CRIMSON);
    gfx.fillCircle(CANVAS_CX, 46, 34, C_RED_BRIGHT);
    gfx.fillRect(0, 94, CANVAS_W, 14, C_NIGHT);
    gfx.drawHLine(0, 94, CANVAS_W, C_GOLD);

    gfx.drawTextOutlined(146, 4, "ALPHA", C_GOLD, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_GOLD : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }

    int jit = (_m.count == 2) ? (((int)(_mgTime * 50.0f) & 1) ? 2 : -2) : 0;
    AnimId bAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.count == 2 ? ANIM_SPECIAL : ANIM_ATTACK);
    uint8_t bFr = GfxCanvas::animFrame(SPR_WOLF_BOSS, bAnim, _mgTime * 1.8f, _outcome != Outcome::WON);
    gfx.drawSpriteFeet(SPR_WOLF_BOSS, bFr, (int)_m.ex[0] + jit, 96, 2, true,
                       (_m.count == 1 && _m.step == 1) ? TINT_GOLD : TINT_NONE);

    int rx = (_m.count == 2) ? (76 - jit) : (int)_m.px;
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.count == 2 || _m.actionTimer > 0.0f || _outcome == Outcome::WON) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_RED, rFr, rx, 96, 2, _outcome == Outcome::WON);

    if (_m.count == 3 && _m.step == 1 && _m.ex[0] <= 128.0f) {
        gfx.drawTextOutlinedCentered(CANVAS_CX, 20, "PARRY NOW!", C_EMERALD, C_OUTLINE, 2);
    } else if (_m.count == 2) {
        MgScenes::drawMeterBar(gfx, 64, 18, 120, 12, (float)_m.targetCount / 6.0f, C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 34, "MASH CLASH!!", C_GOLD, C_OUTLINE, 2);
    } else if (_m.count == 1 && _m.step == 1 && _outcome == Outcome::PENDING) {
        gfx.fillCircle(CANVAS_CX, 50, 22, C_CRIMSON);
        gfx.drawRingThick(CANVAS_CX, 50, 23, 2, C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 38, "!", C_WHITE, C_OUTLINE, 3);
    } else if (_outcome == Outcome::WON) {
        gfx.drawLine(24, 78, 250, 32, C_WHITE, 3);
        gfx.drawLine(24, 81, 250, 35, C_GOLD, 2);
    }
}

// ---------- BOSS 9: CAVE BEAR KING (RED-LIGHT SPRINT + 3 BONKS!) ----------
void RedWareGame::updateMgBossBearKing(float dt, const InputState& in) {
    if (_m.step == 3) {
        _m.px += (30.0f - _m.px) * clampf(dt * 8.0f, 0.0f, 1.0f);
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) { _m.px = 30.0f; _m.step = 0; _m.timerA = 0.85f; }
        return;
    }
    if (in.down) _m.px += (112.0f + (3 - _m.count) * 12.0f) * dt;
    _m.timerA -= dt;
    if (_m.step == 0 && _m.timerA <= 0.0f) { _m.step = 1; _m.timerA = 0.46f; }
    else if (_m.step == 1 && _m.timerA <= 0.0f) { _m.step = 2; _m.timerA = 0.65f; _m.timerB = 0.0f; addShake(2.2f); }
    else if (_m.step == 2) {
        _m.timerB += dt;
        if (in.down && _m.timerB > 0.085f) { resolveOutcome(false, "BEAR MAUL!"); return; }
        if (_m.timerA <= 0.0f) { _m.step = 0; _m.timerA = 0.82f; }
    }
    if (_m.px >= 176.0f) {
        _m.count--;
        addHitstop(0.08f); addFlash(C_GOLD, 0.08f); addShake(5.5f);
        spawnBurst(202.0f, 68.0f, 32, C_GOLD, C_AMBER, 55.0f, 160.0f, true, 2);
        if (_m.count <= 0) { resolveOutcome(true, "BEAR KO!!"); return; }
        _m.step = 3; _m.timerA = 0.60f;
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossBearKing(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_AUTUMN_GROVE, _mgTime);
    gfx.drawTextOutlined(156, 4, "BEAR", C_AMBER, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_AMBER : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }
    AnimId bAnim = (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 3 ? ANIM_HIT : (_m.step == 2 ? ANIM_ATTACK : ANIM_IDLE));
    uint8_t bFr = GfxCanvas::animFrame(SPR_BEAR, bAnim, _mgTime * 1.5f, _outcome != Outcome::WON);
    gfx.fillEllipseShadow(208, 92, 26, 5);
    gfx.drawSpriteFeet(SPR_BEAR, bFr, 208, 92, 2, true, (_m.step == 2) ? TINT_CRIMSON : ((_m.step == 3 && _m.timerA > 0.42f) ? TINT_WHITE : TINT_NONE));
    if (_m.step == 0) gfx.drawTextOutlined(194, 18, "ZZZ", C_CYAN, C_OUTLINE, 1);
    else if (_m.step == 1) gfx.drawTextOutlined(194, 14, "?!", C_GOLD, C_OUTLINE, 2);
    else if (_m.step == 2) gfx.drawTextOutlinedCentered(CANVAS_CX, 16, "STOP!!", C_RED_BRIGHT, C_OUTLINE, 2);

    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.step == 3) ? ANIM_ATTACK : (_btnDownVisual ? ANIM_RUN : ANIM_IDLE), _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_RED, rFr, (int)_m.px, 94, 1, false);
}

// ---------- BOSS 10: ANCIENT TREE TITAN (3 TIMBER CLEAVES!) ----------
void RedWareGame::updateMgBossTreeTitan(float dt, const InputState& in) {
    if (_m.step == 1) {
        _m.timerA -= dt;
        if (_m.timerA <= 0.0f) {
            _m.step = 0;
            float w = 48.0f - (3 - _m.count) * 9.0f;
            _m.ex[0] = randf(68.0f, 198.0f - w);
            _m.ex[1] = w;
            _m.valueB = (220.0f + (3 - _m.count) * 48.0f);
        }
        return;
    }
    _m.valueA += _m.valueB * dt;
    if (_m.valueA >= 234.0f) { _m.valueA = 234.0f; _m.valueB = -fabsf(_m.valueB); }
    if (_m.valueA <= 34.0f)  { _m.valueA = 34.0f;  _m.valueB =  fabsf(_m.valueB); }

    if (_mgTime > 0.22f && in.justPressed) {
        if (_m.valueA >= _m.ex[0] - 4.0f && _m.valueA <= _m.ex[0] + _m.ex[1] + 4.0f) {
            _m.count--;
            addHitstop(0.08f); addFlash(C_GOLD, 0.07f); addShake(5.5f);
            spawnBurst(184.0f, 54.0f, 32, C_AMBER, C_GRASS_HI, 55.0f, 160.0f, true, 2);
            if (_m.count <= 0) { resolveOutcome(true, "TIMBER TITAN!"); return; }
            _m.step = 1; _m.timerA = 0.55f;
        } else {
            resolveOutcome(false, "AXE BROKE!"); return;
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossTreeTitan(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_WOOD_WORKSHOP, _mgTime);
    gfx.drawTextOutlined(154, 4, "TITAN", C_GRASS_HI, C_OUTLINE, 1);
    for (int i = 0; i < 3; ++i) {
        gfx.fillCircle(206 + i * 14, 7, 4, (i < _m.count) ? C_GRASS_HI : C_STONE_DK);
        gfx.drawCircle(206 + i * 14, 7, 5, C_WHITE);
    }
    uint8_t wcFr = GfxCanvas::animFrame(SPR_WOODCUTTER, (_m.step == 1) ? ANIM_ATTACK : ANIM_IDLE, _mgTime * 1.8f);
    uint8_t trFr = GfxCanvas::animFrame(SPR_TREE, (_outcome == Outcome::WON) ? ANIM_DEATH : (_m.step == 1 ? ANIM_HIT : ANIM_SPECIAL), _mgTime * 1.5f, _outcome != Outcome::WON);
    gfx.drawSpriteFeet(SPR_WOODCUTTER, wcFr, 86, 86, 2, false);
    gfx.drawSpriteFeet(SPR_TREE, trFr, 184, 86, 2, true, (_m.step == 1 && _m.timerA > 0.38f) ? TINT_WHITE : TINT_NONE);

    float z0 = (_m.ex[0] - 34.0f) / 200.0f;
    float z1 = (_m.ex[0] + _m.ex[1] - 34.0f) / 200.0f;
    MgScenes::drawSweetMeter(gfx, 32, 90, 204, 12, (_m.valueA - 34.0f) / 200.0f, z0, z1);
}

// ---------- BOSS 11: PHANTOM GRAVEYARD KING (5-SPIRIT LANTERN BLITZ!) ----------
void RedWareGame::updateMgBossGhostKing(float dt, const InputState& in) {
    if (_m.actionTimer > 0.0f) _m.actionTimer -= dt;
    if (_m.cooldown > 0.0f) _m.cooldown -= dt;
    _m.valueA += (_m.valueB + (5 - _m.targetCount) * 0.28f) * dt;
    if (_m.valueA > 6.283185f) _m.valueA -= 6.283185f;

    if (_mgTime > 0.22f && _m.cooldown <= 0.0f && in.justPressed) {
        _m.actionTimer = 0.20f;
        bool hit = false;
        for (int i = 0; i < 5; ++i) {
            if (!_m.eAlive[i]) continue;
            float diff = fmodf(_m.valueA - _m.ex[i] + 9.424778f, 6.283185f) - 3.141593f;
            if (fabsf(diff) <= 0.52f) {
                _m.eAlive[i] = false; _m.targetCount--; hit = true;
                float gx = CANVAS_CX + cosf(_m.ex[i]) * 82.0f;
                float gy = 54.0f     + sinf(_m.ex[i]) * 36.0f;
                addShake(3.8f); addFlash(C_CYAN, 0.06f);
                spawnBurst(gx, gy, 24, C_CYAN, C_WHITE, 45.0f, 140.0f, false, 2);
                break;
            }
        }
        if (hit && _m.targetCount <= 0) { addHitstop(0.09f); resolveOutcome(true, "EXORCISED!!"); return; }
        if (!hit) { _m.cooldown = 0.22f; addShake(1.6f); }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "HAUNTED!");
}

void RedWareGame::renderMgBossGhostKing(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_GRAVEYARD_MIST, _mgTime);
    gfx.drawTextOutlined(140, 4, "GHOSTS", C_CYAN, C_OUTLINE, 1);
    for (int i = 0; i < 5; ++i) {
        gfx.fillCircle(192 + i * 12, 7, 3, (i < _m.targetCount) ? C_CYAN : C_STONE_DK);
    }
    int cx = CANVAS_CX, cy = 54;
    float a0 = _m.valueA - 0.34f, a1 = _m.valueA + 0.34f;
    gfx.fillTriangle(cx, cy, cx + (int)(cosf(a0) * 114), cy + (int)(sinf(a0) * 58),
                     cx + (int)(cosf(a1) * 114), cy + (int)(sinf(a1) * 58), (_m.actionTimer > 0.0f) ? C_WHITE : C_GOLD, true);
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.actionTimer > 0.0f) ? ANIM_SPECIAL : ANIM_IDLE, _mgTime * 1.6f);
    gfx.drawSprite(SPR_RED, rFr, cx, cy, 1, cosf(_m.valueA) < 0.0f);

    for (int i = 0; i < 5; ++i) {
        if (!_m.eAlive[i]) continue;
        float gx = cx + cosf(_m.ex[i]) * 82.0f;
        float gy = cy + sinf(_m.ex[i]) * 36.0f + sinf(_mgTime * 5.0f + i) * 3.0f;
        float diff = fmodf(_m.valueA - _m.ex[i] + 9.424778f, 6.283185f) - 3.141593f;
        bool lit = (fabsf(diff) <= 0.52f);
        uint8_t gFr = GfxCanvas::animFrame(SPR_GHOST_HUNTER, lit ? ANIM_HIT : ANIM_IDLE, _mgTime * 1.8f);
        gfx.drawSprite(SPR_GHOST_HUNTER, gFr, (int)gx, (int)gy, 1, gx > cx, lit ? TINT_CYAN : TINT_SILHOUETTE);
        if (lit) gfx.drawRingThick((int)gx, (int)gy, 16, 2, C_GOLD);
    }
}

// ---------- BOSS 12: MOONLIT ROOFTOP CAT CHASE (4 CHIMNEYS + BELL!) ----------
void RedWareGame::updateMgBossCatChase(float dt, const InputState& in) {
    const float groundY = 88.0f;
    if (in.justPressed && _m.onGround) {
        _m.pvy = -224.0f; _m.onGround = false;
        spawnBurst(_m.px, groundY, 6, C_GOLD, C_WHITE, 18.0f, 55.0f, true, 1);
    }
    if (!_m.onGround) {
        _m.pvy += 640.0f * dt; _m.py += _m.pvy * dt;
        if (_m.py >= groundY) { _m.py = groundY; _m.pvy = 0.0f; _m.onGround = true; }
    }
    float spd = 148.0f * (0.92f + 0.08f * _speedMult);
    for (int i = 0; i < 4; ++i) {
        _m.ex[i] -= spd * dt;
        if (fabsf(_m.ex[i] - _m.px) < 11.0f && _m.py > groundY - 16.0f) {
            resolveOutcome(false, "TRIPPED!"); return;
        }
    }
    _m.ex[4] -= spd * dt;
    if (_m.ex[4] <= _m.px + 14.0f) {
        addHitstop(0.08f);
        spawnBurst(_m.px, _m.py - 16.0f, 36, C_GOLD, C_CYAN, 55.0f, 165.0f, true, 2);
        resolveOutcome(true, "ROOF MASTER!");
        return;
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossCatChase(GfxCanvas& gfx) {
    MgScenes::drawBg(gfx, BG_ROOFTOP_NIGHT, _mgTime);
    gfx.fillRect(0, 88, CANVAS_W, 20, rgb565BE(44, 28, 52));
    gfx.drawHLine(0, 88, CANVAS_W, C_VIOLET);

    for (int i = 0; i < 4; ++i) {
        int cx = (int)_m.ex[i];
        if (cx < -16 || cx > 280) continue;
        gfx.fillRect(cx - 8, 70, 16, 18, C_BRICK);
        gfx.fillRect(cx - 10, 68, 20, 4, C_STONE);
        gfx.drawRect(cx - 8, 70, 16, 18, C_OUTLINE);
    }
    // Golden Bell Finish Goal!
    int bx = (int)_m.ex[4];
    if (bx < 280) {
        gfx.fillCircleBlend50(bx, 62, 16, C_GOLD);
        gfx.fillCircle(bx, 62, 10, C_GOLD);
        gfx.drawCircle(bx, 62, 10, C_WHITE);
    }
    uint8_t cFr = GfxCanvas::animFrame(SPR_CAT_WOMAN, _m.onGround ? ANIM_RUN : ANIM_SPECIAL, _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_CAT_WOMAN, cFr, (int)_m.px, (int)_m.py + 2, 1, false);
}

// ---------- BOSS 13: GRAND FINALE 4-PHASE WARIOWARE MIX! ----------
void RedWareGame::updateMgBossMegaMix(float dt, const InputState& in) {
    const float groundY = 94.0f;
    if (_m.count == 4) {
        // Phase 1: Jump Briar Wave!
        if (in.justPressed && _m.onGround) { _m.pvy = -222.0f; _m.onGround = false; }
        if (!_m.onGround) { _m.pvy += 640.0f * dt; _m.py += _m.pvy * dt; if (_m.py >= groundY) { _m.py = groundY; _m.pvy = 0; _m.onGround = true; } }
        _m.ex[1] -= 168.0f * dt;
        if (fabsf(_m.ex[1] - _m.px) < 11.0f && _m.py > groundY - 14.0f) { resolveOutcome(false, "HIT WAVE!"); return; }
        if (_m.ex[1] < -12.0f) {
            _m.count = 3; _m.py = groundY; _m.onGround = true; _m.ex[1] = 196.0f; _m.step = 0;
            addFlash(C_VIOLET, 0.06f);
        }
    } else if (_m.count == 3) {
        // Phase 2: Reflect Bell Orb!
        if (_m.step == 0) {
            _m.ex[1] -= 190.0f * dt;
            if (in.justPressed && _m.ex[1] >= 44.0f && _m.ex[1] <= 116.0f) {
                _m.step = 1; addHitstop(0.07f); addFlash(C_WHITE, 0.06f);
            }
            if (_m.ex[1] < 38.0f) { resolveOutcome(false, "CURSED!"); return; }
        } else {
            _m.ex[1] += 360.0f * dt;
            if (_m.ex[1] >= 186.0f) {
                _m.count = 2; _m.targetCount = 0; _m.timerA = 1.85f; _m.ex[0] = 140.0f;
                addHitstop(0.08f); addShake(5.5f);
                spawnBurst(190.0f, 64.0f, 30, C_GOLD, C_VIOLET, 55.0f, 160.0f, true, 2);
            }
        }
    } else if (_m.count == 2) {
        // Phase 3: Antler Clash Mash (6 mashes)!
        _m.timerA -= dt;
        if (in.justPressed) {
            _m.targetCount++; addShake(2.8f);
            spawnBurst(96.0f, 70.0f, 10, C_EMERALD, C_GOLD, 40.0f, 120.0f, false, 2);
            if (_m.targetCount >= 6) {
                _m.count = 1; _m.ex[0] = 200.0f; _m.step = 0; _m.timerA = randf(0.8f, 1.35f); _m.timerB = 0.58f;
                addHitstop(0.09f); addFlash(C_EMERALD, 0.08f);
            }
        }
        if (_m.timerA <= 0.0f) { resolveOutcome(false, "OVERPOWERED!"); return; }
    } else if (_m.count == 1) {
        // Phase 4: Blood-Moon Quick-Draw Finisher!
        if (_m.step == 0) {
            _m.timerA -= dt;
            if (_m.timerA <= 0.0f) { _m.step = 1; addFlash(C_WHITE, 0.08f); addShake(3.0f); }
        } else {
            _m.timerB -= dt;
            if (in.justPressed) {
                _m.count = 0; _m.px = 232.0f;
                addHitstop(0.12f); addFlash(C_WHITE, 0.14f); addShake(8.0f);
                spawnBurst(194.0f, 58.0f, 56, C_GOLD, C_EMERALD, 70.0f, 195.0f, true, 2);
                resolveOutcome(true, "GRAND CHAMP!!");
                return;
            }
            if (_m.timerB <= 0.0f) { resolveOutcome(false, "TOO SLOW!"); return; }
        }
    }
    if (_mgTime >= _mgDuration) resolveOutcome(false, "TIME UP!");
}

void RedWareGame::renderMgBossMegaMix(GfxCanvas& gfx) {
    gfx.fillGradientV(0, 96, 36, 6, 48, 12, 26, 38);
    gfx.fillCircleBlend50(CANVAS_CX, 44, 40, (_m.count == 1) ? C_CRIMSON : C_GOLD);
    gfx.fillRect(0, 94, CANVAS_W, 14, C_NIGHT);
    gfx.drawHLine(0, 94, CANVAS_W, C_GOLD);

    gfx.drawTextOutlined(138, 4, "FINAL", C_GOLD, C_OUTLINE, 1);
    for (int i = 0; i < 4; ++i) {
        gfx.fillCircle(192 + i * 14, 7, 4, (i < _m.count) ? C_GOLD : C_STONE_DK);
        gfx.drawCircle(192 + i * 14, 7, 5, C_WHITE);
    }

    // Colossal 96x96 Briar Hart Boss!
    uint8_t hFr = GfxCanvas::animFrame(SPR_BRIAR_HART, (_outcome == Outcome::WON) ? ANIM_DEATH : ANIM_SPECIAL, _mgTime * 1.6f, _outcome != Outcome::WON);
    gfx.drawSpriteFeet(SPR_BRIAR_HART, hFr, (int)_m.ex[0], 98, 1, true);

    int rx = (_m.count == 2) ? 76 : (int)_m.px;
    uint8_t rFr = GfxCanvas::animFrame(SPR_RED, (_m.count == 2 || _outcome == Outcome::WON) ? ANIM_ATTACK : (_m.onGround ? ANIM_IDLE : ANIM_SPECIAL), _mgTime * 2.0f);
    gfx.drawSpriteFeet(SPR_RED, rFr, rx, (int)_m.py, 1, _outcome == Outcome::WON);

    if (_m.count == 4) {
        gfx.fillCircleBlend50((int)_m.ex[1], 86, 12, C_EMERALD);
        gfx.fillTriangle((int)_m.ex[1] - 8, 94, (int)_m.ex[1], 74, (int)_m.ex[1] + 8, 94, C_EMERALD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 18, "JUMP!!", C_EMERALD, C_OUTLINE, 2);
    } else if (_m.count == 3) {
        gfx.drawRingThick(74, 74, 18, 2, C_CYAN);
        gfx.fillCircle((int)_m.ex[1], 74, 8, (_m.step == 1) ? C_GOLD : C_VIOLET);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 18, "BAT BACK!", C_CYAN, C_OUTLINE, 2);
    } else if (_m.count == 2) {
        MgScenes::drawMeterBar(gfx, 56, 16, 120, 12, (float)_m.targetCount / 6.0f, C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 32, "MASH CLASH!", C_GOLD, C_OUTLINE, 2);
    } else if (_m.count == 1 && _m.step == 1 && _outcome == Outcome::PENDING) {
        gfx.fillCircle(CANVAS_CX, 50, 22, C_CRIMSON);
        gfx.drawRingThick(CANVAS_CX, 50, 23, 2, C_GOLD);
        gfx.drawTextOutlinedCentered(CANVAS_CX, 38, "!", C_WHITE, C_OUTLINE, 3);
    }
}
