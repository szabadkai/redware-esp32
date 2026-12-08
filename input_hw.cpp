#include "input_hw.h"
#include "pin_config.h"
#include <Arduino.h>
#include <Wire.h>

static volatile bool g_touchIrq = false;

static void IRAM_ATTR isrTouch() {
    g_touchIrq = true;
}

static bool i2cProbe(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

void InputHardware::begin() {
    pinMode(BTN_BOOT_PIN, INPUT_PULLUP);
#ifdef BOARD_T_DISPLAY_S3_LCD
    // T-Display-S3 IPS LCD always has BTN2 on GPIO 14 (independent of touch)
    pinMode(BTN_ALT_PIN, INPUT_PULLUP);
    pinMode(TOUCH_RST, OUTPUT);
    digitalWrite(TOUCH_RST, LOW);
    delay(10);
    digitalWrite(TOUCH_RST, HIGH);
    delay(40);
#endif

    Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
    Wire.setTimeOut(15);
    delay(40);

    int foundI2c = 0;
    for (uint8_t a = 1; a < 127; ++a) {
        if (i2cProbe(a)) {
            Serial.printf("[I2C] Found device @ 0x%02X\n", a);
            foundI2c++;
        }
    }
    if (foundI2c == 0) {
        Serial.printf("[I2C] No I2C devices on SDA=%d, SCL=%d\n", TOUCH_SDA, TOUCH_SCL);
    }

    if (i2cProbe(CST816_ADDR)) {
        _hasTouch = true;
        Wire.beginTransmission(CST816_ADDR);
        Wire.write(0xA7);
        if (Wire.endTransmission(false) == 0 &&
            Wire.requestFrom((uint8_t)CST816_ADDR, (uint8_t)1) == 1) {
            _chipId = Wire.read();
        }
        Wire.beginTransmission(CST816_ADDR);
        Wire.write(0xFA); Wire.write(0x40);
        Wire.endTransmission();

        Wire.beginTransmission(CST816_ADDR);
        Wire.write(0xFE); Wire.write(0x01);
        Wire.endTransmission();

        pinMode(TOUCH_IRQ, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(TOUCH_IRQ), isrTouch, FALLING);
        Serial.printf("[INPUT] CST816 touch @ 0x15 (chipId=0x%02X) + GPIO%d/GPIO%d buttons\n",
                      _chipId, BTN_BOOT_PIN, BTN_ALT_PIN);
    } else {
        _hasTouch = false;
        pinMode(BTN_ALT_PIN, INPUT_PULLUP);
        Serial.printf("[INPUT] Non-touch %s: GPIO%d + GPIO%d buttons\n",
                      BOARD_NAME_STR, BTN_BOOT_PIN, BTN_ALT_PIN);
    }
}

bool InputHardware::readCst816(bool& down, int16_t& rawX, int16_t& rawY) {
    Wire.beginTransmission(CST816_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)CST816_ADDR, (uint8_t)6) != 6) return false;

    (void)Wire.read();
    uint8_t fingers = Wire.read();
    uint8_t xh = Wire.read(), xl = Wire.read();
    uint8_t yh = Wire.read(), yl = Wire.read();

    down = (fingers > 0 && fingers <= 2);
    if (down) {
        rawX = (int16_t)(((xh & 0x0F) << 8) | xl);
        rawY = (int16_t)(((yh & 0x0F) << 8) | yl);
    }
    return true;
}

void InputHardware::poll(InputState& out, bool flipped180) {
    uint32_t now = millis();

    // Debounce GPIO 0 (14ms fast arcade debounce)
    bool prev0 = _btn0Stable;
    bool raw0 = (digitalRead(BTN_BOOT_PIN) == LOW);
    if (raw0 != _prevBtn0Raw) { _prevBtn0Raw = raw0; _btn0DebMs = now; }
    if ((now - _btn0DebMs) >= 14) _btn0Stable = raw0;
    out.btn0JustPressed = (_btn0Stable && !prev0);

    // Debounce secondary button (always active on T-Display-S3 LCD GPIO 14; active on non-touch AMOLED GPIO 21)
    bool prevAlt = _btnAltStable;
#ifdef BOARD_T_DISPLAY_S3_LCD
    bool pollAlt = true;
#else
    bool pollAlt = !_hasTouch;
#endif
    if (pollAlt) {
        bool rawAlt = (digitalRead(BTN_ALT_PIN) == LOW);
        if (rawAlt != _prevBtnAltRaw) { _prevBtnAltRaw = rawAlt; _btnAltDebMs = now; }
        if ((now - _btnAltDebMs) >= 14) _btnAltStable = rawAlt;
    } else {
        _btnAltStable = false;
    }
    out.btnAltJustPressed = (_btnAltStable && !prevAlt);

    bool curTouch = _prevTouchDown;
    if (_hasTouch) {
        bool irq = g_touchIrq;
        if (irq) g_touchIrq = false;
        bool shouldRead = irq ||
                          (digitalRead(TOUCH_IRQ) == LOW) ||
                          (_prevTouchDown && (now - _lastTouchPollMs >= 12)) ||
                          (now - _lastTouchPollMs >= 40);
        if (shouldRead) {
            _lastTouchPollMs = now;
            int16_t rx = 0, ry = 0;
            bool d = false;
            if (readCst816(d, rx, ry)) {
                curTouch = d;
                if (curTouch) {
#ifdef BOARD_T_DISPLAY_S3_LCD
                    // T-Display-S3 Touch CST816S portrait raw (0..169, 0..319) -> landscape logical (0..267, 0..119)
                    int16_t lx = (int16_t)(((int32_t)ry * CANVAS_W) / SCREEN_WIDTH);
                    int16_t ly = (int16_t)(((int32_t)(SCREEN_HEIGHT - 1 - rx) * CANVAS_H) / SCREEN_HEIGHT);
#else
                    int16_t lx = rx / 2;
                    int16_t ly = ry / 2;
#endif
                    if (flipped180) {
                        lx = (CANVAS_W - 1) - lx;
                        ly = (CANVAS_H - 1) - ly;
                    }
                    if (lx < 0) lx = 0;
                    if (lx >= CANVAS_W) lx = CANVAS_W - 1;
                    if (ly < 0) ly = 0;
                    if (ly >= CANVAS_H) ly = CANVAS_H - 1;
                    _lastTouchX = lx;
                    _lastTouchY = ly;
                }
            } else {
                curTouch = false;
            }
        }
    } else {
        curTouch = false;
    }

    out.btnDown = (_btn0Stable || _btnAltStable);
    out.touchDown = curTouch;
    out.touchJustPressed = (curTouch && !_prevTouchDown);
    out.touchX = _lastTouchX;
    out.touchY = _lastTouchY;
    _prevTouchDown = curTouch;

    bool unified = (out.btnDown || curTouch);
    out.down = unified;
    out.justPressed = (unified && !_prevUnifiedDown);
    out.justReleased = (!unified && _prevUnifiedDown);
    if (out.justPressed) _pressStartMs = now;
    out.holdMs = unified ? (now - _pressStartMs) : 0;
    _prevUnifiedDown = unified;
}
