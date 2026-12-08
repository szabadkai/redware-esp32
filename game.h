#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "input_hw.h"
#include "gfx_canvas.h"

class DisplayRM67162;

enum class GamePhase : uint8_t {
    TITLE = 0,
    INTERMISSION,
    MICROGAME,
    GAME_OVER
};

enum MicrogameId : uint8_t {
    MG_JUMP = 0,       // Briar Boar Hurdle (tap jump)
    MG_SLASH,          // Midnight Wolf Quick-Draw (wait -> tap on !)
    MG_HIDE,           // Witch's Lantern Sweep (hold to hide in light)
    MG_CHOP,           // Woodcutter's Timber Timing (sweet-spot gauge)
    MG_IMPOSTOR,       // Grandma or Wolf in Disguise? (bonk wolf, spare grandma!)
    MG_MASH,           // Shake Off the Brambles (rapid mash)
    MG_WISP,           // Catch the Will-o'-Wisp (ring timing)
    MG_FLAPPY,         // Cloak Glide vs Crows (tap to flap)
    MG_SPORES,         // Pop the Poison Spores (sweeping cursor)
    MG_BEAR,           // Sleeping Bear Sneak (hold=run, release=freeze)
    MG_REGULAR_COUNT,

    MG_BOSS_WOLF = MG_REGULAR_COUNT, // Boss 1: Big Bad Wolf Boss 3-hit Parry
    MG_BOSS_WIDOW,                   // Boss 2: Bell Widow 3-hit Orb Reflect
    MG_TOTAL_COUNT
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
    static constexpr int MAX_PARTICLES = 64;
    static constexpr int MAX_RIPPLES   = 6;

    // Deck & flow helpers
    void loadPrefs();
    void saveBestScore();
    void saveFlipPref();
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

    // Per-microgame init/update/render
    void initMicrogameState();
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
    void updateMgBossWolf(float dt, const InputState& in);
    void updateMgBossWidow(float dt, const InputState& in);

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
    void renderMgBossWolf(GfxCanvas& gfx);
    void renderMgBossWidow(GfxCanvas& gfx);

    // Common scenic helpers
    void drawNightForestBg(GfxCanvas& gfx, float scrollX, uint16_t moonCol);
    void drawCommandBanner(GfxCanvas& gfx);
    void drawOutcomeOverlay(GfxCanvas& gfx);

    DisplayRM67162* _display = nullptr;
    GamePhase _phase = GamePhase::TITLE;
    float _globalTime = 0.0f;
    float _phaseTime  = 0.0f;

    // Run progression
    int _lives       = MAX_LIVES;
    int _score       = 0;
    int _bestScore   = 0;
    int _stageNum    = 1;
    int _speedLevel  = 0;
    float _speedMult = 1.0f;
    int _diffLevel   = 1; // 1, 2, or 3
    int _bossCycle   = 0;
    bool _newRecord  = false;
    bool _flipped180 = false;
    float _flipToastTimer = 0.0f;

    // Intermission state
    float _interDur       = 1.2f;
    bool _interSpeedUp    = false;
    bool _interBossNext   = false;
    bool _interPrevWon    = true;
    bool _interFirst      = true;
    bool _interHealed     = false;

    // Shuffled deck of regular microgames
    uint8_t _deck[MG_REGULAR_COUNT];
    int _deckPos = MG_REGULAR_COUNT;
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
        // Player / hero state
        float px, py, pvx, pvy;
        bool onGround;
        bool hiding;
        bool actionDone;
        float actionTimer;
        float cooldown;

        // Generic timing / phase / counters
        int step;
        int count;
        int targetCount;
        float timerA;
        float timerB;
        float valueA;
        float valueB;
        float valueC;
        bool flagA;
        bool flagB;

        // Obstacles / enemies / entities (up to 6)
        float ex[6];
        float ey[6];
        float evx[6];
        float evy[6];
        bool eAlive[6];
        uint8_t eType[6];
    } _m;
};
