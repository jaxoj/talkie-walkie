#pragma once
#include <stdint.h>

class IDisplay {
public:
    virtual ~IDisplay() = default;
    virtual void init() = 0;
    virtual void tick() = 0; // NEW: Required for 74HC595 multiplexing
    virtual void showIDLE() = 0;
    virtual void showTX() = 0;
    virtual void showRX() = 0;
    virtual void showChannel(uint8_t channel) = 0; // NEW
};