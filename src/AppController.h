#pragma once
#include "IRadio.h"
#include "IAudioStream.h"
#include "IDisplay.h"
#include "config.h" // Needed to read ENABLE_FHSS

enum class AppState { IDLE, TX, RX, SHOW_CH };

#define RX_QUEUE_SIZE 16
#define RX_QUEUE_MASK (RX_QUEUE_SIZE - 1)

class AppController {
private:
    IRadio& radio;
    IAudioStream& sampler;
    IAudioStream& player;
    IDisplay& display;

    AppState currentState;
    
    // Debounce state
    bool lastPtt, lastUp, lastDown;
    unsigned long lastDebounceTime;
    unsigned long displayTimeout;

    // RX Ring Buffer
    uint8_t rxQueue[RX_QUEUE_SIZE][32];
    volatile uint8_t rxHead;
    volatile uint8_t rxTail;

#if ENABLE_FHSS
    static const uint8_t hopTable[8];
    uint8_t hopIndex;
    unsigned long lastHopTime;
#else
    uint8_t currentChannel;
#endif

    static AppController* instance; 

    void changeChannel(int8_t direction);

public:
    AppController(IRadio& r, IAudioStream& s, IAudioStream& p, IDisplay& d);
    void init();
    void tick(bool ptt, bool up, bool down);

    static void onBufferFull(uint8_t* buffer);
    static void onBufferEmpty(uint8_t* buffer);
};