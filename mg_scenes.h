#pragma once
#include "gfx_canvas.h"

// Rich shared AMOLED scenic backgrounds & bespoke hand-drawn pixel props
// Used across all 10 WarioWare character stages so every microgame pops!

enum SceneBg : uint8_t {
    BG_SUNNY_MEADOW = 0,
    BG_AUTUMN_GROVE,
    BG_DAWN_CANYON,
    BG_KITCHEN_COZY,
    BG_WOOD_WORKSHOP,
    BG_WITCH_LAB,
    BG_GRAVEYARD_MIST,
    BG_ROOFTOP_NIGHT,
    BG_CARNIVAL_TENT,
    BG_SNOWY_PEAK,
    BG_RIVER_BROOK,
    BG_RETRO_CRT,
    BG_COMIC_CLOSEUP,
    BG_CHAPEL_GLASS,
    BG_STORM_CLIFF
};

namespace MgScenes {
    void drawBg(GfxCanvas& gfx, SceneBg bg, float t);

    // Bespoke hand-drawn pixel props for vivid WarioWare visual gags!
    void drawPie(GfxCanvas& gfx, int cx, int cy);
    void drawApple(GfxCanvas& gfx, int cx, int cy, int r = 5);
    void drawAcorn(GfxCanvas& gfx, int cx, int cy);
    void drawBalloon(GfxCanvas& gfx, int cx, int cy, int r, uint16_t col);
    void drawCauldron(GfxCanvas& gfx, int cx, int cy, float t, uint16_t brewCol);
    void drawFryingPan(GfxCanvas& gfx, int cx, int cy, int tilt);
    void drawPancake(GfxCanvas& gfx, int cx, int cy, bool flipEdge);
    void drawToaster(GfxCanvas& gfx, int cx, int cy, int toastPopY);
    void drawTeacup(GfxCanvas& gfx, int cx, int cy, float fill01);
    void drawCandle(GfxCanvas& gfx, int cx, int cy, bool lit, float t);
    void drawTargetBullseye(GfxCanvas& gfx, int cx, int cy, int r);
    void drawBowlingPin(GfxCanvas& gfx, int cx, int cy, bool fallen);
    void drawNail(GfxCanvas& gfx, int cx, int topY, int depth);
    void drawHammer(GfxCanvas& gfx, int cx, int cy, bool swung);
    void drawAnvil(GfxCanvas& gfx, int cx, int cy);
    void drawKey(GfxCanvas& gfx, int cx, int cy);
    void drawKeyhole(GfxCanvas& gfx, int cx, int cy);
    void drawNeedle(GfxCanvas& gfx, int cx, int cy);
    void drawBigRedButton(GfxCanvas& gfx, int cx, int cy, bool pressed);
    void drawGiantWolfNose(GfxCanvas& gfx, int cx, int cy, bool flared);
    void drawFinger(GfxCanvas& gfx, int tipX, int tipY);
    void drawTooth(GfxCanvas& gfx, int cx, int cy, int pullY);
    void drawMosquito(GfxCanvas& gfx, int cx, int cy, float t);
    void drawFish(GfxCanvas& gfx, int cx, int cy, bool flipX, uint16_t col);
    void drawRadish(GfxCanvas& gfx, int cx, int cy, int liftY);
    void drawSpider(GfxCanvas& gfx, int cx, int cy, int webTopY);
    void drawUfo(GfxCanvas& gfx, int cx, int cy, float t);
    void drawLander(GfxCanvas& gfx, int cx, int cy, bool thrust);
    void drawMeterBar(GfxCanvas& gfx, int x, int y, int w, int h, float val01, uint16_t fillCol);
    void drawSweetMeter(GfxCanvas& gfx, int x, int y, int w, int h, float cursor01, float z0, float z1);
}
