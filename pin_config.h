#pragma once

// LILYGO T-Display-S3 AMOLED 1.91" (ESP32-S3R8, 16MB Flash, 8MB OPI PSRAM)
// Official pin mapping from Xinyuan-LilyGO/LilyGo-AMOLED-Series (BOARD_AMOLED_191)

// Physical landscape 1.91" 536x240 AMOLED QSPI Display (RM67162, MADCTL=0x60)
#define SCREEN_WIDTH    536
#define SCREEN_HEIGHT   240

// Logical crisp 2x pixel-art render canvas in fast internal SRAM (268x120 -> 536x240 exact!)
#define CANVAS_W        268
#define CANVAS_H        120
#define CANVAS_CX       134
#define CANVAS_CY       60

// RM67162 QSPI pins (BOARD_AMOLED_191)
#define SCREEN_SDIO0    18
#define SCREEN_SDIO1    7
#define SCREEN_SDIO2    48
#define SCREEN_SDIO3    5
#define SCREEN_SCLK     47
#define SCREEN_CS       6
#define SCREEN_RST      17
#define SCREEN_TE       9
#define SCREEN_PWR_EN   38   // AMOLED power enable (V2.0) / green LED (V1.0)

// Capacitive Touch I2C (CST816T @ 0x15 on touch variant; GPIO 21 is IRQ or Button2 on non-touch)
#define TOUCH_SDA       3
#define TOUCH_SCL       2
#define TOUCH_IRQ       21
#define CST816_ADDR     0x15

// Onboard User / BOOT Button (active LOW)
#define BTN_BOOT_PIN    0
#define BTN_ALT_PIN     21   // Used as extra button only if CST816T touch is not detected
