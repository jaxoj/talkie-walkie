#include <Arduino.h>
#include "AppController.h"
#include "drivers/RadioDriver.h"
#include "drivers/AudioSubsystem.h"
#include "drivers/DisplayController.h"
#include "config.h"
#include "debug.h"
#include <EEPROM.h>

// Instantiate Modules
RadioDriver radio(CE_PIN, CSN_PIN);
AudioSampler sampler;
AudioPlayer player;
DisplayController display(DATA_PIN, CLOCK_PIN, LATCH_PIN);
AppController app(radio, sampler, player, display);

static void speaker_beep(uint16_t freqHz, uint16_t durationMs) {
  // Simple blocking square wave on pin 9. Run only during setup (no ISRs active).
  pinMode(9, OUTPUT);
  unsigned long start = millis();
  unsigned long halfPeriod = 500000UL / (uint32_t)freqHz; // microseconds
  while ((millis() - start) < durationMs) {
    digitalWrite(9, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(9, LOW);
    delayMicroseconds(halfPeriod);
  }
  digitalWrite(9, LOW);
}

void setup()
{
  Serial.begin(115200);
  pinMode(PTT_PIN, INPUT_PULLUP);
  pinMode(CH_UP_PIN, INPUT_PULLUP);
  pinMode(CH_DOWN_PIN, INPUT_PULLUP);
  app.init();
}

void loop()
{
  // Read buttons (Active LOW, so invert with !)
  bool ptt = !digitalRead(PTT_PIN);
  bool up = !digitalRead(CH_UP_PIN);
  bool down = !digitalRead(CH_DOWN_PIN);

  app.tick(ptt, up, down);
  dbg_process();
}