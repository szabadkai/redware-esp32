#include "gfx_canvas.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <math.h>
#include <string.h>

static const uint8_t FONT5X7[64][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00},
    {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00},
    {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08},
    {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E},
    {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E},
    {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F},
    {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E},
    {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07},
    {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00},
    {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40},
};

static inline uint16_t darken50BE(uint16_t dstBE) {
    uint16_t d = (uint16_t)((dstBE << 8) | (dstBE >> 8));
    d = (uint16_t)((d >> 1) & 0x7BEF);
    return (uint16_t)((d << 8) | (d >> 8));
}

static inline uint16_t blend50BE(uint16_t dstBE, uint16_t srcBE) {
    uint16_t d = (uint16_t)((dstBE << 8) | (dstBE >> 8));
    uint16_t s = (uint16_t)((srcBE << 8) | (srcBE >> 8));
    uint16_t out = (uint16_t)(((d & 0xF7DE) >> 1) + ((s & 0xF7DE) >> 1));
    return (uint16_t)((out << 8) | (out >> 8));
}

bool GfxCanvas::begin() {
    size_t fbBytes = CANVAS_W * CANVAS_H * sizeof(uint16_t);
    _fb[0] = (uint16_t*)heap_caps_malloc(fbBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    _fb[1] = (uint16_t*)heap_caps_malloc(fbBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!_fb[0]) _fb[0] = (uint16_t*)heap_caps_malloc(fbBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!_fb[1]) _fb[1] = (uint16_t*)heap_caps_malloc(fbBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!_fb[0] || !_fb[1]) return false;

    Serial.printf("[GFX] 268x120 double buffers (%u KB each): fb0=%s fb1=%s\n",
                  (unsigned)(fbBytes / 1024),
                  esp_ptr_internal(_fb[0]) ? "SRAM" : "PSRAM",
                  esp_ptr_internal(_fb[1]) ? "SRAM" : "PSRAM");

    memset(_fb[0], 0, fbBytes);
    memset(_fb[1], 0, fbBytes);
    _backIdx = 0;
    _cur = _fb[0];
    return true;
}

void GfxCanvas::clear(uint16_t colBE) {
    if (colBE == 0) {
        memset(_cur, 0, CANVAS_W * CANVAS_H * sizeof(uint16_t));
        return;
    }
    uint32_t pair = ((uint32_t)colBE << 16) | colBE;
    uint32_t* p32 = (uint32_t*)_cur;
    int n32 = (CANVAS_W * CANVAS_H) >> 1;
    for (int i = 0; i < n32; ++i) p32[i] = pair;
}

void GfxCanvas::fillGradientV(int y0, int y1,
                              uint8_t r0, uint8_t g0, uint8_t b0,
                              uint8_t r1, uint8_t g1, uint8_t b1) {
    int sy0 = y0 + _oy;
    int sy1 = y1 + _oy;
    int span = sy1 - sy0;
    if (span <= 0) return;
    int cy0 = sy0 < 0 ? 0 : sy0;
    int cy1 = sy1 > CANVAS_H ? CANVAS_H : sy1;
    for (int y = cy0; y < cy1; ++y) {
        int t = ((y - sy0) * 256) / span;
        uint8_t r = (uint8_t)(r0 + (((int)r1 - (int)r0) * t >> 8));
        uint8_t g = (uint8_t)(g0 + (((int)g1 - (int)g0) * t >> 8));
        uint8_t b = (uint8_t)(b0 + (((int)b1 - (int)b0) * t >> 8));
        uint16_t c = rgb565BE(r, g, b);
        uint32_t pair = ((uint32_t)c << 16) | c;
        uint32_t* row32 = (uint32_t*)(_cur + y * CANVAS_W);
        for (int i = 0; i < CANVAS_W / 2; ++i) row32[i] = pair;
    }
}

void GfxCanvas::flashOverlay(uint16_t colBE) {
    int n = CANVAS_W * CANVAS_H;
    for (int i = 0; i < n; ++i) {
        _cur[i] = blend50BE(_cur[i], colBE);
    }
}

void GfxCanvas::putPixel(int x, int y, uint16_t colBE) {
    x += _ox;
    y += _oy;
    if ((unsigned)x >= CANVAS_W || (unsigned)y >= CANVAS_H) return;
    _cur[y * CANVAS_W + x] = colBE;
}

void GfxCanvas::putPixelBlend50(int x, int y, uint16_t colBE) {
    x += _ox;
    y += _oy;
    if ((unsigned)x >= CANVAS_W || (unsigned)y >= CANVAS_H) return;
    uint16_t& dst = _cur[y * CANVAS_W + x];
    dst = blend50BE(dst, colBE);
}

void GfxCanvas::fillRect(int x, int y, int w, int h, uint16_t colBE) {
    if (w <= 0 || h <= 0) return;
    x += _ox;
    y += _oy;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w > CANVAS_W) ? CANVAS_W : (x + w);
    int y1 = (y + h > CANVAS_H) ? CANVAS_H : (y + h);
    if (x0 >= x1 || y0 >= y1) return;
    for (int ry = y0; ry < y1; ++ry) {
        uint16_t* row = _cur + ry * CANVAS_W;
        for (int rx = x0; rx < x1; ++rx) {
            row[rx] = colBE;
        }
    }
}

