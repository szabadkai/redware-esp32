#include "pin_config.h"
#ifdef BOARD_T_DISPLAY_S3_LCD

#include "display_rm67162.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <string.h>

// 170 physical rows = 5 strips * 34 physical rows (exact!)
static constexpr int STRIP_ROWS  = 34;
static constexpr int NUM_STRIPS  = SCREEN_HEIGHT / STRIP_ROWS;       // 5 strips
static constexpr int STRIP_BYTES = SCREEN_WIDTH * STRIP_ROWS * 2;    // 21,760 bytes

static esp_lcd_panel_io_handle_t s_ioHandle    = nullptr;
static esp_lcd_panel_handle_t    s_panelHandle = nullptr;
static SemaphoreHandle_t         s_dmaDoneSem  = nullptr;

// Precomputed crisp integer nearest-neighbor scale LUTs: 268x120 -> 320x170
static uint16_t s_xMap[SCREEN_WIDTH];
static uint16_t s_yMap[SCREEN_HEIGHT];

// Official LilyGO T-Display-S3 ST7789V LCD_MODULE_CMD_1 calibration sequence
struct St7789Cmd {
    uint8_t cmd;
    uint8_t data[14];
    uint8_t len;
};

static const St7789Cmd LCD_ST7789V_INIT[] = {
    {0x11, {0}, 0x80},
    {0x3A, {0x05}, 1},
    {0xB2, {0x0B, 0x0B, 0x00, 0x33, 0x33}, 5},
    {0xB7, {0x75}, 1},
    {0xBB, {0x28}, 1},
    {0xC0, {0x2C}, 1},
    {0xC2, {0x01}, 1},
    {0xC3, {0x1F}, 1},
    {0xC6, {0x13}, 1},
    {0xD0, {0xA7}, 1},
    {0xD0, {0xA4, 0xA1}, 2},
    {0xD6, {0xA1}, 1},
    {0xE0, {0xF0, 0x05, 0x0A, 0x06, 0x06, 0x03, 0x2B, 0x32, 0x43, 0x36, 0x11, 0x10, 0x2B, 0x32}, 14},
    {0xE1, {0xF0, 0x08, 0x0C, 0x0B, 0x09, 0x24, 0x2B, 0x22, 0x43, 0x38, 0x15, 0x16, 0x2F, 0x37}, 14},
};

static bool IRAM_ATTR onI80ColorTransDone(esp_lcd_panel_io_handle_t,
                                          esp_lcd_panel_io_event_data_t*,
                                          void*) {
    BaseType_t hpWoken = pdFALSE;
    if (s_dmaDoneSem) xSemaphoreGiveFromISR(s_dmaDoneSem, &hpWoken);
    return hpWoken == pdTRUE;
}

// LilyGO T-Display-S3 16-level pulse backlight driver on GPIO 38
static void setLcdBacklightRaw(uint8_t level255) {
    static uint8_t curLvl = 0;
    static constexpr uint8_t STEPS = 16;
    uint8_t target = (level255 == 0) ? 0 : (uint8_t)(((uint16_t)level255 * STEPS + 127) / 255);
    if (target == 0 && level255 > 0) target = 1;
    if (target > STEPS) target = STEPS;

    if (target == 0) {
        digitalWrite(LCD_BL_PIN, LOW);
        delay(3);
        curLvl = 0;
        return;
    }
    if (curLvl == 0) {
        digitalWrite(LCD_BL_PIN, HIGH);
        curLvl = STEPS;
        delayMicroseconds(30);
    }
    int from = STEPS - curLvl;
    int to   = STEPS - target;
    int pulses = (STEPS + to - from) % STEPS;
    for (int i = 0; i < pulses; ++i) {
        digitalWrite(LCD_BL_PIN, LOW);
        delayMicroseconds(2);
        digitalWrite(LCD_BL_PIN, HIGH);
        delayMicroseconds(2);
    }
    curLvl = target;
}

void DisplayRM67162::applyRotation(bool flipped) {
    _flipped180 = flipped;
    if (!s_panelHandle) return;
    esp_lcd_panel_swap_xy(s_panelHandle, true);
    if (!flipped) {
        // Landscape default: USB-C on left
        esp_lcd_panel_mirror(s_panelHandle, false, true);
    } else {
        // Landscape 180° flip: USB-C on right
        esp_lcd_panel_mirror(s_panelHandle, true, false);
    }
    esp_lcd_panel_set_gap(s_panelHandle, 0, 35);
}

