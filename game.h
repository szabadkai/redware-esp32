#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "input_hw.h"
#include "gfx_canvas.h"
#include "mg_catalog.h"

class DisplayRM67162;

enum class GamePhase : uint8_t {
    TITLE = 0,
    INTERMISSION,
    MICROGAME,
    GAME_OVER
};

enum class Outcome : uint8_t {
    PENDING = 0,
    WON,
    LOST
};

struct Particle {
    float x, y;
    float vx, vy;
    float life, maxLife;
    uint16_t color;
    uint8_t size;
    bool gravity;
};

struct TouchRipple {
    float x, y;
    float r;
    float alpha;
};

class RedWareGame {
public:
    void begin(DisplayRM67162* display);
    void update(float dt, const InputState& in);
    void render(GfxCanvas& gfx);

private:
    static constexpr int MAX_LIVES     = 4;
    static constexpr int MAX_PARTICLES = 72;
    static constexpr int MAX_RIPPLES   = 6;
    static constexpr int NUM_BOSSES    = 8;
    static constexpr int SEEN_BYTES    = 16; // 128 bits >= 100 microgames!

    // Deck, NVS & flow helpers
    void loadPrefs();
    void saveBestScore();
    void saveFlipPref();
    void markSeen(MicrogameId id);
    bool isSeen(MicrogameId id) const;
    int  countSeen() const;
    void startNewRun();
    void refillDeck();
    MicrogameId pickNextMicrogame();
    void startIntermission(bool showSpeedUp, bool showBossBanner, bool prevWon, bool wasFirst);
    void startMicrogame(MicrogameId id);
    void resolveOutcome(bool won, const char* callout);

    // Visual juice helpers
    void addShake(float amount);
    void addFlash(uint16_t colBE, float dur);
    void addHitstop(float dur);
    void spawnBurst(float x, float y, int count, uint16_t colA, uint16_t colB,
                    float speedMin, float speedMax, bool grav = true, uint8_t size = 2);
    void spawnRipple(int x, int y);
    void updateParticles(float dt);
    void renderParticles(GfxCanvas& gfx);
    void renderRipples(GfxCanvas& gfx);

    // Phase updates & renders
    void updateTitle(float dt, const InputState& in);
    void updateIntermission(float dt, const InputState& in);
    void updateMicrogame(float dt, const InputState& in);
    void updateGameOver(float dt, const InputState& in);

    void renderTitle(GfxCanvas& gfx);
    void renderIntermission(GfxCanvas& gfx);
    void renderMicrogame(GfxCanvas& gfx);
    void renderGameOver(GfxCanvas& gfx);

    // Modular microgame pack initializers / updaters / renderers
    void initMicrogameState();
    bool initPack1();
    bool initPack2();
    bool initPack3();
    bool initBosses();

    // New 7 Stage Packs (68 microgames) — self-contained init/update/render dispatchers!
    bool initStageCottage();
    void updateStageCottage(float dt, const InputState& in);
    void renderStageCottage(GfxCanvas& gfx);

    bool initStageCamp();
    void updateStageCamp(float dt, const InputState& in);
    void renderStageCamp(GfxCanvas& gfx);

    bool initStageWitch();
    void updateStageWitch(float dt, const InputState& in);
    void renderStageWitch(GfxCanvas& gfx);

    bool initStageHunter();
    void updateStageHunter(float dt, const InputState& in);
    void renderStageHunter(GfxCanvas& gfx);

    bool initStageCarnival();
    void updateStageCarnival(float dt, const InputState& in);
    void renderStageCarnival(GfxCanvas& gfx);

    bool initStageRetro();
    void updateStageRetro(float dt, const InputState& in);
    void renderStageRetro(GfxCanvas& gfx);

    bool initStageAbsurd();
    void updateStageAbsurd(float dt, const InputState& in);
    void renderStageAbsurd(GfxCanvas& gfx);

    // Original Pack 1 (mg_pack1.cpp)
    void updateMgJump(float dt, const InputState& in);
    void updateMgSlash(float dt, const InputState& in);
    void updateMgHide(float dt, const InputState& in);
    void updateMgChop(float dt, const InputState& in);
    void updateMgImpostor(float dt, const InputState& in);
    void updateMgMash(float dt, const InputState& in);
    void updateMgWisp(float dt, const InputState& in);
    void updateMgFlappy(float dt, const InputState& in);
    void updateMgSpores(float dt, const InputState& in);
    void updateMgBear(float dt, const InputState& in);
    void renderMgJump(GfxCanvas& gfx);
    void renderMgSlash(GfxCanvas& gfx);
    void renderMgHide(GfxCanvas& gfx);
    void renderMgChop(GfxCanvas& gfx);
    void renderMgImpostor(GfxCanvas& gfx);
    void renderMgMash(GfxCanvas& gfx);
    void renderMgWisp(GfxCanvas& gfx);
    void renderMgFlappy(GfxCanvas& gfx);
    void renderMgSpores(GfxCanvas& gfx);
    void renderMgBear(GfxCanvas& gfx);

