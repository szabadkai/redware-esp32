#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class DisplayRM67162 {
public:
    bool begin(bool flipped180 = false);
    void setBrightness(uint8_t level);
    void setFlipped180(bool flipped);
    bool isFlipped180() const { return _flipped180; }

    // Synchronous 2x nearest-neighbor flush (268x120 -> 536x240)
    void flushFrame2x(const uint16_t* fb268BE);

    // Dual-core asynchronous double-buffered flush on Core 0
    bool startAsyncTask();
    void waitFlushDone();
    void submitFrame2x(const uint16_t* fb268BE);
    uint32_t lastFlushUs() const { return _lastFlushUs; }

private:
    static void displayTaskEntry(void* arg);
    void displayTaskLoop();

    void csLow();
    void csHigh();
    void writeCmd(uint8_t c);
    void writeC8D8(uint8_t c, uint8_t d);
    void writeC8D16D16(uint8_t c, uint16_t d1, uint16_t d2);
    void applyRotation(bool flipped);

    void* _spiHandle = nullptr;
    uint8_t* _dmaBuf[2] = {nullptr, nullptr};
    bool _initialized = false;
    bool _flipped180 = false;

    SemaphoreHandle_t _frameReadySem = nullptr;
    SemaphoreHandle_t _flushDoneSem = nullptr;
    const uint16_t* volatile _pendingFb = nullptr;
    volatile uint32_t _lastFlushUs = 0;

    volatile bool _pendingBrightness = false;
    volatile uint8_t _targetBrightness = 220;
    volatile bool _pendingFlip = false;
    volatile bool _targetFlip = false;
};
