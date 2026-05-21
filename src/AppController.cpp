#include "AppController.h"
#include <Arduino.h>
#include "debug.h"
#include "config.h"

AppController* AppController::instance = nullptr;

#if ENABLE_FHSS
const uint8_t AppController::hopTable[8] = {15, 27, 43, 58, 72, 89, 101, 118};
#endif

AppController::AppController(IRadio& r, IAudioStream& s, IAudioStream& p, IDisplay& d) 
    : radio(r), sampler(s), player(p), display(d), currentState(AppState::IDLE), 
      lastPtt(false), lastUp(false), lastDown(false), lastDebounceTime(0),
      rxHead(0), rxTail(0) 
#if ENABLE_FHSS
      , hopIndex(0), lastHopTime(0)
#else
      , currentChannel(0)
#endif
{
    instance = this;
}

void AppController::init() {
    radio.init();
    sampler.init();
    player.init();
    display.init();
    
#if ENABLE_FHSS
    radio.setChannel(hopTable[hopIndex]);
#else
    radio.setChannel(currentChannel);
#endif

    radio.setModeRX();
    display.showIDLE();
}

void AppController::changeChannel(int8_t direction) {
    if (currentState == AppState::TX || currentState == AppState::RX) return;

#if ENABLE_FHSS
    // Manual sync for the FHSS table
    int newIdx = (int)hopIndex + direction;
    if (newIdx > 7) newIdx = 0;
    if (newIdx < 0) newIdx = 7;

    hopIndex = newIdx;
    lastHopTime = millis(); // Reset hop timer on manual override
    radio.setChannel(hopTable[hopIndex]);
    display.showChannel(hopIndex);
#else
    // Standard Fixed Channel Mode (0-99)
    int newChan = (int)currentChannel + direction;
    if (newChan > 99) newChan = 99;
    if (newChan < 0) newChan = 0;

    currentChannel = newChan;
    radio.setChannel(currentChannel);
    display.showChannel(currentChannel);
#endif

    currentState = AppState::SHOW_CH;
    displayTimeout = millis() + 1500; 
}

void AppController::tick(bool pttRaw, bool upRaw, bool downRaw) {
    display.tick();

    // --- Soft Debounce & Channel/Hop Sync ---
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

#if ENABLE_FHSS
    // --- Automatic FHSS Hopping (3000ms Interval) ---
    if (millis() - lastHopTime >= 3000) {
        lastHopTime = millis();
        hopIndex = (hopIndex + 1) % 8;
        radio.setChannel(hopTable[hopIndex]);
        
        if (currentState == AppState::IDLE) {
            display.showChannel(hopIndex);
            currentState = AppState::SHOW_CH;
            displayTimeout = millis() + 500;
        }
    }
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
        rxHead = rxTail = 0; // Flush stale RX data
    }

    // --- Display Timeout Handling ---
    if (currentState == AppState::SHOW_CH && (millis() > displayTimeout)) {
        currentState = AppState::IDLE;
        display.showIDLE();
    }

    // --- RX Fetch Logic (Safe from ISR) ---
    if (currentState == AppState::IDLE || currentState == AppState::SHOW_CH || currentState == AppState::RX) {
        while (radio.hasData()) {
            if (currentState != AppState::RX) {
                currentState = AppState::RX;
                display.showRX();
                player.start(onBufferEmpty);
            }
            
            uint8_t nextHead = (rxHead + 1) & RX_QUEUE_MASK;
            if (nextHead != rxTail) {
                radio.receive(rxQueue[rxHead], 32);
                rxHead = nextHead;
            } else {
                uint8_t dummy[32];
                radio.receive(dummy, 32); // Drop if full
            }
        }
    }

    // Process queued SPI TX packets
    radio.process();
}

// ISR Callback: Audio Buffer Full (ADC)
void AppController::onBufferFull(uint8_t* buffer) {
    if (instance && instance->currentState == AppState::TX) {
        instance->radio.enqueueTransmit(buffer, 32);
    }
}

// ISR Callback: Audio Buffer Empty (DAC)
void AppController::onBufferEmpty(uint8_t* buffer) {
    if (instance && instance->currentState == AppState::RX) {
        if (instance->rxTail != instance->rxHead) {
            for (int i = 0; i < 32; i++) {
                buffer[i] = instance->rxQueue[instance->rxTail][i];
            }
            instance->rxTail = (instance->rxTail + 1) & RX_QUEUE_MASK;
        } else {
            for(int i = 0; i < 32; i++) buffer[i] = 128; 
            instance->currentState = AppState::IDLE; 
            instance->display.showIDLE();
            instance->player.stop();
        }
    }
}