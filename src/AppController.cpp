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

void AppController::changeChannel(int8_t direction, uint8_t source) {
    if (currentState == AppState::TX || currentState == AppState::RX) return; // Block during audio

    int prevChan = currentChannel;
    int newChan = (int)currentChannel + direction;
    if (newChan > 125) newChan = 125;
    if (newChan < 0) newChan = 0;

    currentChannel = newChan;
    radio.setChannel(currentChannel);

    currentState = AppState::SHOW_CH;
    display.showChannel(currentChannel);
    displayTimeout = millis() + 1500; // Show channel for 1.5 seconds

    dbg_log_channel_change((uint8_t)prevChan, (uint8_t)currentChannel, source);
}

void AppController::tick(bool pttRaw, bool upRaw, bool downRaw) {
    display.tick(); // MUST be called as fast as possible to multiplex the 74HC595

    // Button handling: optional software debounce (0 = disabled, rely on hardware RC)
#if BUTTON_SOFT_DEBOUNCE_MS > 0
    if ((millis() - lastDebounceTime) > BUTTON_SOFT_DEBOUNCE_MS) {
        if (upRaw && !lastUp) changeChannel(1, 1);
        if (downRaw && !lastDown) changeChannel(-1, 0);

        lastUp = upRaw;
        lastDown = downRaw;
        lastDebounceTime = millis();
    }
#else
    // No soft debounce: rely on hardware RC, perform edge detection only
    if (upRaw && !lastUp) changeChannel(1, 1);
    if (downRaw && !lastDown) changeChannel(-1, 0);
    lastUp = upRaw;
    lastDown = downRaw;
#endif

    // PTT State Machine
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

    // Return to IDLE from SHOW_CH after timeout
    if (currentState == AppState::SHOW_CH && (millis() > displayTimeout)) {
        currentState = AppState::IDLE;
        display.showIDLE();
    }

    // Handle RX state
    if (currentState == AppState::IDLE || currentState == AppState::SHOW_CH) {
        if (radio.hasData()) {
            currentState = AppState::RX;
            display.showRX();
            player.start(onBufferEmpty);
        }
    } else if (currentState == AppState::RX && !radio.hasData()) {
        // Simple fallback: If audio interrupts stop pulling data, return to idle
        // (Handled partially in buffer callbacks, but state resets here if stream breaks)
    }

    // Process any pending radio transmit packets (move SPI usage out of ISR)
    radio.process();
}

void AppController::onBufferFull(uint8_t* buffer) {
    if (instance && instance->currentState == AppState::TX) instance->radio.enqueueTransmit(buffer, 32);
}

void AppController::onBufferEmpty(uint8_t* buffer) {
    if (instance && instance->currentState == AppState::RX) {
        if (instance->radio.hasData()) {
            instance->radio.receive(buffer, 32);
        } else {
            // Fill with silence if packet dropped
            for(int i=0; i<32; i++) buffer[i] = 128; 
            instance->currentState = AppState::IDLE; // Stream broke, return to IDLE
            instance->display.showIDLE();
            instance->player.stop();
        }
    }
}