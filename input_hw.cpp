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

    Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
    Wire.setTimeOut(15);
    delay(40);

    // Quick I2C probe on (SDA=3, SCL=2) to verify CST816T touch presence
    int foundI2c = 0;
    for (uint8_t a = 1; a < 127; ++a) {
        if (i2cProbe(a)) {
            Serial.printf("[I2C] Found device @ 0x%02X\n", a);
            foundI2c++;
        }
    }
    if (foundI2c == 0) {
        Serial.println("[I2C] No I2C devices on SDA=3, SCL=2");
    }

    if (i2cProbe(CST816_ADDR)) {
        _hasTouch = true;
        // Read chip ID register (0xA7)
        Wire.beginTransmission(CST816_ADDR);
        Wire.write(0xA7);
        if (Wire.endTransmission(false) == 0 &&
            Wire.requestFrom((uint8_t)CST816_ADDR, (uint8_t)1) == 1) {
            _chipId = Wire.read();
        }
        // Enable touch interrupt pulse & disable auto-sleep so taps have 0ms wake latency!
        Wire.beginTransmission(CST816_ADDR);
        Wire.write(0xFA); Wire.write(0x40);
        Wire.endTransmission();

        Wire.beginTransmission(CST816_ADDR);
        Wire.write(0xFE); Wire.write(0x01);
        Wire.endTransmission();

        pinMode(TOUCH_IRQ, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(TOUCH_IRQ), isrTouch, FALLING);
        Serial.printf("[INPUT] CST816T touch @ 0x15 (chipId=0x%02X) + GPIO0 button\n", _chipId);
    } else {
        _hasTouch = false;
        // Non-touch 1.91" AMOLED variant uses GPIO 21 as a second user button
        pinMode(BTN_ALT_PIN, INPUT_PULLUP);
        Serial.println("[INPUT] Non-touch 1.91\" variant: GPIO0 + GPIO21 buttons");
    }
}

bool InputHardware::readCst816(bool& down, int16_t& rawX, int16_t& rawY) {
    Wire.beginTransmission(CST816_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)CST816_ADDR, (uint8_t)6) != 6) return false;

    (void)Wire.read(); // gesture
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

    // Fast 14ms arcade debounce on physical button(s) so rapid WarioWare mashing feels crisp!
    bool rawBtn = (digitalRead(BTN_BOOT_PIN) == LOW);
    if (!_hasTouch) {
        rawBtn = rawBtn || (digitalRead(BTN_ALT_PIN) == LOW);
    }
    if (rawBtn != _prevBtnRaw) {
        _prevBtnRaw = rawBtn;
        _btnDebounceMs = now;
    }
    if ((now - _btnDebounceMs) >= 14) {
        _btnStable = rawBtn;
    }

    // Capacitive touch polling (zero-lag on IRQ, periodic refresh while held or idle)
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
                    // CST816T on LilyGO 1.91" maps directly to 536x240 in rotation 0
                    int16_t lx = rx / 2;
                    int16_t ly = ry / 2;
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

    out.btnDown = _btnStable;
    out.touchDown = curTouch;
    out.touchJustPressed = (curTouch && !_prevTouchDown);
    out.touchX = _lastTouchX;
    out.touchY = _lastTouchY;
    _prevTouchDown = curTouch;

    // Unified ONE-BUTTON signal
    bool unified = (_btnStable || curTouch);
    out.down = unified;
    out.justPressed = (unified && !_prevUnifiedDown);
    out.justReleased = (!unified && _prevUnifiedDown);
    if (out.justPressed) {
        _pressStartMs = now;
    }
    out.holdMs = unified ? (now - _pressStartMs) : 0;
    _prevUnifiedDown = unified;
}
