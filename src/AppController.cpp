#include "AppController.h"
#include <Arduino.h>
#include "debug.h"
#include "config.h"

AppController* AppController::instance = nullptr;

AppController::AppController(IRadio& r, IAudioStream& s, IAudioStream& p, IDisplay& d) 
    : radio(r), sampler(s), player(p), display(d), currentState(AppState::IDLE), 
      currentChannel(0), lastPtt(false), lastUp(false), lastDown(false), lastDebounceTime(0) {
    instance = this;
}

void AppController::init() {
    radio.init();
    sampler.init();
    player.init();
    display.init();
    
    radio.setChannel(currentChannel);
    radio.setModeRX();
    display.showIDLE();
}

void AppController::changeChannel(int8_t direction) {
    if (currentState == AppState::TX || currentState == AppState::RX) return; // Block during audio

    int newChan = (int)currentChannel + direction;
    
    // Limit to 99 so it displays neatly on a 4-digit 7-segment display (CH00 - CH99)
    if (newChan > 99) newChan = 99;
    if (newChan < 0) newChan = 0;

    currentChannel = newChan;
    radio.setChannel(currentChannel);

    currentState = AppState::SHOW_CH;
    display.showChannel(currentChannel);
    displayTimeout = millis() + 1500; // Show channel for 1.5 seconds
}

void AppController::tick(bool pttRaw, bool upRaw, bool downRaw) {
    display.tick(); // Keep multiplexing the display

    // --- Button Handling (Edge Detection with Soft Debounce) ---
#if BUTTON_SOFT_DEBOUNCE_MS > 0
    if ((millis() - lastDebounceTime) > BUTTON_SOFT_DEBOUNCE_MS) {
        if (upRaw && !lastUp) changeChannel(1);
        if (downRaw && !lastDown) changeChannel(-1);

        lastUp = upRaw;
        lastDown = downRaw;
        lastDebounceTime = millis();
    }
#else
    if (upRaw && !lastUp) changeChannel(1);
    if (downRaw && !lastDown) changeChannel(-1);
    lastUp = upRaw;
    lastDown = downRaw;
#endif

    // --- PTT State Machine ---
    if (pttRaw && currentState != AppState::TX) {
        currentState = AppState::TX;
        player.stop();
        display.showTX();
        radio.setModeTX();
        sampler.start(onBufferFull);
    } 
    else if (!pttRaw && currentState == AppState::TX) {
        currentState = AppState::IDLE;
        sampler.stop();
        radio.setModeRX();
        display.showIDLE();
    }

    // --- Display Timeout Handling ---
    if (currentState == AppState::SHOW_CH && (millis() > displayTimeout)) {
        currentState = AppState::IDLE;
        display.showIDLE();
    }

    // --- RX Trigger Logic ---
    if (currentState == AppState::IDLE || currentState == AppState::SHOW_CH) {
        if (radio.hasData()) {
            currentState = AppState::RX;
            display.showRX();
            player.start(onBufferEmpty);
        }
    }

    // Process queued SPI transmits out of ISR context
    radio.process();
}

void AppController::onBufferFull(uint8_t* buffer) {
    if (instance && instance->currentState == AppState::TX) {
        instance->radio.enqueueTransmit(buffer, 32);
    }
}

void AppController::onBufferEmpty(uint8_t* buffer) {
    if (instance && instance->currentState == AppState::RX) {
        if (instance->radio.hasData()) {
            instance->radio.receive(buffer, 32);
        } else {
            // Signal broke or packet dropped. Fill with center-point silence (128 for 8-bit DAC)
            for(int i=0; i<32; i++) buffer[i] = 128; 
            
            // Drop back to IDLE state so the radio waits for the next valid packet
            instance->currentState = AppState::IDLE; 
            instance->display.showIDLE();
            instance->player.stop();
        }
    }
}