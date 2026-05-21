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