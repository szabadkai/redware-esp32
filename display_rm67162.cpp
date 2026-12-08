#include "pin_config.h"
#ifndef BOARD_T_DISPLAY_S3_LCD

#include "display_rm67162.h"
#include <Arduino.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <string.h>

// 120 source rows = 24 strips * 5 source rows = 24 strips * 10 physical rows (240 rows exact!)
static constexpr int SRC_STRIP_ROWS = 5;
static constexpr int DST_STRIP_ROWS = SRC_STRIP_ROWS * 2;               // 10 physical rows
static constexpr int STRIP_BYTES    = SCREEN_WIDTH * DST_STRIP_ROWS * 2; // 10,720 bytes
static constexpr int NUM_STRIPS     = CANVAS_H / SRC_STRIP_ROWS;        // 24 strips

// RM67162 MADCTL bits
static constexpr uint8_t MADCTL_LANDSCAPE_0   = 0x60; // MX | MV | RGB (536x240 default)
static constexpr uint8_t MADCTL_LANDSCAPE_180 = 0xA0; // MY | MV | RGB (536x240 flipped 180)

inline void DisplayRM67162::csLow() {
    digitalWrite(SCREEN_CS, LOW);
}

inline void DisplayRM67162::csHigh() {
    digitalWrite(SCREEN_CS, HIGH);
}

void DisplayRM67162::writeCmd(uint8_t c) {
    spi_transaction_ext_t t;
    memset(&t, 0, sizeof(t));
    t.base.flags = 0;
    t.base.cmd = 0x02;
    t.base.addr = ((uint32_t)c) << 8;
    t.base.length = 0;

    csLow();
    spi_device_polling_transmit((spi_device_handle_t)_spiHandle, (spi_transaction_t*)&t);
    csHigh();
}

void DisplayRM67162::writeC8D8(uint8_t c, uint8_t d) {
    spi_transaction_ext_t t;
    memset(&t, 0, sizeof(t));
    t.base.flags = SPI_TRANS_USE_TXDATA;
    t.base.cmd = 0x02;
    t.base.addr = ((uint32_t)c) << 8;
    t.base.tx_data[0] = d;
    t.base.length = 8;

    csLow();
    spi_device_polling_transmit((spi_device_handle_t)_spiHandle, (spi_transaction_t*)&t);
    csHigh();
}

void DisplayRM67162::writeC8D16D16(uint8_t c, uint16_t d1, uint16_t d2) {
    spi_transaction_ext_t t;
    memset(&t, 0, sizeof(t));
    t.base.flags = SPI_TRANS_USE_TXDATA;
    t.base.cmd = 0x02;
    t.base.addr = ((uint32_t)c) << 8;
    t.base.tx_data[0] = d1 >> 8;
    t.base.tx_data[1] = d1 & 0xFF;
    t.base.tx_data[2] = d2 >> 8;
    t.base.tx_data[3] = d2 & 0xFF;
    t.base.length = 32;

    csLow();
    spi_device_polling_transmit((spi_device_handle_t)_spiHandle, (spi_transaction_t*)&t);
    csHigh();
}

void DisplayRM67162::applyRotation(bool flipped) {
    _flipped180 = flipped;
    writeC8D8(0x36, flipped ? MADCTL_LANDSCAPE_180 : MADCTL_LANDSCAPE_0);
}

