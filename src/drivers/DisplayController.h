#include "IDisplay.h"

class DisplayController : public IDisplay
{
private:
    uint8_t dataPin, latchPin, clockPin;
    uint8_t buffer[4]; // Holds current segments for each of the 4 digits
    uint8_t currentDigit;
    unsigned long lastUpdate;

    // Segment maps (A-G, DP)
    static const uint8_t SEG_I = 0b00000110;
    static const uint8_t SEG_D = 0b01011110;
    static const uint8_t SEG_L = 0b00111000;
    static const uint8_t SEG_E = 0b01111001;
    static const uint8_t SEG_T = 0b01111000;
    static const uint8_t SEG_X = 0b01110110; // Approximation
    static const uint8_t SEG_R = 0b01010000;
    static const uint8_t SEG_C = 0b00111001;
    static const uint8_t SEG_H = 0b01110110;
    static const uint8_t SEG_BLANK = 0x00;
    static const uint8_t DIGITS[10];

public:
    DisplayController(uint8_t data, uint8_t clock, uint8_t latch);
    void init() override;
    void tick() override;
    void showIDLE() override;
    void showTX() override;
    void showRX() override;
    void showChannel(uint8_t channel) override;
};