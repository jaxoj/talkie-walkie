#include "AudioSubsystem.h"
#include "../config.h"

volatile uint8_t audioBuffer[2][32];
volatile uint8_t activeBuffer = 0;
volatile uint8_t bufferIndex = 0;

volatile bool isSampling = false;
volatile bool isPlaying = false;

BufferCallback samplerCallback = nullptr;
BufferCallback playerCallback = nullptr;

hw_timer_t * audioTimer = NULL;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

void IRAM_ATTR onAudioTimer() {
    portENTER_CRITICAL_ISR(&timerMux);
    
    if (isSampling) {
        // ESP32 ADC is 12-bit (0-4095). Bitshift by 4 to get 8-bit (0-255)
        uint16_t adcVal = analogRead(MIC_PIN);
        audioBuffer[activeBuffer][bufferIndex++] = (uint8_t)(adcVal >> 4);

        if (bufferIndex >= 32) {
            bufferIndex = 0;
            uint8_t readyBuffer = activeBuffer;
            activeBuffer = 1 - activeBuffer; 
            if (samplerCallback) samplerCallback((uint8_t*)audioBuffer[readyBuffer]);
        }
    } 
    else if (isPlaying) {
        // Built-in true 8-bit DAC
        dacWrite(SPK_PIN, audioBuffer[activeBuffer][bufferIndex++]);
        
        if (bufferIndex >= 32) {
            bufferIndex = 0;
            uint8_t emptyBuffer = activeBuffer;
            activeBuffer = 1 - activeBuffer; 
            if (playerCallback) playerCallback((uint8_t*)audioBuffer[emptyBuffer]);
        }
    }
    portEXIT_CRITICAL_ISR(&timerMux);
}

void setupAudioTimer() {
    if (audioTimer == NULL) {
        // 80MHz base clock divided by 80 = 1MHz timer tick
        audioTimer = timerBegin(0, 80, true);
        timerAttachInterrupt(audioTimer, &onAudioTimer, true);
        // 1MHz / 125 = 8000 Hz sample rate
        timerAlarmWrite(audioTimer, 125, true); 
        timerAlarmEnable(audioTimer);
    }
}

// ---------------- ADC / SAMPLER ----------------

void AudioSampler::init() {
    analogReadResolution(12);
    pinMode(MIC_PIN, INPUT);
}

void AudioSampler::start(BufferCallback cb) {
    samplerCallback = cb;
    activeBuffer = 0;
    bufferIndex = 0;
    isSampling = true;
    setupAudioTimer();
}

void AudioSampler::stop() {
    isSampling = false;
}

// ---------------- DAC / PLAYER ----------------

void AudioPlayer::init() {
    // DAC pin requires no explicit pinMode on ESP32
    dacWrite(SPK_PIN, 128); // Center the speaker voltage
}

void AudioPlayer::start(BufferCallback cb) {
    playerCallback = cb;
    activeBuffer = 0;
    bufferIndex = 0;
    isPlaying = true;
    setupAudioTimer();
}

void AudioPlayer::stop() {
    isPlaying = false;
    dacWrite(SPK_PIN, 128); // Return to silence (midpoint)
}