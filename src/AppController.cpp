#include "AppController.h"
#include <Arduino.h>
#include "debug.h"
#include "config.h"

// Magic bytes to identify a syncronization packet
const uint8_t SYNC_PACKET[32] = { 0x53, 0x59, 0x4E, 0x43, 0xFF, 0xFF, 0xFF, 0xFF };

AppController* AppController::instance = nullptr;

AppController::AppController(IRadio& r, IAudioStream& s, IAudioStream& p, IDisplay& d) 
    : radio(r), sampler(s), player(p), display(d), currentState(AppState::IDLE), 
      hopIndex(0), lastHopTime(0), lastPtt(false), lastUp(false), lastDown(false), lastDebounceTime(0) {
    instance = this;
}

void AppController::init() {
    radio.init();
    sampler.init();
    player.init();
    display.init();
    radio.setChannel(HOP_TABLE[hopIndex]);
    radio.setModeRX();
    display.showIDLE();
}

void AppController::resetToIdle() {
    currentState = AppState::IDLE;
    sampler.stop();
    player.stop();

    // Park on the Calling Channel (Index 0)
    hopIndex = 0;
    radio.setChannel(HOP_TABLE[hopIndex]);
    radio.setModeRX();
    display.showIDLE();
}

void AppController::changeChannel(int8_t direction, uint8_t source) {
    if (currentState == AppState::TX || currentState == AppState::RX) return;

    // Nudge the FHSS index to manually synchronize with the other radio
    int newIndex = (int)hopIndex + direction;
    if (newIndex >= HOP_TABLE_SIZE) newIndex = 0;
    if (newIndex < 0) newIndex = HOP_TABLE_SIZE - 1;

    hopIndex = newIndex;
    lastHopTime = millis(); // Reset hop timer on manual nudge
    
    radio.setChannel(HOP_TABLE[hopIndex]);

    currentState = AppState::SHOW_CH;
    display.showChannel(HOP_TABLE[hopIndex]);
    displayTimeout = millis() + 1500; 
}

void AppController::tick(bool pttRaw, bool upRaw, bool downRaw) {
    display.tick();

    // --- FHSS Automatic Hopping Logic (Only active during TX or RX) ---
    if ((currentState == AppState::TX || currentState == AppState::RX) && 
        (millis() - lastHopTime >= HOP_INTERVAL_MS)) {
        
        lastHopTime = millis();
        hopIndex = (hopIndex + 1) % HOP_TABLE_SIZE;
        radio.setChannel(HOP_TABLE[hopIndex]);
        
        // Brief visual indicator that a hop occurred
        display.showChannel(HOP_TABLE[hopIndex]);
        displayTimeout = millis() + 300; 
    }

    // --- PTT State Machine ---
    if (pttRaw && currentState != AppState::TX) {
        currentState = AppState::TX;
        player.stop();
        display.showTX();
        
        // 1. Ensure we are on the calling channel before blasting sync
        hopIndex = 0;
        radio.setChannel(HOP_TABLE[hopIndex]);
        radio.setModeTX();
        
        // 2. Transmit the SYNC packet a few times to ensure the receiver wakes up
        for(int i=0; i<3; i++) {
            radio.transmit(SYNC_PACKET, 32);
            delay(2);
        }

        // 3. Sync our timer and start sampling audio
        lastHopTime = millis();
        sampler.start(onBufferFull);
    } 
    else if (!pttRaw && currentState == AppState::TX) {
        resetToIdle();
    }

    // Return to previous display state after showing the hop channel
    if ((millis() > displayTimeout)) {
        if (currentState == AppState::TX) display.showTX();
        else if (currentState == AppState::RX) display.showRX();
        else display.showIDLE();
    }

    // --- Handle RX State & Sync ---
    if (currentState != AppState::TX) {
        if (radio.hasData()) {
            uint8_t buffer[32];
            radio.receive(buffer, 32);

            // Check if this is a SYNC packet
            if (buffer[0] == 0x53 && buffer[1] == 0x59 && buffer[2] == 0x4E && buffer[3] == 0x43) {
                // We received a SYNC! Align our timers and prepare for audio
                hopIndex = 0;
                lastHopTime = millis();
                lastRxTime = millis();
                
                if (currentState != AppState::RX) {
                    currentState = AppState::RX;
                    display.showRX();
                    player.start(onBufferEmpty);
                }
            } 
            else if (currentState == AppState::RX) {
                // It's normal audio data. The ping-pong callback will grab it next time.
                // We just record that we are still receiving a strong signal.
                lastRxTime = millis();
            }
        }

        // RX Timeout: If we are in RX but haven't heard anything for 500ms, the transmission ended.
        if (currentState == AppState::RX && (millis() - lastRxTime > 500)) {
            resetToIdle(); // Drops back to Channel 0 and waits
        }
    }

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
            // instance->currentState = AppState::IDLE; // Stream broke, return to IDLE
            // instance->display.showIDLE();
            // instance->player.stop();
        }
    }
}