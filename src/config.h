// Hardware Pin Definitions
#define CE_PIN 7
#define CSN_PIN 8
#define PTT_PIN 2
#define CH_UP_PIN 5
#define CH_DOWN_PIN 6

// Optional software debounce (ms). Set to 0 to rely on hardware RC debouncing.
#ifndef BUTTON_SOFT_DEBOUNCE_MS
#define BUTTON_SOFT_DEBOUNCE_MS 0
#endif

// 74HC595 Pins
#define DATA_PIN A1
#define CLOCK_PIN A3
#define LATCH_PIN A2