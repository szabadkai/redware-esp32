#pragma once
#include <stdint.h>
#include <stdbool.h>

struct InputState {
    // Unified ONE-BUTTON arcade state (GPIO 0 button OR screen touch OR GPIO 21 alt button)
    bool down;
    bool justPressed;
    bool justReleased;
    uint32_t holdMs;

    // Raw breakdown for visual feedback (touch ripple coordinates, etc.)
    bool btnDown;
    bool touchDown;
    bool touchJustPressed;
    int16_t touchX; // Logical canvas coordinates (0..267)
    int16_t touchY; // Logical canvas coordinates (0..119)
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

    bool _prevBtnRaw = false;
    bool _btnStable = false;
    uint32_t _btnDebounceMs = 0;

    bool _prevTouchDown = false;
    int16_t _lastTouchX = 134;
    int16_t _lastTouchY = 60;
    uint32_t _lastTouchPollMs = 0;

    bool _prevUnifiedDown = false;
    uint32_t _pressStartMs = 0;
};