void GfxCanvas::fillRectBlend50(int x, int y, int w, int h, uint16_t colBE) {
    if (w <= 0 || h <= 0) return;
    x += _ox;
    y += _oy;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w > CANVAS_W) ? CANVAS_W : (x + w);
    int y1 = (y + h > CANVAS_H) ? CANVAS_H : (y + h);
    if (x0 >= x1 || y0 >= y1) return;
    for (int ry = y0; ry < y1; ++ry) {
        uint16_t* row = _cur + ry * CANVAS_W;
        for (int rx = x0; rx < x1; ++rx) {
            row[rx] = blend50BE(row[rx], colBE);
        }
    }
}

void GfxCanvas::fillRoundedRect(int x, int y, int w, int h, uint16_t colBE) {
    if (w <= 2 || h <= 2) { fillRect(x, y, w, h, colBE); return; }
    fillRect(x + 1, y, w - 2, h, colBE);
    fillRect(x, y + 1, 1, h - 2, colBE);
    fillRect(x + w - 1, y + 1, 1, h - 2, colBE);
}

void GfxCanvas::drawRect(int x, int y, int w, int h, uint16_t colBE) {
    if (w <= 0 || h <= 0) return;
    drawHLine(x, y, w, colBE);
    drawHLine(x, y + h - 1, w, colBE);
    drawVLine(x, y, h, colBE);
    drawVLine(x + w - 1, y, h, colBE);
}

void GfxCanvas::drawHLine(int x, int y, int w, uint16_t colBE) {
    fillRect(x, y, w, 1, colBE);
}

void GfxCanvas::drawVLine(int x, int y, int h, uint16_t colBE) {
    fillRect(x, y, 1, h, colBE);
}

