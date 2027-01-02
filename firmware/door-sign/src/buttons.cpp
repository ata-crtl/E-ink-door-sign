#include "buttons.h"

#include <Arduino.h>

#include "pins.h"

static const uint8_t kPins[] = {kPinEdit, kPinNext, kPinBack};
static volatile uint32_t last[3];
static volatile uint32_t count[3];
static uint32_t seen[3];

// Counted in the background, so that presses aren't missed while the screen is being drawn.
template <int B>
static void IRAM_ATTR pressed() {
  const uint32_t now = millis();
  if (now - last[B] > 180) count[B] = count[B] + 1;
  last[B] = now;
}

void buttonsBegin() {
  for (uint8_t p : kPins) pinMode(p, INPUT);  // the board has its own pull-up resistors
  attachInterrupt(digitalPinToInterrupt(kPinEdit), pressed<kEdit>, FALLING);
  attachInterrupt(digitalPinToInterrupt(kPinNext), pressed<kNext>, FALLING);
  attachInterrupt(digitalPinToInterrupt(kPinBack), pressed<kBack>, FALLING);
}

int buttonPresses(Button b) {
  const uint32_t now = count[b];
  const int n = static_cast<int>(now - seen[b]);
  seen[b] = now;
  return n;
}

bool buttonHeld(Button b) { return digitalRead(kPins[b]) == LOW; }
bool anyButtonHeld() { return buttonHeld(kEdit) || buttonHeld(kNext) || buttonHeld(kBack); }
