#include "DisplayController.h"
#include <Arduino.h>

const uint8_t DisplayController::DIGITS[10] = {
    0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110, // 0-4
    0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01101111  // 5-9
};

DisplayController::DisplayController(uint8_t data, uint8_t clock, uint8_t latch) : dataPin(data), latchPin(latch), clockPin(clock), currentDigit(0), lastUpdate(0) {
    for(int i=0; i<4; i++) buffer[i] = SEG_BLANK;
}

void DisplayController::init() {
    pinMode(dataPin, OUTPUT);
    pinMode(clockPin, OUTPUT);
    pinMode(latchPin, OUTPUT);
}

void DisplayController::showIDLE() {
    buffer[0] = SEG_I; buffer[1] = SEG_D; buffer[2] = SEG_L; buffer[3] = SEG_E;
}

void DisplayController::showTX() {
    buffer[0] = SEG_BLANK; buffer[1] = SEG_BLANK; buffer[2] = SEG_T; buffer[3] = SEG_X;
}

void DisplayController::showRX() {
    buffer[0] = SEG_BLANK; buffer[1] = SEG_BLANK; buffer[2] = SEG_R; buffer[3] = SEG_X;
}

void DisplayController::showChannel(uint8_t channel) {
    buffer[0] = SEG_C; 
    buffer[1] = SEG_H;
    buffer[2] = (channel > 9) ? DIGITS[channel / 10] : SEG_BLANK;
    buffer[3] = DIGITS[channel % 10];
}

void DisplayController::tick() {
    // Multiplex at roughly 250Hz (4ms per digit)
    if (micros() - lastUpdate > 4000) {
        lastUpdate = micros();
        
        // Digit selection mask (assumes common cathode layout, shifting a LOW bit)
        uint8_t digitMask = (1 << (3 - currentDigit)); 
        
        digitalWrite(latchPin, LOW);
        shiftOut(dataPin, clockPin, MSBFIRST, ~buffer[currentDigit]); // Segments
        shiftOut(dataPin, clockPin, MSBFIRST, digitMask);            // Digit select
        digitalWrite(latchPin, HIGH);

        currentDigit = (currentDigit + 1) % 4;
    }
}