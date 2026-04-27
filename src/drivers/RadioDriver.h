#pragma once
#include "IRadio.h"
#include <RF24.h>

class RadioDriver : public IRadio
{
private:
    RF24 radio;
    const uint8_t address[6] = { 'A', 'U', 'D', 'I', 'O', '\0' };

public:
    RadioDriver(uint8_t cePin, uint8_t csnPin);
    void init() override;
    void setModeTX() override;
    void setModeRX() override;
    bool transmit(const uint8_t* payload, uint8_t length) override;
    bool enqueueTransmit(const uint8_t* payload, uint8_t length) override;
    void process() override;
    bool hasData() override;
    void receive(uint8_t* buffer, uint8_t length) override;
    void setChannel(uint8_t channel) override;
};