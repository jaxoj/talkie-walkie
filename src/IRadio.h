#pragma once
#include <stdint.h>

class IRadio {
public:
    virtual ~IRadio() = default;
    virtual void init() = 0;
    virtual void setModeTX() = 0;
    virtual void setModeRX() = 0;
    virtual bool transmit(const uint8_t* payload, uint8_t length) = 0;
    // Enqueue a packet from ISR context; returns false if queue full.
    virtual bool enqueueTransmit(const uint8_t* payload, uint8_t length) = 0;
    // Called from main loop to process pending transmit queue.
    virtual void process() = 0;
    virtual bool hasData() = 0;
    virtual void receive(uint8_t* buffer, uint8_t length) = 0;
    virtual void setChannel(uint8_t channel) = 0;
};