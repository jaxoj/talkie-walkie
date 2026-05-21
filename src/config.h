#pragma once

// Hardware Pin Definitions
#define CE_PIN 4
#define CSN_PIN 5

#define PTT_PIN 13
#define CH_UP_PIN 14
#define CH_DOWN_PIN 27

// 74HC595 Pins
#define DATA_PIN 33
#define CLOCK_PIN 32
#define LATCH_PIN 21

// Audio Pins
#define MIC_PIN 34 // ADC1_CH6
#define SPK_PIN 26 // DAC2

// FHSS Configuration
#define HOP_INTERVAL_MS 3000
const uint8_t HOP_TABLE[8] = {15, 27, 43, 58, 72, 89, 101, 118};
#define HOP_TABLE_SIZE 8

// Optional software debounce (ms)
#ifndef BUTTON_SOFT_DEBOUNCE_MS
#define BUTTON_SOFT_DEBOUNCE_MS 50 // Increased slightly for ESP32
#endif