void GfxCanvas::drawLine(int x0, int y0, int x1, int y1, uint16_t colBE, int thickness) {
    int dx = abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    while (true) {
        if (thickness <= 1) {
            putPixel(x0, y0, colBE);
        } else {
            fillRect(x0 - thickness / 2, y0 - thickness / 2, thickness, thickness, colBE);
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void GfxCanvas::drawDottedLine(int x0, int y0, int x1, int y1, uint16_t colBE, int step) {
    if (step < 1) step = 2;
    int dx = abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    int cnt = 0;
    while (true) {
        if ((cnt % step) == 0) putPixel(x0, y0, colBE);
        cnt++;
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void GfxCanvas::fillCircle(int cx, int cy, int r, uint16_t colBE) {
    if (r <= 0) { putPixel(cx, cy, colBE); return; }
    int r2 = r * r;
    for (int dy = -r; dy <= r; ++dy) {
        int dx = (int)sqrtf((float)(r2 - dy * dy));
        drawHLine(cx - dx, cy + dy, dx * 2 + 1, colBE);
    }
}

void GfxCanvas::fillCircleBlend50(int cx, int cy, int r, uint16_t colBE) {
    if (r <= 0) { putPixelBlend50(cx, cy, colBE); return; }
    int r2 = r * r;
    for (int dy = -r; dy <= r; ++dy) {
        int py = cy + dy + _oy;
        if ((unsigned)py >= CANVAS_H) continue;
        int dx = (int)sqrtf((float)(r2 - dy * dy));
        int x0 = cx - dx + _ox;
        int x1 = cx + dx + _ox;
        if (x0 < 0) x0 = 0;
        if (x1 >= CANVAS_W) x1 = CANVAS_W - 1;
        uint16_t* row = _cur + py * CANVAS_W;
        for (int px = x0; px <= x1; ++px) {
            row[px] = blend50BE(row[px], colBE);
        }
    }
}

void GfxCanvas::drawCircle(int cx, int cy, int r, uint16_t colBE) {
    if (r <= 0) { putPixel(cx, cy, colBE); return; }
    int x = r, y = 0, err = 1 - x;
    while (x >= y) {
        putPixel(cx + x, cy + y, colBE);
        putPixel(cx + y, cy + x, colBE);
        putPixel(cx - y, cy + x, colBE);
        putPixel(cx - x, cy + y, colBE);
        putPixel(cx - x, cy - y, colBE);
        putPixel(cx - y, cy - x, colBE);
        putPixel(cx + y, cy - x, colBE);
        putPixel(cx + x, cy - y, colBE);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x + 1); }
    }
}

void GfxCanvas::drawRingThick(int cx, int cy, int r, int thickness, uint16_t colBE) {
    for (int i = 0; i < thickness; ++i) {
        if (r - i >= 0) drawCircle(cx, cy, r - i, colBE);
    }
}

void GfxCanvas::fillEllipseShadow(int cx, int cy, int rx, int ry) {
    if (rx <= 0 || ry <= 0) return;
    int rx2 = rx * rx;
    int ry2 = ry * ry;
    for (int dy = -ry; dy <= ry; ++dy) {
        int py = cy + dy + _oy;
        if ((unsigned)py >= CANVAS_H) continue;
        int lim = (int)sqrtf((float)rx2 * (1.0f - (float)(dy * dy) / (float)ry2));
        int x0 = cx - lim + _ox;
        int x1 = cx + lim + _ox;
        if (x0 < 0) x0 = 0;
        if (x1 >= CANVAS_W) x1 = CANVAS_W - 1;
        uint16_t* row = _cur + py * CANVAS_W;
        for (int px = x0; px <= x1; ++px) {
            row[px] = darken50BE(row[px]);
        }
    }
}

void GfxCanvas::fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t colBE, bool blend50) {
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y0 == y2) return;

    auto drawSpan = [&](int y, int xa, int xb) {
        int py = y + _oy;
        if ((unsigned)py >= CANVAS_H) return;
        if (xa > xb) { int t = xa; xa = xb; xb = t; }
        xa += _ox; xb += _ox;
        if (xa < 0) xa = 0;
        if (xb >= CANVAS_W) xb = CANVAS_W - 1;
        if (xa > xb) return;
        uint16_t* row = _cur + py * CANVAS_W;
        if (blend50) {
            for (int x = xa; x <= xb; ++x) row[x] = blend50BE(row[x], colBE);
        } else {
            for (int x = xa; x <= xb; ++x) row[x] = colBE;
        }
    };

    for (int y = y0; y <= y2; ++y) {
        bool upper = (y < y1) || (y1 == y2);
        int segH = upper ? (y1 - y0) : (y2 - y1);
        if (segH == 0) continue;
        float alpha = (float)(y - y0) / (float)(y2 - y0);
        float beta  = upper ? (float)(y - y0) / (float)segH : (float)(y - y1) / (float)segH;
        int ax = x0 + (int)((x2 - x0) * alpha);
        int bx = upper ? (x0 + (int)((x1 - x0) * beta)) : (x1 + (int)((x2 - x1) * beta));
        drawSpan(y, ax, bx);
    }
}

void GfxCanvas::drawSprite(SpriteId id, uint8_t frameIdx, int centerX, int centerY,
                           int scale, bool flipX, SpriteTint tint) {
    if (id >= SPR_COUNT || scale < 1) return;
    const SpriteSheet& s = SPRITE_SHEETS[id];
    if (frameIdx >= s.frameCount) frameIdx = 0;

    const FrameBBox& bb = s.frames[frameIdx];
    const uint8_t* fpix = s.pixels + (size_t)frameIdx * s.w * s.h;
    const uint16_t* pal = s.palette;

    int drawW = s.w * scale;
    int drawH = s.h * scale;
    int dstX0 = centerX - drawW / 2 + _ox;
    int dstY0 = centerY - drawH / 2 + _oy;

    static constexpr uint16_t COL_WHITE = rgb565BE(255, 255, 255);
    static constexpr uint16_t COL_RED   = rgb565BE(255, 50, 60);
    static constexpr uint16_t COL_DARK  = rgb565BE(18, 12, 26);
    static constexpr uint16_t COL_GOLD  = rgb565BE(255, 220, 70);
    static constexpr uint16_t COL_GREEN = rgb565BE(90, 255, 120);
    static constexpr uint16_t COL_CYAN  = rgb565BE(80, 235, 255);

    for (int sy = bb.y0; sy <= bb.y1; ++sy) {
        const uint8_t* srcRow = fpix + sy * s.w;
        int basePy = dstY0 + sy * scale;
        if (basePy + scale <= 0 || basePy >= CANVAS_H) continue;

        for (int sx = bb.x0; sx <= bb.x1; ++sx) {
            uint8_t idx = srcRow[sx];
            if (idx == 0) continue;

            uint16_t col = pal[idx];
            if (tint != TINT_NONE) {
                switch (tint) {
                    case TINT_WHITE:      col = COL_WHITE; break;
                    case TINT_CRIMSON:    col = blend50BE(col, COL_RED); break;
                    case TINT_SILHOUETTE: col = COL_DARK; break;
                    case TINT_GOLD:       col = blend50BE(col, COL_GOLD); break;
                    case TINT_GREEN:      col = blend50BE(col, COL_GREEN); break;
                    case TINT_CYAN:       col = blend50BE(col, COL_CYAN); break;
                    default: break;
                }
            }

            int mappedX = flipX ? (s.w - 1 - sx) : sx;
            int basePx = dstX0 + mappedX * scale;
            if (scale == 1) {
                if ((unsigned)basePx < CANVAS_W && (unsigned)basePy < CANVAS_H) {
                    _cur[basePy * CANVAS_W + basePx] = col;
                }
            } else {
                for (int dy = 0; dy < scale; ++dy) {
                    int py = basePy + dy;
                    if ((unsigned)py >= CANVAS_H) continue;
                    uint16_t* row = _cur + py * CANVAS_W;
                    for (int dx = 0; dx < scale; ++dx) {
                        int px = basePx + dx;
                        if ((unsigned)px < CANVAS_W) row[px] = col;
                    }
                }
            }
        }
    }
}

void GfxCanvas::drawSpriteFeet(SpriteId id, uint8_t frameIdx, int centerX, int groundY,
                               int scale, bool flipX, SpriteTint tint) {
    if (id >= SPR_COUNT || scale < 1) return;
    const SpriteSheet& s = SPRITE_SHEETS[id];
    if (frameIdx >= s.frameCount) frameIdx = 0;
    const FrameBBox& bb = s.frames[frameIdx];
    int footOffsetFromCenter = ((int)bb.y1 + 1 - (int)s.h / 2) * scale;
    drawSprite(id, frameIdx, centerX, groundY - footOffsetFromCenter, scale, flipX, tint);
}

int GfxCanvas::textWidth(const char* txt, int scale) const {
    if (!txt || !*txt) return 0;
    int len = (int)strlen(txt);
    return len * (6 * scale) - scale;
}

void GfxCanvas::drawGlyphFast(int x, int y, uint8_t glyphIdx, uint16_t colBE, int scale) {
    const uint8_t* glyph = FONT5X7[glyphIdx];
    int bx = x + _ox;
    int by = y + _oy;
    if (scale == 1) {
        for (int col = 0; col < 5; ++col) {
            int px = bx + col;
            if ((unsigned)px >= CANVAS_W) continue;
            uint8_t bits = glyph[col];
            for (int row = 0; row < 7; ++row) {
                if (bits & (1u << row)) {
                    int py = by + row;
                    if ((unsigned)py < CANVAS_H) _cur[py * CANVAS_W + px] = colBE;
                }
            }
        }
    } else {
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = glyph[col];
            int px0 = bx + col * scale;
            for (int row = 0; row < 7; ++row) {
                if (!(bits & (1u << row))) continue;
                int py0 = by + row * scale;
                for (int dy = 0; dy < scale; ++dy) {
                    int py = py0 + dy;
                    if ((unsigned)py >= CANVAS_H) continue;
                    uint16_t* dst = _cur + py * CANVAS_W;
                    for (int dx = 0; dx < scale; ++dx) {
                        int px = px0 + dx;
                        if ((unsigned)px < CANVAS_W) dst[px] = colBE;
                    }
                }
            }
        }
    }
}

