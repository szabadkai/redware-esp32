#pragma once
#include <stdint.h>

// Auto-generated lossless indexed sprite sheets for REDWARE! (27 sheets, LilyGO AMOLED 1.91")
// Palette index 0 is transparent; palette entries are big-endian RGB565 for direct QSPI DMA.

enum SpriteId : uint8_t {
    SPR_RED = 0,
    SPR_WOLF = 1,
    SPR_WOLF_DISGUISE = 2,
    SPR_GRANDMA = 3,
    SPR_WOODCUTTER = 4,
    SPR_BOAR = 5,
    SPR_CROW = 6,
    SPR_WITCH = 7,
    SPR_TREE = 8,
    SPR_MUSHROOM = 9,
    SPR_WISP = 10,
    SPR_BRAMBLE = 11,
    SPR_BEAR = 12,
    SPR_STAG = 13,
    SPR_HUNTER = 14,
    SPR_GHOST_HUNTER = 15,
    SPR_MOTHER = 16,
    SPR_RAVEN = 17,
    SPR_LOST_WISP = 18,
    SPR_CAT_WOMAN = 19,
    SPR_PIP = 20,
    SPR_WREN = 21,
    SPR_STRANGER = 22,
    SPR_WOLF_BOSS = 23,
    SPR_BELL_WIDOW = 24,
    SPR_TOLLKEEPER = 25,
    SPR_BRIAR_HART = 26,
    SPR_COUNT = 27
};

enum AnimId : uint8_t {
    ANIM_IDLE = 0,
    ANIM_RUN = 1,
    ANIM_ATTACK = 2,
    ANIM_SPECIAL = 3,
    ANIM_HIT = 4,
    ANIM_DEATH = 5,
    ANIM_COUNT = 6
};

struct AnimRange { uint8_t first; uint8_t count; };
struct FrameBBox { uint8_t x0, y0, x1, y1; uint16_t durationMs; };
struct SpriteSheet {
    uint8_t w;
    uint8_t h;
    uint8_t frameCount;
    uint8_t palCount;
    const uint16_t* palette;
    const uint8_t* pixels;
    const FrameBBox* frames;
    AnimRange anims[ANIM_COUNT];
};

extern const SpriteSheet SPRITE_SHEETS[SPR_COUNT];
