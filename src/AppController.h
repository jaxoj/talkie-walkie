#pragma once
#include "IRadio.h"
#include "IAudioStream.h"
#include "IDisplay.h"

enum class AppState { IDLE, TX, RX, SHOW_CH };

class AppController {
private:
    IRadio& radio;
    IAudioStream& sampler;
    IAudioStream& player;
    IDisplay& display;

    AppState currentState;

    // FHSS Variables
    uint8_t hopIndex;
    unsigned long lastHopTime;
    unsigned long lastRxTime;

    unsigned long displayTimeout;
    
    // Debounce state
    bool lastPtt, lastUp, lastDown;
    unsigned long lastDebounceTime;

    static AppController* instance; // For ISR callbacks

    void changeChannel(int8_t direction, uint8_t source = 0);
    void resetToIdle();

public:
    AppController(IRadio& r, IAudioStream& s, IAudioStream& p, IDisplay& d);
    void init();
    void tick(bool ptt, bool up, bool down);

    // Callbacks for Ping-Pong buffers
    static void onBufferFull(uint8_t* buffer);
    static void onBufferEmpty(uint8_t* buffer);
};