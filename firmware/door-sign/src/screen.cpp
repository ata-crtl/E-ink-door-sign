#include "screen.h"

#include <Arduino.h>
#include <SPI.h>
#include <driver/gpio.h>

#include "canvas.h"
#include "pins.h"

// The commands and values are the maker's own start-up sequence for this screen (Waveshare's EPD_7in5_V2
// driver), with the refresh curves that are built into the panel.

static const SPISettings kSpeed(4000000, MSBFIRST, SPI_MODE0);
static const uint8_t kHeld[] = {kPinScreenCs, kPinScreenData, kPinScreenClock, kPinScreenDc, kPinScreenReset};

static void command(uint8_t c, std::initializer_list<uint8_t> data = {}) {
  SPI.beginTransaction(kSpeed);
  digitalWrite(kPinScreenDc, LOW);
  digitalWrite(kPinScreenCs, LOW);
  SPI.transfer(c);
  digitalWrite(kPinScreenCs, HIGH);
  if (data.size()) {
    digitalWrite(kPinScreenDc, HIGH);
    digitalWrite(kPinScreenCs, LOW);
    for (uint8_t d : data) SPI.transfer(d);
    digitalWrite(kPinScreenCs, HIGH);
  }
  SPI.endTransaction();
}

static void sendPicture(uint8_t c, const uint8_t* picture, bool inverted) {
  constexpr size_t kRow = kWidth / 8;
  uint8_t row[kRow];
  command(c);
  SPI.beginTransaction(kSpeed);
  digitalWrite(kPinScreenDc, HIGH);
  digitalWrite(kPinScreenCs, LOW);
  for (int y = 0; y < kHeight; y++) {
    for (size_t i = 0; i < kRow; i++) row[i] = inverted ? ~picture[y * kRow + i] : picture[y * kRow + i];
    SPI.writeBytes(row, kRow);
  }
  digitalWrite(kPinScreenCs, HIGH);
  SPI.endTransaction();
}

static bool waitUntilReady(uint32_t longest) {
  const uint32_t start = millis();
  while (digitalRead(kPinScreenBusy) == LOW) {
    if (millis() - start > longest) return false;
    delay(5);
  }
  return true;
}

bool screenShow(const uint8_t* picture, bool upsideDown) {
  for (uint8_t p : {kPinScreenCs, kPinScreenReset, kPinScreenDc}) {
    pinMode(p, OUTPUT);
    digitalWrite(p, HIGH);
  }
  pinMode(kPinScreenBusy, INPUT_PULLUP);  // so that an unplugged screen doesn't read as busy at random
  SPI.begin(kPinScreenClock, -1, kPinScreenData, -1);

  delay(20);
  digitalWrite(kPinScreenReset, LOW);
  delay(2);
  digitalWrite(kPinScreenReset, HIGH);
  delay(20);

  command(0x01, {0x07, 0x07, 0x3F, 0x3F});  // power: +-20 V for the rows, +-15 V for the columns
  command(0x06, {0x17, 0x17, 0x28, 0x17});  // start the booster gently
  command(0x04);                            // power on
  delay(100);
  bool ok = waitUntilReady(5000);

  uint32_t took = 0;
  if (ok) {
    command(0x00, {static_cast<uint8_t>(upsideDown ? 0x13 : 0x1F)});  // black and white, and which way up
    command(0x61, {0x03, 0x20, 0x01, 0xE0});                          // 800 x 480
    command(0x15, {0x00});
    command(0x50, {0x10, 0x07});
    command(0x60, {0x22});
    sendPicture(0x10, picture, true);   // what to change from: the opposite, so that every dot is redrawn
    sendPicture(0x13, picture, false);  // what to change to
    const uint32_t start = millis();
    command(0x12);  // refresh
    delay(100);
    ok = waitUntilReady(20000);
    took = millis() - start;
  }

  command(0x50, {0xF7});  // let the border float
  command(0x02);          // power off
  waitUntilReady(3000);
  command(0x07, {0xA5});  // deep sleep, until the next reset
  SPI.end();

  if (ok && took < 500) ok = false;  // no real refresh is this quick, so nothing is plugged in
  if (ok) Serial.printf("Screen: done in %lu ms\n", static_cast<unsigned long>(took));
  else Serial.println("Screen: no answer. Check the flat cable in J3, and which way up it is.");
  return ok;
}

void screenHoldPins() {
  for (uint8_t p : kHeld) {
    const auto pin = static_cast<gpio_num_t>(p);
    pinMode(p, OUTPUT);
    digitalWrite(p, p == kPinScreenCs || p == kPinScreenReset ? HIGH : LOW);
    gpio_hold_en(pin);
  }
  pinMode(kPinScreenBusy, INPUT);
}

void screenReleasePins() {
  // Set each wire to what it's being held at before letting go. A dip on reset would wake the screen.
  for (uint8_t p : kHeld) {
    const auto pin = static_cast<gpio_num_t>(p);
    gpio_set_level(pin, p == kPinScreenCs || p == kPinScreenReset);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_hold_dis(pin);
  }
}