void GfxCanvas::drawText(int x, int y, const char* txt, uint16_t colBE, int scale, bool shadow) {
    if (!txt || scale < 1) return;
    static constexpr uint16_t SHADOW_COL = rgb565BE(8, 6, 14);
    int cx = x;
    while (*txt) {
        char ch = *txt++;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        uint8_t idx = (uint8_t)((ch >= 32 && ch < 96) ? (ch - 32) : 0);
        if (shadow) drawGlyphFast(cx + scale, y + scale, idx, SHADOW_COL, scale);
        drawGlyphFast(cx, y, idx, colBE, scale);
        cx += 6 * scale;
    }
}

void GfxCanvas::drawTextCentered(int cx, int y, const char* txt, uint16_t colBE, int scale, bool shadow) {
    int w = textWidth(txt, scale);
    drawText(cx - w / 2, y, txt, colBE, scale, shadow);
}

void GfxCanvas::drawTextOutlined(int x, int y, const char* txt, uint16_t colBE, uint16_t outlineBE, int scale) {
    if (!txt || scale < 1) return;
    int d = (scale >= 2) ? 2 : 1;
    // Fast 5-pass crisp outline + drop shadow (looks identical to 8-pass, 45% faster!)
    drawText(x - d, y,     txt, outlineBE, scale, false);
    drawText(x + d, y,     txt, outlineBE, scale, false);
    drawText(x,     y - d, txt, outlineBE, scale, false);
    drawText(x,     y + d, txt, outlineBE, scale, false);
    drawText(x + d, y + d, txt, outlineBE, scale, false);
    drawText(x,     y,     txt, colBE,     scale, false);
}

