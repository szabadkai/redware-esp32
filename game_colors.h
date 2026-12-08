#pragma once
#include <Arduino.h>
#include "gfx_canvas.h"

// Shared vibrant AMOLED fairy-tale palette (big-endian RGB565)
static constexpr uint16_t C_BLACK      = rgb565BE(0, 0, 0);
static constexpr uint16_t C_NIGHT      = rgb565BE(10, 8, 22);
static constexpr uint16_t C_WHITE      = rgb565BE(255, 255, 255);
static constexpr uint16_t C_CREAM      = rgb565BE(255, 244, 214);
static constexpr uint16_t C_CRIMSON    = rgb565BE(232, 32, 58);
static constexpr uint16_t C_RED_BRIGHT = rgb565BE(255, 68, 78);
static constexpr uint16_t C_GOLD       = rgb565BE(255, 212, 48);
static constexpr uint16_t C_AMBER      = rgb565BE(255, 148, 32);
static constexpr uint16_t C_ORANGE     = rgb565BE(255, 108, 24);
static constexpr uint16_t C_EMERALD    = rgb565BE(48, 232, 118);
static constexpr uint16_t C_TEAL       = rgb565BE(32, 188, 178);
static constexpr uint16_t C_CYAN       = rgb565BE(72, 238, 255);
static constexpr uint16_t C_SKY        = rgb565BE(96, 176, 255);
static constexpr uint16_t C_VIOLET     = rgb565BE(186, 82, 255);
static constexpr uint16_t C_PINK       = rgb565BE(255, 112, 186);
static constexpr uint16_t C_PINE       = rgb565BE(16, 36, 32);
static constexpr uint16_t C_PINE_DARK  = rgb565BE(10, 22, 24);
static constexpr uint16_t C_DIRT       = rgb565BE(54, 34, 28);
static constexpr uint16_t C_DIRT_TOP   = rgb565BE(88, 56, 38);
static constexpr uint16_t C_WOOD       = rgb565BE(122, 74, 42);
static constexpr uint16_t C_WOOD_DARK  = rgb565BE(68, 38, 22);
static constexpr uint16_t C_BRICK      = rgb565BE(152, 54, 48);
static constexpr uint16_t C_STONE      = rgb565BE(82, 86, 108);
static constexpr uint16_t C_STONE_DK   = rgb565BE(44, 46, 62);
static constexpr uint16_t C_GRASS      = rgb565BE(46, 152, 68);
static constexpr uint16_t C_GRASS_HI   = rgb565BE(98, 208, 92);
static constexpr uint16_t C_OUTLINE    = rgb565BE(12, 6, 18);

static inline float randf(float lo, float hi) {
    return lo + ((float)(esp_random() & 0xFFFF) / 65535.0f) * (hi - lo);
}

static inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
