#include <Arduino.h>
#include "pin_config.h"
#include "display_rm67162.h"
#include "input_hw.h"
#include "gfx_canvas.h"
#include "game.h"

static InputHardware  g_input;
static DisplayRM67162 g_display;
static GfxCanvas      g_canvas;
static RedWareGame    g_game;

static constexpr uint32_t TARGET_FRAME_US = 16667; // Locked 60.0 Hz

static uint32_t g_lastFrameUs = 0;
static uint32_t g_nextFrameUs = 0;
static uint32_t g_fpsTimerMs  = 0;
static uint32_t g_frameCount  = 0;
static uint32_t g_renderSumUs = 0;

void setup() {
    Serial.begin(115200);
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0) < 1200) {
        delay(10);
    }

    Serial.println();
    Serial.println("================================================");
    Serial.printf("  REDWARE! 213 Microgames - %s\n", BOARD_NAME_STR);
    Serial.println("================================================");
    Serial.printf("[SYS] CPU=%u MHz, FreeHeap=%u, FreePSRAM=%u\n",
                  ESP.getCpuFreqMHz(), ESP.getFreeHeap(), ESP.getFreePsram());

    randomSeed((uint32_t)esp_random());

    if (!g_display.begin(false)) {
        Serial.println("[ERR] Display::begin failed!");
    } else {
#ifdef BOARD_T_DISPLAY_S3_LCD
        Serial.println("[DISP] ST7789V 320x170 16MHz 8080 IPS LCD OK");
#else
        Serial.println("[DISP] RM67162 536x240 75MHz QSPI AMOLED OK");
#endif
    }

    // Init input AFTER display power rail (GPIO 38) is enabled so touch rail is powered!
    g_input.begin();

    if (!g_canvas.begin()) {
        Serial.println("[ERR] GfxCanvas::begin failed!");
        while (true) { delay(1000); }
    }
    Serial.printf("[GFX] Ready. FreeHeap=%u FreePSRAM=%u\n",
                  ESP.getFreeHeap(), ESP.getFreePsram());

    g_game.begin(&g_display);

    // Smooth AMOLED brightness fade-in on first frame
    g_display.setBrightness(0);
    g_game.render(g_canvas);
    g_display.flushFrame2x(g_canvas.backBuffer());
    for (int b = 0; b <= 232; b += 16) {
        g_display.setBrightness((uint8_t)b);
        delay(6);
    }
    g_display.setBrightness(232);

    if (!g_display.startAsyncTask()) {
        Serial.println("[ERR] Failed to start Core 0 display task!");
        while (true) { delay(1000); }
    }

    g_lastFrameUs = micros();
    g_nextFrameUs = g_lastFrameUs + TARGET_FRAME_US;
    g_fpsTimerMs  = millis();
    Serial.println("[GAME] REDWARE! running at locked 60Hz!");
}

void loop() {
    uint32_t nowUs = micros();
    float dt = (float)(nowUs - g_lastFrameUs) * 1e-6f;
    g_lastFrameUs = nowUs;
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 0.0001f) dt = 0.0001f;

    InputState in = {};
    g_input.poll(in, g_display.isFlipped180());

    g_game.update(dt, in);

    uint32_t r0 = micros();
    g_game.render(g_canvas);
    g_renderSumUs += (micros() - r0);

    g_display.waitFlushDone();
    g_display.submitFrame2x(g_canvas.backBuffer());
    g_canvas.swapBuffers();

    g_frameCount++;
    uint32_t nowMs = millis();
    if (nowMs - g_fpsTimerMs >= 3000) {
        float fps = (float)g_frameCount * 1000.0f / (float)(nowMs - g_fpsTimerMs);
        float avgRenderMs = (float)g_renderSumUs / (float)(g_frameCount * 1000);
        float flushMs = (float)g_display.lastFlushUs() / 1000.0f;
        Serial.printf("[PERF] %.1f FPS | render=%.2fms flush=%.2fms | FreeHeap=%u\n",
                      fps, avgRenderMs, flushMs, ESP.getFreeHeap());
        g_frameCount = 0;
        g_renderSumUs = 0;
        g_fpsTimerMs = nowMs;
    }

    int32_t remUs = (int32_t)(g_nextFrameUs - micros());
    if (remUs > 2500) {
        delay((uint32_t)((remUs - 1500) / 1000));
    }
    while ((int32_t)(g_nextFrameUs - micros()) > 0) {
    }
    g_nextFrameUs += TARGET_FRAME_US;
    if ((int32_t)(micros() - g_nextFrameUs) > (int32_t)(TARGET_FRAME_US * 2)) {
        g_nextFrameUs = micros() + TARGET_FRAME_US;
    }
}