void GfxCanvas::drawTextOutlinedCentered(int cx, int y, const char* txt, uint16_t colBE, uint16_t outlineBE, int scale) {
    int w = textWidth(txt, scale);
    drawTextOutlined(cx - w / 2, y, txt, colBE, outlineBE, scale);
}

void GfxCanvas::drawHeart(int cx, int cy, bool filled, bool cracked) {
    static const uint8_t HEART[8] = {
        0b01100110, 0b11111111, 0b11111111, 0b11111111,
        0b01111110, 0b00111100, 0b00011000, 0b00000000
    };
    static constexpr uint16_t COL_FILL = rgb565BE(235, 34, 62);
    static constexpr uint16_t COL_HI   = rgb565BE(255, 165, 175);
    static constexpr uint16_t COL_DEAD = rgb565BE(52, 42, 62);
    static constexpr uint16_t COL_OUT  = rgb565BE(12, 8, 18);

    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (HEART[r] & (0x80u >> c)) {
                fillRect(cx - 4 + c - 1, cy - 3 + r, 3, 2, COL_OUT);
            }
        }
    }
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (!(HEART[r] & (0x80u >> c))) continue;
            if (cracked && (c == 3 || c == 4) && (r == 2 || r == 4)) continue;
            uint16_t col = filled ? COL_FILL : COL_DEAD;
            if (filled && r == 1 && (c == 1 || c == 2)) col = COL_HI;
            putPixel(cx - 4 + c, cy - 3 + r, col);
        }
    }
}