    // Original Pack 2 (mg_pack2.cpp)
    void updateMgStagLeap(float dt, const InputState& in);
    void updateMgHunterDodge(float dt, const InputState& in);
    void updateMgGhostLantern(float dt, const InputState& in);
    void updateMgCakeStack(float dt, const InputState& in);
    void updateMgRavenSteal(float dt, const InputState& in);
    void updateMgCatBalance(float dt, const InputState& in);
    void updateMgPipFind(float dt, const InputState& in);
    void renderMgStagLeap(GfxCanvas& gfx);
    void renderMgHunterDodge(GfxCanvas& gfx);
    void renderMgGhostLantern(GfxCanvas& gfx);
    void renderMgCakeStack(GfxCanvas& gfx);
    void renderMgRavenSteal(GfxCanvas& gfx);
    void renderMgCatBalance(GfxCanvas& gfx);
    void renderMgPipFind(GfxCanvas& gfx);

    // Original Pack 3 (mg_pack3.cpp)
    void updateMgWispLantern(float dt, const InputState& in);
    void updateMgBridgeDash(float dt, const InputState& in);
    void updateMgStrangerDoor(float dt, const InputState& in);
    void updateMgWolfTug(float dt, const InputState& in);
    void updateMgStarWish(float dt, const InputState& in);
    void updateMgBellRing(float dt, const InputState& in);
    void updateMgBasketToss(float dt, const InputState& in);
    void renderMgWispLantern(GfxCanvas& gfx);
    void renderMgBridgeDash(GfxCanvas& gfx);
    void renderMgStrangerDoor(GfxCanvas& gfx);
    void renderMgWolfTug(GfxCanvas& gfx);
    void renderMgStarWish(GfxCanvas& gfx);
    void renderMgBellRing(GfxCanvas& gfx);
    void renderMgBasketToss(GfxCanvas& gfx);

    // All 8 Bosses (mg_bosses.cpp)
    void updateBosses(float dt, const InputState& in);
    void renderBosses(GfxCanvas& gfx);
    void updateMgBossWolf(float dt, const InputState& in);
    void updateMgBossWidow(float dt, const InputState& in);
    void updateMgBossTollkeeper(float dt, const InputState& in);
    void updateMgBossHart(float dt, const InputState& in);
    void updateMgBossWitchBrew(float dt, const InputState& in);
    void updateMgBossHunterDuel(float dt, const InputState& in);
    void updateMgBossRetroMecha(float dt, const InputState& in);
    void updateMgBossFinalWolf(float dt, const InputState& in);
    void renderMgBossWolf(GfxCanvas& gfx);
    void renderMgBossWidow(GfxCanvas& gfx);
    void renderMgBossTollkeeper(GfxCanvas& gfx);
    void renderMgBossHart(GfxCanvas& gfx);
    void renderMgBossWitchBrew(GfxCanvas& gfx);
    void renderMgBossHunterDuel(GfxCanvas& gfx);
    void renderMgBossRetroMecha(GfxCanvas& gfx);
    void renderMgBossFinalWolf(GfxCanvas& gfx);

    // Common scenic helpers
    void drawNightForestBg(GfxCanvas& gfx, float scrollX, uint16_t moonCol);
    void drawCommandBanner(GfxCanvas& gfx);
    void drawOutcomeOverlay(GfxCanvas& gfx);

    DisplayRM67162* _display = nullptr;
    GamePhase _phase = GamePhase::TITLE;
    StageTheme _stageTheme = STAGE_ALL_MIX;
    float _globalTime = 0.0f;
    float _phaseTime  = 0.0f;

    // Run progression
    int _lives       = MAX_LIVES;
    int _score       = 0;
    int _bestScore   = 0;
    int _stageNum    = 1;
    int _speedLevel  = 0;
    float _speedMult = 1.0f;
    int _diffLevel   = 1;
    int _bossCycle   = 0;
    bool _newRecord  = false;
    bool _flipped180 = false;
    float _flipToastTimer = 0.0f;
    uint8_t _seenMask[SEEN_BYTES] = {};

    // Intermission state
    float _interDur       = 1.2f;
    bool _interSpeedUp    = false;
    bool _interBossNext   = false;
    bool _interPrevWon    = true;
    bool _interFirst      = true;
    bool _interHealed     = false;

    // Shuffled deck of active stage microgames (up to 92)
    uint16_t _deck[MG_REGULAR_COUNT];
    int _deckLen = 0;
    int _deckPos = 0;
    MicrogameId _lastRegular = MG_TOTAL_COUNT;

    // Active microgame common state
    MicrogameId _curMg = MG_JUMP;
    Outcome _outcome   = Outcome::PENDING;
    float _mgTime      = 0.0f;
    float _mgDuration  = 3.5f;
    float _outcomeTime = 0.0f;
    float _bannerTimer = 0.0f;
    const char* _cmdText  = "";
    const char* _hintText = "";
    const char* _callout  = "";
    bool _isBossStage     = false;
    bool _btnDownVisual   = false;

    // Screen juice
    float _shakeMag    = 0.0f;
    float _hitstopTime = 0.0f;
    float _flashTime   = 0.0f;
    uint16_t _flashCol = 0xFFFF;

    Particle _particles[MAX_PARTICLES];
    TouchRipple _ripples[MAX_RIPPLES];

    // Microgame-specific working state (clean reset per microgame)
    struct MgState {
        float px, py, pvx, pvy;
        bool onGround;
        bool hiding;
        bool actionDone;
        float actionTimer;
        float cooldown;

        int step;
        int count;
        int targetCount;
        float timerA;
        float timerB;
        float valueA;
        float valueB;
        float valueC;
        float valueD;
        bool flagA;
        bool flagB;

        float ex[8];
        float ey[8];
        float evx[8];
        float evy[8];
        bool eAlive[8];
        uint8_t eType[8];
    } _m;
};
