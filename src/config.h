#pragma once

#define ENABLE_FHSS 1  // Set to 1 to enable 3000ms frequency hopping. Set to 0 for standard fixed channel.

// Hardware Pin Definitions
#define CE_PIN 7
#define CSN_PIN 8

#define PTT_PIN 2
#define CH_UP_PIN 5
#define CH_DOWN_PIN 6

// 74HC595 Pins
#define DATA_PIN 15
#define CLOCK_PIN 17
#define LATCH_PIN 16

// Audio Pins
#define MIC_PIN A0 // ADC1_CH6
#define SPK_PIN 10 // DAC2

// Optional software debounce (ms)
#ifndef BUTTON_SOFT_DEBOUNCE_MS
#define BUTTON_SOFT_DEBOUNCE_MS 50 // Increased slightly for ESP32
#endif