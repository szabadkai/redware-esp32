#pragma once
#include <stdint.h>
#include <stdbool.h>

struct InputState {
    // Unified ONE-BUTTON arcade state (GPIO 0 OR GPIO 21 OR touchscreen)
    bool down;
    bool justPressed;
    bool justReleased;
    uint32_t holdMs;

    // Separate button edge signals for Title Screen stage-select convenience
    bool btn0JustPressed;
    bool btnAltJustPressed;

    // Raw breakdown for visual feedback
    bool btnDown;
    bool touchDown;
    bool touchJustPressed;
    int16_t touchX;
    int16_t touchY;
};

class InputHardware {
public:
    void begin();
    void poll(InputState& out, bool flipped180 = false);
    bool hasTouch() const { return _hasTouch; }
    uint8_t touchChipId() const { return _chipId; }

private:
    bool readCst816(bool& down, int16_t& rawX, int16_t& rawY);

    bool _hasTouch = false;
    uint8_t _chipId = 0;

    bool _prevBtn0Raw = false, _btn0Stable = false;
    uint32_t _btn0DebMs = 0;
    bool _prevBtnAltRaw = false, _btnAltStable = false;
    uint32_t _btnAltDebMs = 0;

    bool _prevTouchDown = false;
    int16_t _lastTouchX = 134;
    int16_t _lastTouchY = 60;
    uint32_t _lastTouchPollMs = 0;

    bool _prevUnifiedDown = false;
    uint32_t _pressStartMs = 0;
};
