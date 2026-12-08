#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "pin_config.h"
#include "sprites_data.h"

static inline constexpr uint16_t rgb565BE(uint8_t r, uint8_t g, uint8_t b) {
    uint16_t v = ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
    return (uint16_t)((v << 8) | (v >> 8));
}

enum SpriteTint : uint8_t {
    TINT_NONE       = 0,
    TINT_WHITE      = 1,
    TINT_CRIMSON    = 2,
    TINT_SILHOUETTE = 3,
    TINT_GOLD       = 4,
    TINT_GREEN      = 5,
    TINT_CYAN       = 6
};

class GfxCanvas {
public:
    bool begin();

    uint16_t* backBuffer() { return _fb[_backIdx]; }
    void swapBuffers() { _backIdx = 1 - _backIdx; _cur = _fb[_backIdx]; }

    void setOffset(int ox, int oy) { _ox = ox; _oy = oy; }
    void resetOffset() { _ox = 0; _oy = 0; }

    void clear(uint16_t colBE);
    void fillGradientV(int y0, int y1,
                       uint8_t r0, uint8_t g0, uint8_t b0,
                       uint8_t r1, uint8_t g1, uint8_t b1);
    void flashOverlay(uint16_t colBE);

    void putPixel(int x, int y, uint16_t colBE);
    void putPixelBlend50(int x, int y, uint16_t colBE);
    void fillRect(int x, int y, int w, int h, uint16_t colBE);
    void fillRectBlend50(int x, int y, int w, int h, uint16_t colBE);
    void fillRoundedRect(int x, int y, int w, int h, uint16_t colBE);
    void drawRect(int x, int y, int w, int h, uint16_t colBE);
    void drawHLine(int x, int y, int w, uint16_t colBE);
    void drawVLine(int x, int y, int h, uint16_t colBE);
    void drawLine(int x0, int y0, int x1, int y1, uint16_t colBE, int thickness = 1);
    void drawDottedLine(int x0, int y0, int x1, int y1, uint16_t colBE, int step = 4);
    void fillCircle(int cx, int cy, int r, uint16_t colBE);
    void fillCircleBlend50(int cx, int cy, int r, uint16_t colBE);
    void drawCircle(int cx, int cy, int r, uint16_t colBE);
    void drawRingThick(int cx, int cy, int r, int thickness, uint16_t colBE);
    void fillEllipseShadow(int cx, int cy, int rx, int ry);
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t colBE, bool blend50 = false);

    // Draw sprite centered at (centerX, centerY)
    void drawSprite(SpriteId id, uint8_t frameIdx, int centerX, int centerY,
                    int scale = 1, bool flipX = false, SpriteTint tint = TINT_NONE);

    // Draw sprite with its bottom opaque foot pixel aligned precisely to groundY
    void drawSpriteFeet(SpriteId id, uint8_t frameIdx, int centerX, int groundY,
                        int scale = 1, bool flipX = false, SpriteTint tint = TINT_NONE);

    // Crisp 5x7 pixel typography
    int textWidth(const char* txt, int scale = 1) const;
    void drawText(int x, int y, const char* txt, uint16_t colBE, int scale = 1, bool shadow = true);
    void drawTextCentered(int cx, int y, const char* txt, uint16_t colBE, int scale = 1, bool shadow = true);
    void drawTextOutlined(int x, int y, const char* txt, uint16_t colBE, uint16_t outlineBE, int scale = 1);
    void drawTextOutlinedCentered(int cx, int y, const char* txt, uint16_t colBE, uint16_t outlineBE, int scale = 1);

    // WarioWare signature HUD widgets
    void drawHeart(int cx, int cy, bool filled, bool cracked = false);
    void drawBombFuse(float remaining01, uint32_t nowMs, bool isBoss);

    static uint8_t animFrame(SpriteId id, AnimId anim, float timeSec, bool loop = true);

private:
    void drawGlyphFast(int x, int y, uint8_t glyphIdx, uint16_t colBE, int scale);

    uint16_t* _fb[2] = {nullptr, nullptr};
    uint16_t* _cur = nullptr;
    int _backIdx = 0;
    int _ox = 0;
    int _oy = 0;
};
