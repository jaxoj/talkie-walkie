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
    uint8_t currentChannel;
    unsigned long displayTimeout;
    
    // Debounce state
    bool lastPtt, lastUp, lastDown;
    unsigned long lastDebounceTime;

    static AppController* instance; 

    void changeChannel(int8_t direction);

public:
    AppController(IRadio& r, IAudioStream& s, IAudioStream& p, IDisplay& d);
    void init();
    void tick(bool ptt, bool up, bool down);

    static void onBufferFull(uint8_t* buffer);
    static void onBufferEmpty(uint8_t* buffer);
};