bool DisplayRM67162::begin(bool flipped180) {
    _flipped180 = flipped180;

    // Enable AMOLED power rail (GPIO 38 HIGH)
    pinMode(SCREEN_PWR_EN, OUTPUT);
    digitalWrite(SCREEN_PWR_EN, HIGH);
    delay(30);

    pinMode(SCREEN_CS, OUTPUT);
    digitalWrite(SCREEN_CS, HIGH);

    if (SCREEN_TE >= 0) {
        pinMode(SCREEN_TE, INPUT);
    }

    // Hardware reset panel (official LilyGO RM67162 reset pulse timing)
    pinMode(SCREEN_RST, OUTPUT);
    digitalWrite(SCREEN_RST, HIGH);
    delay(120);
    digitalWrite(SCREEN_RST, LOW);
    delay(250);
    digitalWrite(SCREEN_RST, HIGH);
    delay(200);

    spi_bus_config_t buscfg = {};
    buscfg.data0_io_num = SCREEN_SDIO0;
    buscfg.data1_io_num = SCREEN_SDIO1;
    buscfg.sclk_io_num  = SCREEN_SCLK;
    buscfg.data2_io_num = SCREEN_SDIO2;
    buscfg.data3_io_num = SCREEN_SDIO3;
    buscfg.data4_io_num = -1;
    buscfg.data5_io_num = -1;
    buscfg.data6_io_num = -1;
    buscfg.data7_io_num = -1;
    buscfg.max_transfer_sz = STRIP_BYTES + 32;
    buscfg.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_GPIO_PINS;
    buscfg.intr_flags = 0;

    esp_err_t ret = spi_bus_initialize(SPI3_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        Serial.printf("[DISP] spi_bus_initialize failed: %d\n", (int)ret);
        return false;
    }

    spi_device_interface_config_t devcfg = {};
    devcfg.command_bits = 8;
    devcfg.address_bits = 24;
    devcfg.dummy_bits = 0;
    devcfg.mode = 0;
    devcfg.clock_speed_hz = 75000000; // Official 75MHz RM67162 QSPI clock
    devcfg.spics_io_num = -1;
    devcfg.flags = SPI_DEVICE_HALFDUPLEX;
    devcfg.queue_size = 2;

    spi_device_handle_t handle = nullptr;
    ret = spi_bus_add_device(SPI3_HOST, &devcfg, &handle);
    if (ret != ESP_OK) {
        Serial.printf("[DISP] spi_bus_add_device failed: %d\n", (int)ret);
        return false;
    }
    _spiHandle = handle;
    spi_device_acquire_bus(handle, portMAX_DELAY);

    _dmaBuf[0] = (uint8_t*)heap_caps_aligned_alloc(16, STRIP_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    _dmaBuf[1] = (uint8_t*)heap_caps_aligned_alloc(16, STRIP_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!_dmaBuf[0] || !_dmaBuf[1]) {
        Serial.println("[DISP] DMA strip buffer allocation failed!");
        return false;
    }

    // Official RM67162 QSPI initialization sequence (run twice per LilyGo_AMOLED reliability practice)
    for (int pass = 0; pass < 2; ++pass) {
        writeC8D8(0xFE, 0x00); // Page 00H
        writeCmd(0x11);        // Sleep Out
        delay(120);

        writeC8D8(0xFE, 0x05); // Page 05H
        writeC8D8(0x05, 0x05); // ELVSS -3.95V

        writeC8D8(0xFE, 0x01); // Page 01H
        writeC8D8(0x73, 0x25); // OVSS -4.0V

        writeC8D8(0xFE, 0x00); // Page 00H
        applyRotation(_flipped180);
        writeC8D8(0x3A, 0x55); // 16-bit RGB565
        writeC8D8(0x51, 0x00); // Brightness 0 initially
        writeCmd(0x29);        // Display ON
        delay(120);
        writeC8D8(0x51, 0xD8); // Vibrant AMOLED brightness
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
        writeC8D8(0x51, level);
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

// Crisp nearest-neighbor 2x horizontal + 2x vertical expander: 5x268 -> 10x536 pixels
static inline void IRAM_ATTR expandStrip2x(const uint16_t* __restrict__ srcBase, uint8_t* __restrict__ dstBytes) {
    uint32_t* dst32 = (uint32_t*)dstBytes;
    for (int r = 0; r < SRC_STRIP_ROWS; ++r) {
        const uint16_t* s = srcBase + r * CANVAS_W;
        uint32_t* out0 = dst32 + (r * 2) * CANVAS_W;
        uint32_t* out1 = dst32 + (r * 2 + 1) * CANVAS_W;
        for (int x = 0; x < CANVAS_W; ++x) {
            uint32_t p = s[x];
            uint32_t pair = (p << 16) | p;
            out0[x] = pair;
            out1[x] = pair;
        }
    }
}

void DisplayRM67162::flushFrame2x(const uint16_t* fb268BE) {
    if (!_initialized || !fb268BE) return;
    uint32_t t0 = micros();

    writeC8D16D16(0x2A, 0, SCREEN_WIDTH - 1);
    writeC8D16D16(0x2B, 0, SCREEN_HEIGHT - 1);
    writeCmd(0x2C);

    spi_device_handle_t handle = (spi_device_handle_t)_spiHandle;
    spi_transaction_ext_t trans[2];

    // Pre-expand strip 0 into DMA buffer 0
    expandStrip2x(fb268BE, _dmaBuf[0]);

    csLow();

    int cur = 0;
    for (int i = 0; i < NUM_STRIPS; ++i) {
        spi_transaction_ext_t& t = trans[cur];
        memset(&t, 0, sizeof(t));
        if (i == 0) {
            t.base.flags = SPI_TRANS_MODE_QIO;
            t.base.cmd = 0x32;
            t.base.addr = 0x002C00; // RM67162 QSPI RAMWR opcode
        } else {
            t.base.flags = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD |
                           SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY;
            t.command_bits = 0;
            t.address_bits = 0;
            t.dummy_bits = 0;
        }
        t.base.tx_buffer = _dmaBuf[cur];
        t.base.length = STRIP_BYTES * 8;

        spi_device_polling_start(handle, (spi_transaction_t*)&t, portMAX_DELAY);

        // Expand next strip into ping-pong DMA buffer while QSPI hardware clocks out current strip
        if (i + 1 < NUM_STRIPS) {
            expandStrip2x(fb268BE + (i + 1) * SRC_STRIP_ROWS * CANVAS_W, _dmaBuf[1 - cur]);
        }

        spi_device_polling_end(handle, portMAX_DELAY);
        cur = 1 - cur;
    }

    csHigh();
    _lastFlushUs = micros() - t0;
}

bool DisplayRM67162::startAsyncTask() {
    _frameReadySem = xSemaphoreCreateBinary();
    _flushDoneSem = xSemaphoreCreateBinary();
    if (!_frameReadySem || !_flushDoneSem) return false;
    xSemaphoreGive(_flushDoneSem);
    BaseType_t ok = xTaskCreatePinnedToCore(
        displayTaskEntry, "rm67162_disp", 4096, this, 2, nullptr, 0);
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
            writeC8D8(0x51, _targetBrightness);
        }
        if (_pendingFlip) {
            _pendingFlip = false;
            applyRotation(_targetFlip);
        }
        const uint16_t* fb = _pendingFb;
        if (fb) {
            flushFrame2x(fb);
        }
        xSemaphoreGive(_flushDoneSem);
    }
}

void DisplayRM67162::waitFlushDone() {
    if (_flushDoneSem) {
        xSemaphoreTake(_flushDoneSem, portMAX_DELAY);
    }
}

void DisplayRM67162::submitFrame2x(const uint16_t* fb268BE) {
    _pendingFb = fb268BE;
    xSemaphoreGive(_frameReadySem);
}

#endif // !BOARD_T_DISPLAY_S3_LCD
