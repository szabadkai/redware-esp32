#pragma once

// =========================================================================
//  REDWARE! Multi-Board Pinout Configuration
//  Default:       LILYGO T-Display-S3 AMOLED 1.91" (536x240 RM67162 QSPI)
//  With -DBOARD_T_DISPLAY_S3_LCD:
//                 LILYGO T-Display-S3 IPS LCD 1.9" (320x170 ST7789V 8080)
// =========================================================================

// Logical pixel-art render canvas in fast internal SRAM (shared by all 213 microgames!)
#define CANVAS_W        268
#define CANVAS_H        120
#define CANVAS_CX       134
#define CANVAS_CY       60

#ifdef BOARD_T_DISPLAY_S3_LCD

// LILYGO T-Display-S3 (non-AMOLED 1.9" 320x170 IPS LCD, ST7789V 8-bit 8080 Parallel)
// Official pin mapping from Xinyuan-LilyGO/T-Display-S3
#define BOARD_NAME_STR  "T-Display-S3 LCD 1.9\""
#define SCREEN_WIDTH    320
#define SCREEN_HEIGHT   170

#define LCD_PWR_ON      15   // Must be HIGH for battery & display power
#define LCD_BL_PIN      38   // 16-level pulse backlight driver
#define LCD_RST_PIN     5
#define LCD_CS_PIN      6
#define LCD_DC_PIN      7
#define LCD_WR_PIN      8
#define LCD_RD_PIN      9    // Must be HIGH
#define LCD_D0_PIN      39
#define LCD_D1_PIN      40
#define LCD_D2_PIN      41
#define LCD_D3_PIN      42
#define LCD_D4_PIN      45
#define LCD_D5_PIN      46
#define LCD_D6_PIN      47
#define LCD_D7_PIN      48

// Dual physical onboard buttons (active LOW)
#define BTN_BOOT_PIN    0
#define BTN_ALT_PIN     14

// Optional capacitive touch on T-Display-S3 Touch variant
#define TOUCH_SDA       18
#define TOUCH_SCL       17
#define TOUCH_IRQ       16
#define TOUCH_RST       21
#define CST816_ADDR     0x15

#else

// LILYGO T-Display-S3 AMOLED 1.91" (536x240 RM67162 QSPI)
// Official pin mapping from Xinyuan-LilyGO/LilyGo-AMOLED-Series (BOARD_AMOLED_191)
#define BOARD_NAME_STR  "AMOLED 1.91\""
#define SCREEN_WIDTH    536
#define SCREEN_HEIGHT   240

#define SCREEN_SDIO0    18
#define SCREEN_SDIO1    7
#define SCREEN_SDIO2    48
#define SCREEN_SDIO3    5
#define SCREEN_SCLK     47
#define SCREEN_CS       6
#define SCREEN_RST      17
#define SCREEN_TE       9
#define SCREEN_PWR_EN   38   // AMOLED power enable (V2.0) / green LED (V1.0)

// Capacitive Touch I2C (CST816T @ 0x15 on touch variant; GPIO 21 is Button2 on non-touch)
#define TOUCH_SDA       3
#define TOUCH_SCL       2
#define TOUCH_IRQ       21
#define CST816_ADDR     0x15

// Onboard User / BOOT Button (active LOW)
#define BTN_BOOT_PIN    0
#define BTN_ALT_PIN     21

#endif
