#include "mg_scenes.h"
#include "game_colors.h"
#include <math.h>

namespace MgScenes {

void drawBg(GfxCanvas& gfx, SceneBg bg, float t) {
    switch (bg) {
        case BG_SUNNY_MEADOW: {
            gfx.fillGradientV(0, 88, 66, 166, 248, 178, 232, 255);
            gfx.fillCircleBlend50(232, 22, 18, C_GOLD);
            gfx.fillCircle(232, 22, 11, C_CREAM);
            gfx.fillCircle(44, 24, 11, C_WHITE); gfx.fillCircle(58, 24, 9, C_WHITE);
            gfx.fillCircle(142, 18, 10, C_WHITE); gfx.fillCircle(155, 20, 8, C_WHITE);
            // Rolling sunny green hills
            gfx.fillCircle(54, 108, 44, rgb565BE(44, 134, 62));
            gfx.fillCircle(198, 112, 52, rgb565BE(38, 122, 58));
            gfx.fillRect(0, 88, CANVAS_W, 20, C_GRASS);
            gfx.drawHLine(0, 88, CANVAS_W, C_GRASS_HI);
            break;
        }
        case BG_AUTUMN_GROVE: {
            gfx.fillGradientV(0, 90, 56, 20, 22, 136, 62, 28);
            for (int x = 14; x < CANVAS_W; x += 56) {
                gfx.fillRect(x, 42, 9, 50, C_WOOD_DARK);
                gfx.fillCircle(x + 4, 34, 20, rgb565BE(172, 46, 26));
                gfx.fillCircle(x + 12, 40, 15, C_ORANGE);
            }
            gfx.fillRect(0, 90, CANVAS_W, 18, rgb565BE(96, 48, 24));
            gfx.drawHLine(0, 90, CANVAS_W, C_AMBER);
            for (int i = 0; i < 6; ++i) {
                int lx = (int)fmodf(i * 49.0f - t * 28.0f + 536.0f, 268.0f);
                int ly = (int)fmodf(i * 23.0f + t * 24.0f, 88.0f);
                gfx.fillRect(lx, ly, 3, 2, (i & 1) ? C_GOLD : C_CRIMSON);
            }
            break;
        }
        case BG_DAWN_CANYON: {
            gfx.fillGradientV(0, 106, 52, 24, 78, 226, 124, 64);
            gfx.fillCircleBlend50(134, 70, 32, C_GOLD);
            gfx.fillCircle(134, 70, 20, C_CREAM);
            gfx.fillTriangle(10, 106, 86, 50, 162, 106, rgb565BE(74, 42, 82));
            gfx.fillTriangle(124, 106, 208, 46, 268, 106, rgb565BE(58, 32, 72));
            gfx.fillRect(0, 88, CANVAS_W, 20, rgb565BE(74, 48, 36));
            gfx.drawHLine(0, 88, CANVAS_W, C_AMBER);
            break;
        }
        case BG_KITCHEN_COZY: {
            gfx.fillGradientV(0, 90, 226, 184, 128, 174, 122, 82);
            // Striped wallpaper lines
            for (int x = 0; x < CANVAS_W; x += 16) gfx.drawVLine(x, 0, 90, rgb565BE(196, 150, 102));
            // Sunny kitchen window
            gfx.fillRect(96, 10, 76, 40, C_SKY);
            gfx.drawRect(96, 10, 76, 40, C_WOOD);
            gfx.drawVLine(134, 10, 40, C_WOOD);
            gfx.drawHLine(96, 30, 76, C_WOOD);
            // Checkered tablecloth floor/counter
            gfx.fillRect(0, 88, CANVAS_W, 20, C_CREAM);
            for (int x = 0; x < CANVAS_W; x += 12) {
                gfx.fillRect(x, 88, 6, 9, C_CRIMSON);
                gfx.fillRect(x + 6, 97, 6, 9, C_CRIMSON);
            }
            break;
        }
        case BG_WOOD_WORKSHOP: {
            gfx.fillGradientV(0, 90, 58, 36, 24, 34, 20, 16);
            for (int y = 0; y < 90; y += 15) gfx.drawHLine(0, y, CANVAS_W, rgb565BE(40, 24, 16));
            gfx.fillRect(0, 86, CANVAS_W, 22, C_WOOD);
            gfx.drawHLine(0, 86, CANVAS_W, C_AMBER);
            gfx.drawHLine(0, 87, CANVAS_W, C_WOOD_DARK);
            break;
        }
        case BG_WITCH_LAB: {
            gfx.fillGradientV(0, 92, 16, 8, 34, 38, 12, 56);
            // Shelves of glowing potion bottles
            gfx.fillRect(14, 28, 56, 3, C_WOOD);
            gfx.fillRect(198, 28, 56, 3, C_WOOD);
            static const uint16_t POTS[4] = { C_EMERALD, C_PINK, C_CYAN, C_GOLD };
            for (int i = 0; i < 4; ++i) {
                gfx.fillRect(18 + i * 13, 19, 6, 9, POTS[i]);
                gfx.fillRect(202 + i * 13, 19, 6, 9, POTS[(i + 2) & 3]);
            }
            gfx.fillRect(0, 90, CANVAS_W, 18, rgb565BE(26, 18, 38));
            gfx.drawHLine(0, 90, CANVAS_W, C_VIOLET);
            break;
        }
        case BG_GRAVEYARD_MIST: {
            gfx.fillGradientV(0, 106, 6, 14, 28, 14, 36, 52);
            gfx.fillCircleBlend50(216, 24, 18, C_CYAN);
            gfx.fillCircle(216, 24, 12, C_CREAM);
            for (int x = 18; x < CANVAS_W; x += 62) {
                gfx.fillRoundedRect(x, 68, 16, 28, rgb565BE(30, 42, 60));
                gfx.drawHLine(x + 4, 76, 8, rgb565BE(58, 76, 102));
            }
            gfx.fillRect(0, 90, CANVAS_W, 18, rgb565BE(16, 26, 36));
            gfx.drawHLine(0, 90, CANVAS_W, C_TEAL);
            break;
        }
        case BG_ROOFTOP_NIGHT: {
            gfx.fillGradientV(0, 106, 8, 10, 30, 22, 22, 64);
            gfx.fillCircleBlend50(134, 36, 28, C_CREAM);
            gfx.fillCircle(134, 36, 20, C_CREAM);
            for (int x = 4; x < CANVAS_W; x += 38) {
                int h = 18 + ((x * 7) % 18);
                gfx.fillRect(x, 106 - h, 30, h, rgb565BE(18, 16, 36));
                gfx.fillRect(x + 7, 106 - h + 6, 4, 5, C_GOLD);
                gfx.fillRect(x + 17, 106 - h + 6, 4, 5, C_AMBER);
            }
            break;
        }
        case BG_CARNIVAL_TENT: {
            // Bold red & cream circus stripes!
            for (int x = 0; x < CANVAS_W; x += 22) {
                gfx.fillRect(x, 0, 11, 90, rgb565BE(142, 22, 40));
                gfx.fillRect(x + 11, 0, 11, 90, rgb565BE(224, 198, 152));
            }
            gfx.fillRectBlend50(0, 0, CANVAS_W, 90, rgb565BE(28, 14, 32));
            static const uint16_t FL[4] = { C_GOLD, C_CYAN, C_PINK, C_EMERALD };
            for (int x = 0; x < CANVAS_W; x += 18) {
                gfx.fillTriangle(x, 0, x + 9, 12, x + 18, 0, FL[(x / 18) & 3]);
            }
            gfx.fillRect(0, 88, CANVAS_W, 20, C_WOOD);
            gfx.drawHLine(0, 88, CANVAS_W, C_GOLD);
            break;
        }
        case BG_SNOWY_PEAK: {
            gfx.fillGradientV(0, 92, 16, 38, 78, 78, 134, 192);
            gfx.fillTriangle(0, 92, 68, 34, 138, 92, rgb565BE(150, 186, 224));
            gfx.fillTriangle(44, 54, 68, 34, 92, 54, C_WHITE);
            gfx.fillTriangle(120, 92, 202, 28, 268, 92, rgb565BE(130, 168, 210));
            gfx.fillTriangle(176, 48, 202, 28, 228, 48, C_WHITE);
            gfx.fillRect(0, 90, CANVAS_W, 18, rgb565BE(214, 236, 255));
            gfx.drawHLine(0, 90, CANVAS_W, C_WHITE);
            for (int i = 0; i < 16; ++i) {
                int sx = (int)fmodf(i * 41.0f + sinf(t * 2.2f + i) * 7.0f + 268.0f, 268.0f);
                int sy = (int)fmodf(i * 19.0f + t * 28.0f, 92.0f);
                gfx.putPixel(sx, sy, C_WHITE);
            }
            break;
        }
        case BG_RIVER_BROOK: {
            gfx.fillGradientV(0, 62, 52, 136, 214, 134, 206, 242);
            gfx.fillGradientV(62, 106, 18, 96, 164, 10, 52, 112);
            for (int x = -18; x < CANVAS_W + 18; x += 26) {
                int wx = x + ((int)(t * 48.0f) % 26);
                gfx.drawHLine(wx, 72, 12, C_CYAN);
                gfx.drawHLine(wx + 8, 88, 10, C_WHITE);
            }
            break;
        }
        case BG_RETRO_CRT: {
            // Classic 8-bit jet black arcade screen with subtle scanlines & neon border!
            gfx.clear(C_BLACK);
            for (int y = 0; y < 106; y += 4) gfx.drawHLine(0, y, CANVAS_W, rgb565BE(8, 10, 18));
            gfx.drawRect(2, 2, CANVAS_W - 4, 102, C_CYAN);
            for (int i = 0; i < 16; ++i) {
                gfx.putPixel((i * 59 + 11) % CANVAS_W, 8 + ((i * 31) % 88), rgb565BE(80, 90, 120));
            }
            break;
        }
        case BG_COMIC_CLOSEUP: {
            // Pop-art WarioWare halftone comic studio backdrop!
            gfx.fillGradientV(0, 106, 250, 198, 66, 232, 92, 62);
            // Bold comic sunburst rays from center
            for (int i = 0; i < 12; ++i) {
                float a = (float)i * 0.5236f + t * 0.35f;
                int x1 = CANVAS_CX + (int)(cosf(a) * 160.0f);
                int y1 = 54 + (int)(sinf(a) * 100.0f);
                int x2 = CANVAS_CX + (int)(cosf(a + 0.16f) * 160.0f);
                int y2 = 54 + (int)(sinf(a + 0.16f) * 100.0f);
                gfx.fillTriangle(CANVAS_CX, 54, x1, y1, x2, y2, C_GOLD, true);
            }
            break;
        }
        case BG_CHAPEL_GLASS: {
            gfx.fillGradientV(0, 106, 20, 10, 40, 44, 18, 60);
            gfx.fillRoundedRect(24, 14, 28, 64, rgb565BE(44, 96, 178));
            gfx.fillRoundedRect(216, 14, 28, 64, rgb565BE(152, 42, 98));
            gfx.drawRect(24, 14, 28, 64, C_GOLD);
            gfx.drawRect(216, 14, 28, 64, C_GOLD);
            gfx.fillRect(0, 92, CANVAS_W, 16, C_STONE_DK);
            break;
        }
        case BG_STORM_CLIFF: {
            bool flash = (((int)(t * 3.5f)) % 8) == 0 && (fmodf(t * 3.5f, 1.0f) < 0.12f);
            gfx.fillGradientV(0, 92, flash ? 52 : 12, flash ? 56 : 16, flash ? 86 : 36, 24, 28, 52);
            if (flash) gfx.drawLine(90, 0, 112, 46, C_CYAN, 2);
            gfx.fillRect(0, 90, CANVAS_W, 18, C_STONE_DK);
            gfx.drawHLine(0, 90, CANVAS_W, C_STONE);
            break;
        }
    }
}

void drawPie(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillRoundedRect(cx - 14, cy - 5, 28, 10, C_AMBER);
    gfx.fillRect(cx - 12, cy - 5, 24, 4, C_CREAM);
    gfx.fillCircle(cx - 5, cy - 5, 2, C_CRIMSON);
    gfx.fillCircle(cx,     cy - 6, 2, C_CRIMSON);
    gfx.fillCircle(cx + 5, cy - 5, 2, C_CRIMSON);
    gfx.drawRect(cx - 14, cy - 5, 28, 10, C_WOOD_DARK);
}

void drawApple(GfxCanvas& gfx, int cx, int cy, int r) {
    gfx.fillCircle(cx, cy, r, C_RED_BRIGHT);
    gfx.drawCircle(cx, cy, r, C_OUTLINE);
    gfx.putPixel(cx - r / 2, cy - r / 2, C_WHITE);
    gfx.drawVLine(cx, cy - r - 3, 4, C_WOOD_DARK);
    gfx.fillRect(cx + 1, cy - r - 2, 3, 2, C_GRASS_HI);
}

void drawAcorn(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillCircle(cx, cy + 2, 5, C_AMBER);
    gfx.fillRoundedRect(cx - 6, cy - 5, 12, 5, C_WOOD_DARK);
    gfx.drawVLine(cx, cy - 8, 3, C_WOOD_DARK);
}

void drawBalloon(GfxCanvas& gfx, int cx, int cy, int r, uint16_t col) {
    gfx.drawVLine(cx, cy + r, 18, C_CREAM);
    gfx.fillCircle(cx, cy, r, col);
    gfx.drawCircle(cx, cy, r, C_OUTLINE);
    if (r >= 6) gfx.fillCircle(cx - r / 3, cy - r / 3, r / 4 + 1, C_WHITE);
    gfx.fillTriangle(cx, cy + r, cx - 3, cy + r + 4, cx + 3, cy + r + 4, col);
}

void drawCauldron(GfxCanvas& gfx, int cx, int cy, float t, uint16_t brewCol) {
    gfx.fillCircleBlend50(cx, cy - 10, 20, brewCol);
    gfx.fillCircle(cx, cy, 18, C_STONE_DK);
    gfx.drawCircle(cx, cy, 18, C_OUTLINE);
    gfx.fillRoundedRect(cx - 20, cy - 14, 40, 7, C_STONE);
    gfx.fillRect(cx - 16, cy - 13, 32, 4, brewCol);
    // Bubbling brew!
    int b = (int)(t * 9.0f) % 6;
    gfx.fillCircle(cx - 8, cy - 16 - (b & 3), 3, brewCol);
    gfx.fillCircle(cx + 6, cy - 17 - ((b + 2) & 3), 2, C_WHITE);
}

void drawFryingPan(GfxCanvas& gfx, int cx, int cy, int tilt) {
    gfx.drawLine(cx + 22, cy, cx + 48, cy - 4 + tilt, C_STONE, 4);
    gfx.fillRoundedRect(cx - 24, cy - 4 + tilt / 2, 48, 10, C_STONE_DK);
    gfx.drawRect(cx - 24, cy - 4 + tilt / 2, 48, 10, C_STONE);
}

void drawPancake(GfxCanvas& gfx, int cx, int cy, bool flipEdge) {
    if (flipEdge) {
        gfx.fillRoundedRect(cx - 16, cy - 2, 32, 4, C_AMBER);
    } else {
        gfx.fillRoundedRect(cx - 16, cy - 4, 32, 8, C_AMBER);
        gfx.fillRect(cx - 13, cy - 3, 26, 4, C_GOLD);
        gfx.fillRect(cx - 4, cy - 5, 8, 3, C_CREAM); // butter pat!
    }
}

void drawToaster(GfxCanvas& gfx, int cx, int cy, int toastPopY) {
    // Golden toast slice popping out!
    int ty = cy - 12 - toastPopY;
    gfx.fillRoundedRect(cx - 14, ty, 28, 22, C_AMBER);
    gfx.fillRect(cx - 11, ty + 3, 22, 16, C_CREAM);
    // Chrome toaster body!
    gfx.fillRoundedRect(cx - 22, cy - 10, 44, 26, C_STONE);
    gfx.fillRect(cx - 18, cy - 6, 8, 18, C_WHITE);
    gfx.drawRect(cx - 22, cy - 10, 44, 26, C_OUTLINE);
    gfx.fillRect(cx + 22, cy, 6, 4, C_CRIMSON); // toaster lever!
}

void drawTeacup(GfxCanvas& gfx, int cx, int cy, float fill01) {
    gfx.drawCircle(cx + 15, cy, 6, C_WHITE);
    gfx.fillRoundedRect(cx - 14, cy - 12, 28, 24, C_CREAM);
    int h = (int)(clampf(fill01, 0.0f, 1.0f) * 20.0f);
    if (h > 0) gfx.fillRect(cx - 12, cy + 10 - h, 24, h, rgb565BE(152, 82, 32));
    gfx.drawRect(cx - 14, cy - 12, 28, 24, C_OUTLINE);
}

void drawCandle(GfxCanvas& gfx, int cx, int cy, bool lit, float t) {
    gfx.fillRect(cx - 4, cy, 8, 22, C_CREAM);
    gfx.drawRect(cx - 4, cy, 8, 22, C_WOOD);
    gfx.drawVLine(cx, cy - 3, 3, C_OUTLINE);
    if (lit) {
        int flick = ((int)(t * 14.0f) & 1) ? 1 : -1;
        gfx.fillCircleBlend50(cx, cy - 8, 10, C_AMBER);
        gfx.fillTriangle(cx - 4, cy - 4, cx + flick, cy - 15, cx + 4, cy - 4, C_ORANGE);
        gfx.fillCircle(cx, cy - 6, 2, C_WHITE);
    }
}

void drawTargetBullseye(GfxCanvas& gfx, int cx, int cy, int r) {
    gfx.fillCircle(cx, cy, r, C_RED_BRIGHT);
    gfx.fillCircle(cx, cy, r * 2 / 3, C_WHITE);
    gfx.fillCircle(cx, cy, r / 3, C_RED_BRIGHT);
    gfx.fillCircle(cx, cy, 2, C_GOLD);
    gfx.drawCircle(cx, cy, r, C_OUTLINE);
}

void drawBowlingPin(GfxCanvas& gfx, int cx, int cy, bool fallen) {
    if (fallen) {
        gfx.fillRoundedRect(cx - 9, cy + 2, 18, 6, C_WHITE);
        gfx.fillRect(cx - 2, cy + 2, 4, 6, C_CRIMSON);
    } else {
        gfx.fillRoundedRect(cx - 4, cy - 14, 8, 20, C_WHITE);
        gfx.fillCircle(cx, cy - 14, 3, C_WHITE);
        gfx.fillRect(cx - 4, cy - 9, 8, 2, C_CRIMSON);
        gfx.drawRect(cx - 4, cy - 14, 8, 20, C_OUTLINE);
    }
}

void drawNail(GfxCanvas& gfx, int cx, int topY, int depth) {
    int y = topY + depth;
    gfx.fillRect(cx - 6, y, 12, 3, C_STONE);
    gfx.fillRect(cx - 2, y + 3, 4, 26 - depth, C_WHITE);
    gfx.drawRect(cx - 6, y, 12, 3, C_OUTLINE);
}

void drawHammer(GfxCanvas& gfx, int cx, int cy, bool swung) {
    if (swung) {
        gfx.fillRect(cx - 10, cy - 4, 22, 10, C_STONE);
        gfx.fillRect(cx + 12, cy - 2, 26, 5, C_WOOD);
    } else {
        gfx.fillRect(cx - 6, cy - 22, 18, 10, C_STONE);
        gfx.fillRect(cx + 4, cy - 12, 5, 24, C_WOOD);
    }
}

void drawAnvil(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillRect(cx - 22, cy - 10, 44, 8, C_STONE);
    gfx.fillTriangle(cx - 22, cy - 10, cx - 34, cy - 6, cx - 22, cy - 2, C_STONE);
    gfx.fillRect(cx - 12, cy - 2, 24, 12, C_STONE_DK);
    gfx.fillRect(cx - 18, cy + 10, 36, 5, C_STONE);
}

void drawKey(GfxCanvas& gfx, int cx, int cy) {
    gfx.drawRingThick(cx - 14, cy, 7, 2, C_GOLD);
    gfx.fillRect(cx - 7, cy - 2, 24, 4, C_GOLD);
    gfx.fillRect(cx + 9, cy + 2, 3, 5, C_GOLD);
    gfx.fillRect(cx + 14, cy + 2, 3, 6, C_GOLD);
}

void drawKeyhole(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillCircle(cx, cy, 18, C_AMBER);
    gfx.drawRingThick(cx, cy, 18, 2, C_GOLD);
    gfx.fillCircle(cx, cy - 4, 5, C_BLACK);
    gfx.fillTriangle(cx, cy - 2, cx - 6, cy + 10, cx + 6, cy + 10, C_BLACK);
}

void drawNeedle(GfxCanvas& gfx, int cx, int cy) {
    gfx.fillRect(cx - 3, cy - 34, 6, 68, C_STONE);
    gfx.drawVLine(cx - 1, cy - 34, 68, C_WHITE);
    // Needle eye hole!
    gfx.fillRect(cx - 2, cy - 10, 4, 16, C_BLACK);
    gfx.drawRect(cx - 3, cy - 11, 6, 18, C_GOLD);
}

void drawBigRedButton(GfxCanvas& gfx, int cx, int cy, bool pressed) {
    gfx.fillRoundedRect(cx - 34, cy + 4, 68, 16, C_STONE_DK);
    gfx.drawRect(cx - 34, cy + 4, 68, 16, C_STONE);
    int py = pressed ? cy + 2 : cy - 10;
    gfx.fillRoundedRect(cx - 26, py, 52, 16, C_RED_BRIGHT);
    gfx.fillRect(cx - 20, py + 2, 40, 4, C_PINK);
    gfx.drawRect(cx - 26, py, 52, 16, C_OUTLINE);
}

void drawGiantWolfNose(GfxCanvas& gfx, int cx, int cy, bool flared) {
    // Big goofy WarioWare close-up Wolf snout!
    gfx.fillRoundedRect(cx - 56, cy - 36, 112, 62, rgb565BE(94, 96, 114));
    gfx.fillRoundedRect(cx - 32, cy - 10, 64, 34, rgb565BE(34, 30, 40));
    // Two giant nostrils!
    int nr = flared ? 11 : 9;
    gfx.fillCircle(cx - 14, cy + 8, nr, C_BLACK);
    gfx.fillCircle(cx + 14, cy + 8, nr, C_BLACK);
    gfx.drawCircle(cx - 14, cy + 8, nr + 1, C_STONE);
    gfx.drawCircle(cx + 14, cy + 8, nr + 1, C_STONE);
}

void drawFinger(GfxCanvas& gfx, int tipX, int tipY) {
    gfx.fillRoundedRect(tipX - 5, tipY, 10, 32, rgb565BE(255, 206, 168));
    gfx.drawRect(tipX - 5, tipY, 10, 32, C_OUTLINE);
    gfx.fillRect(tipX - 3, tipY + 2, 6, 6, C_CREAM); // fingernail!
}

void drawTooth(GfxCanvas& gfx, int cx, int cy, int pullY) {
    int y = cy - pullY;
    gfx.fillRoundedRect(cx - 10, y - 14, 20, 26, C_WHITE);
    gfx.drawRect(cx - 10, y - 14, 20, 26, C_OUTLINE);
    gfx.fillRect(cx - 6, y - 10, 4, 8, C_CREAM);
}

void drawMosquito(GfxCanvas& gfx, int cx, int cy, float t) {
    int flap = ((int)(t * 40.0f) & 1) ? -5 : 4;
    gfx.drawLine(cx, cy, cx - 8, cy + flap, C_WHITE, 1);
    gfx.drawLine(cx, cy, cx + 8, cy + flap, C_WHITE, 1);
    gfx.fillCircle(cx, cy, 4, C_OUTLINE);
    gfx.fillCircle(cx + 2, cy + 1, 2, C_CRIMSON);
    gfx.drawLine(cx - 4, cy, cx - 10, cy + 2, C_OUTLINE, 1);
}

void drawFish(GfxCanvas& gfx, int cx, int cy, bool flipX, uint16_t col) {
    int d = flipX ? -1 : 1;
    gfx.fillCircle(cx, cy, 6, col);
    gfx.fillTriangle(cx - d * 6, cy, cx - d * 13, cy - 5, cx - d * 13, cy + 5, col);
    gfx.putPixel(cx + d * 3, cy - 2, C_WHITE);
    gfx.putPixel(cx + d * 4, cy - 2, C_BLACK);
}

void drawRadish(GfxCanvas& gfx, int cx, int cy, int liftY) {
    int y = cy - liftY;
    // Leafy green tops!
    gfx.fillTriangle(cx, y - 8, cx - 12, y - 24, cx - 2, y - 22, C_GRASS_HI);
    gfx.fillTriangle(cx, y - 8, cx + 12, y - 24, cx + 2, y - 22, C_GRASS);
    gfx.fillTriangle(cx, y - 8, cx - 4, y - 28, cx + 4, y - 28, C_EMERALD);
    // Plump white & crimson radish bulb!
    gfx.fillCircle(cx, y + 4, 12, C_WHITE);
    gfx.fillCircle(cx, y - 2, 9, C_PINK);
    gfx.fillTriangle(cx - 8, y + 10, cx, y + 22, cx + 8, y + 10, C_WHITE);
    gfx.drawCircle(cx, y + 4, 12, C_OUTLINE);
}

void drawSpider(GfxCanvas& gfx, int cx, int cy, int webTopY) {
    gfx.drawVLine(cx, webTopY, cy - webTopY, C_WHITE);
    gfx.fillCircle(cx, cy, 7, C_NIGHT);
    gfx.drawCircle(cx, cy, 7, C_VIOLET);
    gfx.putPixel(cx - 2, cy - 2, C_RED_BRIGHT);
    gfx.putPixel(cx + 2, cy - 2, C_RED_BRIGHT);
    for (int i = -1; i <= 1; ++i) {
        gfx.drawLine(cx - 7, cy + i * 2, cx - 13, cy + i * 5, C_OUTLINE, 1);
        gfx.drawLine(cx + 7, cy + i * 2, cx + 13, cy + i * 5, C_OUTLINE, 1);
    }
}

void drawUfo(GfxCanvas& gfx, int cx, int cy, float t) {
    gfx.fillCircle(cx, cy - 4, 7, C_CYAN);
    gfx.fillRoundedRect(cx - 14, cy - 2, 28, 7, C_EMERALD);
    int b = (int)(t * 10.0f) % 3;
    gfx.fillCircle(cx - 8 + b * 8, cy + 1, 2, C_GOLD);
}

void drawLander(GfxCanvas& gfx, int cx, int cy, bool thrust) {
    if (thrust) {
        gfx.fillTriangle(cx - 5, cy + 8, cx, cy + 19, cx + 5, cy + 8, C_ORANGE);
        gfx.fillTriangle(cx - 2, cy + 8, cx, cy + 15, cx + 2, cy + 8, C_GOLD);
    }
    gfx.drawLine(cx - 6, cy + 6, cx - 11, cy + 12, C_WHITE, 1);
    gfx.drawLine(cx + 6, cy + 6, cx + 11, cy + 12, C_WHITE, 1);
    gfx.fillRoundedRect(cx - 8, cy - 6, 16, 13, C_GOLD);
    gfx.fillRect(cx - 4, cy - 3, 8, 5, C_CYAN);
}

void drawMeterBar(GfxCanvas& gfx, int x, int y, int w, int h, float val01, uint16_t fillCol) {
    gfx.fillRect(x, y, w, h, C_OUTLINE);
    gfx.drawRect(x, y, w, h, C_WHITE);
    int fw = (int)(clampf(val01, 0.0f, 1.0f) * (float)(w - 4));
    if (fw > 0) gfx.fillRect(x + 2, y + 2, fw, h - 4, fillCol);
}

void drawSweetMeter(GfxCanvas& gfx, int x, int y, int w, int h, float cursor01, float z0, float z1) {
    gfx.fillRect(x, y, w, h, C_OUTLINE);
    gfx.drawRect(x, y, w, h, C_CREAM);
    int zx = x + 2 + (int)(z0 * (w - 4));
    int zw = (int)((z1 - z0) * (w - 4));
    if (zw < 4) zw = 4;
    gfx.fillRect(zx, y + 2, zw, h - 4, C_GOLD);
    gfx.fillRect(zx + zw / 2 - 2, y + 2, 4, h - 4, C_WHITE);
    int cx = x + 2 + (int)(clampf(cursor01, 0.0f, 1.0f) * (w - 4));
    gfx.fillRect(cx - 2, y - 3, 5, h + 6, C_RED_BRIGHT);
    gfx.drawVLine(cx, y - 3, h + 6, C_WHITE);
}

} // namespace MgScenes