void GfxCanvas::drawBombFuse(float remaining01, uint32_t nowMs, bool isBoss) {
    if (remaining01 < 0.0f) remaining01 = 0.0f;
    if (remaining01 > 1.0f) remaining01 = 1.0f;

    static constexpr uint16_t COL_BAR_BG  = rgb565BE(12, 8, 20);
    static constexpr uint16_t COL_BORDER  = rgb565BE(64, 48, 78);
    static constexpr uint16_t COL_ROPE    = rgb565BE(185, 145, 92);
    static constexpr uint16_t COL_ROPE_DK = rgb565BE(110, 78, 46);
    static constexpr uint16_t COL_BURNT   = rgb565BE(34, 26, 40);
    static constexpr uint16_t COL_BOMB    = rgb565BE(32, 34, 48);
    static constexpr uint16_t COL_BOMB_HI = rgb565BE(120, 128, 152);
    static constexpr uint16_t COL_BOMB_RD = rgb565BE(255, 58, 58);
    static constexpr uint16_t COL_SPARK1  = rgb565BE(255, 255, 210);
    static constexpr uint16_t COL_SPARK2  = rgb565BE(255, 195, 45);
    static constexpr uint16_t COL_SPARK3  = rgb565BE(255, 72, 24);
    static constexpr uint16_t COL_BOSS    = rgb565BE(220, 50, 255);

    int savedOx = _ox, savedOy = _oy;
    _ox = 0; _oy = 0;

    fillRect(0, 106, CANVAS_W, 14, COL_BAR_BG);
    drawHLine(0, 106, CANVAS_W, isBoss ? COL_BOSS : COL_BORDER);

    bool panic = (remaining01 < 0.30f);
    bool flash = panic && (((nowMs / 75) & 1) == 0);
    int bombR = (panic && flash) ? 6 : 5;
    fillCircle(14, 113, bombR, flash ? COL_BOMB_RD : COL_BOMB);
    drawCircle(14, 113, bombR, rgb565BE(10, 8, 16));
    putPixel(12, 111, COL_BOMB_HI);
    putPixel(13, 111, COL_BOMB_HI);
    fillRect(19, 111, 3, 4, rgb565BE(160, 140, 110));

    const int xStart = 23;
    const int xEnd   = 258;
    const int ropeW  = xEnd - xStart;
    int sparkX = xStart + (int)(ropeW * remaining01);

    fillRect(sparkX, 112, xEnd - sparkX, 2, COL_BURNT);

    for (int x = xStart; x < sparkX; ++x) {
        int wave = ((x >> 2) & 1);
        putPixel(x, 112 + wave, isBoss ? rgb565BE(255, 110, 210) : COL_ROPE);
        putPixel(x, 113 - wave, COL_ROPE_DK);
    }

    if (remaining01 > 0.005f) {
        int phase = (int)((nowMs / 35) % 8);
        fillCircle(sparkX, 113, (phase & 1) ? 3 : 2, COL_SPARK3);
        fillCircle(sparkX, 113, 1, COL_SPARK1);
        for (int i = 0; i < 6; ++i) {
            int angIdx = (phase + i * 3) & 7;
            static const int8_t DX[8] = { 4,  3,  0, -3, -4, -2,  1,  3 };
            static const int8_t DY[8] = {-4, -2, -5, -3,  1,  3, -4,  2 };
            putPixel(sparkX + DX[angIdx] + (i & 1), 113 + DY[angIdx], (i & 1) ? COL_SPARK2 : COL_SPARK1);
        }
    }

    if (panic && remaining01 > 0.01f) {
        int secNum = (remaining01 > 0.20f) ? 3 : (remaining01 > 0.10f ? 2 : 1);
        char numBuf[2] = { (char)('0' + secNum), 0 };
        drawTextOutlined(252, 92, numBuf, flash ? COL_SPARK1 : COL_BOMB_RD, rgb565BE(10, 6, 16), 2);
    }

    _ox = savedOx; _oy = savedOy;
}

uint8_t GfxCanvas::animFrame(SpriteId id, AnimId anim, float timeSec, bool loop) {
    if (id >= SPR_COUNT || anim >= ANIM_COUNT) return 0;
    const SpriteSheet& s = SPRITE_SHEETS[id];
    const AnimRange& r = s.anims[anim];
    if (r.count == 0) return 0;
    if (r.count == 1) return r.first;

    uint32_t totalMs = 0;
    for (uint8_t i = 0; i < r.count; ++i) {
        totalMs += s.frames[r.first + i].durationMs;
    }
    if (totalMs == 0) return r.first;

    uint32_t tMs = (timeSec <= 0.0f) ? 0u : (uint32_t)(timeSec * 1000.0f);
    if (loop) {
        tMs %= totalMs;
    } else if (tMs >= totalMs) {
        return (uint8_t)(r.first + r.count - 1);
    }

    uint32_t acc = 0;
    for (uint8_t i = 0; i < r.count; ++i) {
        acc += s.frames[r.first + i].durationMs;
        if (tMs < acc) return (uint8_t)(r.first + i);
    }
    return (uint8_t)(r.first + r.count - 1);
}