bool DisplayRM67162::begin(bool flipped180) {
    _flipped180 = flipped180;

    for (int x = 0; x < SCREEN_WIDTH; ++x)  s_xMap[x] = (uint16_t)((x * CANVAS_W) / SCREEN_WIDTH);
    for (int y = 0; y < SCREEN_HEIGHT; ++y) s_yMap[y] = (uint16_t)((y * CANVAS_H) / SCREEN_HEIGHT);

    // Enable board display power rail (GPIO 15 HIGH) & keep RD HIGH (GPIO 9)
    pinMode(LCD_PWR_ON, OUTPUT);
    digitalWrite(LCD_PWR_ON, HIGH);
    pinMode(LCD_RD_PIN, OUTPUT);
    digitalWrite(LCD_RD_PIN, HIGH);
    pinMode(LCD_BL_PIN, OUTPUT);
    digitalWrite(LCD_BL_PIN, LOW);
    delay(20);

    s_dmaDoneSem = xSemaphoreCreateBinary();
    if (!s_dmaDoneSem) return false;

    esp_lcd_i80_bus_handle_t i80Bus = nullptr;
    esp_lcd_i80_bus_config_t busCfg = {};
    busCfg.dc_gpio_num = (gpio_num_t)LCD_DC_PIN;
    busCfg.wr_gpio_num = (gpio_num_t)LCD_WR_PIN;
    busCfg.clk_src = LCD_CLK_SRC_PLL160M;
    busCfg.data_gpio_nums[0] = (gpio_num_t)LCD_D0_PIN;
    busCfg.data_gpio_nums[1] = (gpio_num_t)LCD_D1_PIN;
    busCfg.data_gpio_nums[2] = (gpio_num_t)LCD_D2_PIN;
    busCfg.data_gpio_nums[3] = (gpio_num_t)LCD_D3_PIN;
    busCfg.data_gpio_nums[4] = (gpio_num_t)LCD_D4_PIN;
    busCfg.data_gpio_nums[5] = (gpio_num_t)LCD_D5_PIN;
    busCfg.data_gpio_nums[6] = (gpio_num_t)LCD_D6_PIN;
    busCfg.data_gpio_nums[7] = (gpio_num_t)LCD_D7_PIN;
    busCfg.bus_width = 8;
    busCfg.max_transfer_bytes = STRIP_BYTES + 64;
    busCfg.dma_burst_size = 64;

    esp_err_t ret = esp_lcd_new_i80_bus(&busCfg, &i80Bus);
    if (ret != ESP_OK) {
        Serial.printf("[DISP] esp_lcd_new_i80_bus failed: %d\n", (int)ret);
        return false;
    }

    esp_lcd_panel_io_i80_config_t ioCfg = {};
    ioCfg.cs_gpio_num = (gpio_num_t)LCD_CS_PIN;
    ioCfg.pclk_hz = 16000000; // Official 16MHz 8-bit parallel pixel clock
    ioCfg.trans_queue_depth = 4;
    ioCfg.on_color_trans_done = onI80ColorTransDone;
    ioCfg.user_ctx = nullptr;
    ioCfg.lcd_cmd_bits = 8;
    ioCfg.lcd_param_bits = 8;
    ioCfg.dc_levels.dc_idle_level  = 0;
    ioCfg.dc_levels.dc_cmd_level   = 0;
    ioCfg.dc_levels.dc_dummy_level = 0;
    ioCfg.dc_levels.dc_data_level  = 1;
    ioCfg.flags.swap_color_bytes   = 0; // Canvas is already RGB565-BE (LV_COLOR_16_SWAP=1)!

    ret = esp_lcd_new_panel_io_i80(i80Bus, &ioCfg, &s_ioHandle);
    if (ret != ESP_OK) {
        Serial.printf("[DISP] esp_lcd_new_panel_io_i80 failed: %d\n", (int)ret);
        return false;
    }

    esp_lcd_panel_dev_config_t panelCfg = {};
    panelCfg.reset_gpio_num = (gpio_num_t)LCD_RST_PIN;
    panelCfg.rgb_ele_order  = LCD_RGB_ELEMENT_ORDER_RGB;
    panelCfg.bits_per_pixel = 16;

    ret = esp_lcd_new_panel_st7789(s_ioHandle, &panelCfg, &s_panelHandle);
    if (ret != ESP_OK) {
        Serial.printf("[DISP] esp_lcd_new_panel_st7789 failed: %d\n", (int)ret);
        return false;
    }

    esp_lcd_panel_reset(s_panelHandle);
    esp_lcd_panel_init(s_panelHandle);
    esp_lcd_panel_invert_color(s_panelHandle, true);
    applyRotation(_flipped180);
    esp_lcd_panel_disp_on_off(s_panelHandle, true);

    // Apply LilyGO's official ST7789V LCD_MODULE_CMD_1 gamma & porch tuning
    for (size_t i = 0; i < sizeof(LCD_ST7789V_INIT) / sizeof(St7789Cmd); ++i) {
        esp_lcd_panel_io_tx_param(s_ioHandle, LCD_ST7789V_INIT[i].cmd,
                                  LCD_ST7789V_INIT[i].data, LCD_ST7789V_INIT[i].len & 0x7F);
        if (LCD_ST7789V_INIT[i].len & 0x80) delay(120);
    }

    _dmaBuf[0] = (uint8_t*)heap_caps_aligned_alloc(64, STRIP_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    _dmaBuf[1] = (uint8_t*)heap_caps_aligned_alloc(64, STRIP_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!_dmaBuf[0] || !_dmaBuf[1]) {
        Serial.println("[DISP] i80 DMA strip buffer allocation failed!");
        return false;
    }

    _initialized = true;
    return true;
}

void DisplayRM67162::setBrightness(uint8_t level) {
    if (!_initialized) return;
    if (_frameReadySem) {
        _targetBrightness = level;
        _pendingBrightness = true;
    } else {
        setLcdBacklightRaw(level);
    }
}

void DisplayRM67162::setFlipped180(bool flipped) {
    if (!_initialized) return;
    if (_frameReadySem) {
        _targetFlip = flipped;
        _pendingFlip = true;
    } else {
        applyRotation(flipped);
    }
}

// Fast IRAM nearest-neighbor scaler: maps 268x120 source -> 320x34 strip
static inline void IRAM_ATTR scaleStripTo320(const uint16_t* __restrict__ fb268BE,
                                             int yStart,
                                             uint8_t* __restrict__ dstBytes) {
    uint16_t* dst = (uint16_t*)dstBytes;
    for (int r = 0; r < STRIP_ROWS; ++r) {
        const uint16_t* srcRow = fb268BE + (int)s_yMap[yStart + r] * CANVAS_W;
        uint16_t* outRow = dst + r * SCREEN_WIDTH;
        for (int x = 0; x < SCREEN_WIDTH; ++x) {
            outRow[x] = srcRow[s_xMap[x]];
        }
    }
}

void DisplayRM67162::flushFrame2x(const uint16_t* fb268BE) {
    if (!_initialized || !fb268BE || !s_panelHandle) return;
    uint32_t t0 = micros();

    scaleStripTo320(fb268BE, 0, _dmaBuf[0]);
    int cur = 0;

    for (int s = 0; s < NUM_STRIPS; ++s) {
        int y0 = s * STRIP_ROWS;
        int y1 = y0 + STRIP_ROWS;
        esp_err_t err = esp_lcd_panel_draw_bitmap(s_panelHandle, 0, y0, SCREEN_WIDTH, y1, _dmaBuf[cur]);

        // Scale next strip into the ping-pong DMA buffer while i80 hardware clocks out current strip!
        if (s + 1 < NUM_STRIPS) {
            scaleStripTo320(fb268BE, y1, _dmaBuf[1 - cur]);
        }

        if (err == ESP_OK) {
            if (xSemaphoreTake(s_dmaDoneSem, pdMS_TO_TICKS(100)) != pdTRUE) {
                Serial.printf("[DISP] i80 DMA timeout on strip %d\n", s);
            }
        } else {
            Serial.printf("[DISP] draw_bitmap err=%d on strip %d\n", (int)err, s);
        }
        cur = 1 - cur;
    }

    _lastFlushUs = micros() - t0;
}

bool DisplayRM67162::startAsyncTask() {
    _frameReadySem = xSemaphoreCreateBinary();
    _flushDoneSem = xSemaphoreCreateBinary();
    if (!_frameReadySem || !_flushDoneSem) return false;
    xSemaphoreGive(_flushDoneSem);
    BaseType_t ok = xTaskCreatePinnedToCore(
        displayTaskEntry, "st7789_disp", 4096, this, 2, nullptr, 0);
    return ok == pdPASS;
}

void DisplayRM67162::displayTaskEntry(void* arg) {
    ((DisplayRM67162*)arg)->displayTaskLoop();
}

void DisplayRM67162::displayTaskLoop() {
    while (true) {
        xSemaphoreTake(_frameReadySem, portMAX_DELAY);
        if (_pendingBrightness) {
            _pendingBrightness = false;
            setLcdBacklightRaw(_targetBrightness);
        }
        if (_pendingFlip) {
            _pendingFlip = false;
            applyRotation(_targetFlip);
        }
        const uint16_t* fb = _pendingFb;
        if (fb) flushFrame2x(fb);
        xSemaphoreGive(_flushDoneSem);
    }
}

void DisplayRM67162::waitFlushDone() {
    if (_flushDoneSem) xSemaphoreTake(_flushDoneSem, portMAX_DELAY);
}

void DisplayRM67162::submitFrame2x(const uint16_t* fb268BE) {
    _pendingFb = fb268BE;
    xSemaphoreGive(_frameReadySem);
}

// Unused QSPI private helpers (stubbed for clean linking)
void DisplayRM67162::csLow() {}
void DisplayRM67162::csHigh() {}
void DisplayRM67162::writeCmd(uint8_t) {}
void DisplayRM67162::writeC8D8(uint8_t, uint8_t) {}
void DisplayRM67162::writeC8D16D16(uint8_t, uint16_t, uint16_t) {}

#endif // BOARD_T_DISPLAY_S3_LCD
