#include "AudioSubsystem.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Ping-Pong Buffers
volatile uint8_t audioBuffer[2][32];
volatile uint8_t activeBuffer = 0;
volatile uint8_t bufferIndex = 0;

// State flags
volatile bool isSampling = false;
volatile bool isPlaying = false;

BufferCallback samplerCallback = nullptr;
BufferCallback playerCallback = nullptr;

// ---------------- ADC / SAMPLER ----------------

void AudioSampler::init() {
    // Setup ADC: AVCC reference, Left Adjust (8-bit read from ADCH), Channel 0 (A0)
    ADMUX = (1 << REFS0) | (1 << ADLAR); 
    // Enable ADC, set prescaler to 64 (16MHz/64 = 250kHz ADC clock, fast enough for 8kHz)
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1); 
}

void AudioSampler::start(BufferCallback cb) {
    samplerCallback = cb;
    activeBuffer = 0;
    bufferIndex = 0;
    isSampling = true;
    
    // Ensure ADC is configured correctly for left-adjusted 8-bit reads on A0
    ADMUX = (1 << REFS0) | (1 << ADLAR); 
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1); 

    // Configure Timer2 for 8kHz Interrupts (Master Audio Clock)
    cli();
    TCCR2A = (1 << WGM21); // CTC Mode
    TCCR2B = (1 << CS21);  // Prescaler 8 (16Mhz/8 = 2MHz)
    OCR2A = 249;           // 2MHz / (249+1) = 8000 Hz
    TIMSK2 |= (1 << OCIE2A); // Enable interrupt
    sei();
}

void AudioSampler::stop() {
    isSampling = false;
    TIMSK2 &= ~(1 << OCIE2A); // Disable Timer2 interrupt
}

// ---------------- PWM / PLAYER ----------------

void AudioPlayer::init() {
    pinMode(9, OUTPUT);
    // Configure Timer1 for Fast PWM, 8-bit on Pin 9
    // Prescaler 1 = 62.5kHz PWM frequency (Inaudible, acts as DAC)
    TCCR1A = (1 << COM1A1) | (1 << WGM10);
    TCCR1B = (1 << WGM12) | (1 << CS10);
    OCR1A = 128; // Mid-point silence
}

void AudioPlayer::start(BufferCallback cb) {
    playerCallback = cb;
    activeBuffer = 0;
    bufferIndex = 0;
    isPlaying = true;

    // Use Timer2 for the 8kHz playback clock
    cli();
    TCCR2A = (1 << WGM21); 
    TCCR2B = (1 << CS21);  
    OCR2A = 249;           
    TIMSK2 |= (1 << OCIE2A); 
    sei();
}

void AudioPlayer::stop() {
    isPlaying = false;
    TIMSK2 &= ~(1 << OCIE2A); 
    OCR1A = 128; // Return speaker to center
}

// ---------------- MASTER 8kHz INTERRUPT ----------------

ISR(TIMER2_COMPA_vect) {
    if (isSampling) {
        // Start ADC conversion
        ADCSRA |= (1 << ADSC);
        // Wait for it (takes ~52us at 250kHz ADC clock)
        while (ADCSRA & (1 << ADSC));
        
        audioBuffer[activeBuffer][bufferIndex++] = ADCH;

        if (bufferIndex >= 32) {
            bufferIndex = 0;
            uint8_t readyBuffer = activeBuffer;
            activeBuffer = 1 - activeBuffer; // Swap buffer
            if (samplerCallback) {
                samplerCallback((uint8_t*)audioBuffer[readyBuffer]);
            }
        }
    } 
    else if (isPlaying) {
        OCR1A = audioBuffer[activeBuffer][bufferIndex++]; // Push byte to PWM
        
        if (bufferIndex >= 32) {
            bufferIndex = 0;
            uint8_t emptyBuffer = activeBuffer;
            activeBuffer = 1 - activeBuffer; // Swap buffer
            if (playerCallback) {
                playerCallback((uint8_t*)audioBuffer[emptyBuffer]);
            }
        }
    }
}