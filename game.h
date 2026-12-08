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
    // Pack 1 (Classic 10)
    MG_JUMP = 0,         // 01: Briar Boar Hurdle (tap jump)
    MG_SLASH,            // 02: Midnight Wolf Quick-Draw (wait -> tap on !)
    MG_HIDE,             // 03: Witch's Lantern Sweep (hold to hide in light)
    MG_CHOP,             // 04: Woodcutter's Timber Timing (sweet-spot meter)
    MG_IMPOSTOR,         // 05: Grandma or Wolf in Disguise? (bonk wolf, spare grandma!)
    MG_MASH,             // 06: Shake Off the Brambles (rapid mash)
    MG_WISP,             // 07: Catch the Will-o'-Wisp (ring timing)
    MG_FLAPPY,           // 08: Cloak Glide vs Crows (tap to flap)
    MG_SPORES,           // 09: Pop the Poison Spores (sweeping reticle)
    MG_BEAR,             // 10: Sleeping Bear Sneak (hold=run, release=freeze)

    // Pack 2 (7 New Worlds!)
    MG_STAG_LEAP,        // 11: Dawn Canyon Stag Leap (hold charge -> release jump!)
    MG_HUNTER_DODGE,     // 12: Rogue Hunter Crossbow (timed duck-roll under arrows!)
    MG_GHOST_LANTERN,    // 13: Graveyard Ghost Exorcism (rotating lantern radar flash!)
    MG_CAKE_STACK,       // 14: Mother's Bakery Pie Stack (swinging crane dropper!)
    MG_RAVEN_STEAL,      // 15: Cottage Pie Sill Defense (swat dive-bombing ravens!)
    MG_CAT_BALANCE,      // 16: Rooftop Cat Tightrope (1-button wind balance!)
    MG_PIP_FIND,         // 17: Carnival 3-Basket Shuffle (track & pick Pip!)

    // Pack 3 (7 More New Worlds!)
    MG_WISP_LANTERN,     // 18: Snowy Cabin Hearth Pump (hold bellows in gold zone!)
    MG_BRIDGE_DASH,      // 19: River Gorge Minecart Brake (momentum stop on pad!)
    MG_STRANGER_DOOR,    // 20: Midnight Peephole Bouncer (lock strangers, admit family!)
    MG_WOLF_TUG,         // 21: Mud Pit Tug-of-War (active mash pull vs Wolf & Boar!)
    MG_STAR_WISH,        // 22: Shooting Star Wish (diagonal comet crescent alignment!)
    MG_BELL_RING,        // 23: Chapel Bell 3-Beat Rhythm (swinging pendulum strikes!)
    MG_BASKET_TOSS,      // 24: Orchard Apple Cannon (oscillating angle toss to Grandma!)

    MG_REGULAR_COUNT,    // 24 Regular Microgames!

    // 4 Epic Multi-Phase Boss Stages!
    MG_BOSS_WOLF = MG_REGULAR_COUNT, // Boss 1: Big Bad Wolf Boss (3-hit Parry!)
    MG_BOSS_WIDOW,                   // Boss 2: Bell Widow (3-hit Orb Reflect!)
    MG_BOSS_TOLLKEEPER,              // Boss 3: The Tollkeeper (Jump Shockwaves & Stomp!)
    MG_BOSS_HART,                    // Boss 4: 96x96 Briar Hart (Dodge & Antler Clash Mash!)
    MG_TOTAL_COUNT                   // 28 Total Microgames!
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
    static constexpr int NUM_BOSSES    = 4;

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

    // Modular microgame pack initializers / updaters / renderers
    void initMicrogameState();
    bool initPack1();
    bool initPack2();
    bool initPack3();
    bool initBosses();

    // Pack 1 (mg_pack1.cpp)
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

    // Pack 2 (mg_pack2.cpp)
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

    // Pack 3 (mg_pack3.cpp)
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

    // Bosses (mg_bosses.cpp)
    void updateMgBossWolf(float dt, const InputState& in);
    void updateMgBossWidow(float dt, const InputState& in);
    void updateMgBossTollkeeper(float dt, const InputState& in);
    void updateMgBossHart(float dt, const InputState& in);
    void renderMgBossWolf(GfxCanvas& gfx);
    void renderMgBossWidow(GfxCanvas& gfx);
    void renderMgBossTollkeeper(GfxCanvas& gfx);
    void renderMgBossHart(GfxCanvas& gfx);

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

    // Shuffled deck of 24 regular microgames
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
