// Where everything is wired on the door sign's own circuit board.
#pragma once
#include <stdint.h>

// Buttons: pulled up on the board, so they read low when pressed.
constexpr uint8_t kPinEdit = 4;   // SW1
constexpr uint8_t kPinNext = 5;   // SW2
constexpr uint8_t kPinBack = 6;   // SW3

// Half the battery's voltage, from two 1M resistors (R6 and R7).
constexpr uint8_t kPinBattery = 7;

// The screen, through J3.
constexpr uint8_t kPinScreenCs = 10;
constexpr uint8_t kPinScreenData = 11;
constexpr uint8_t kPinScreenClock = 12;
constexpr uint8_t kPinScreenDc = 13;
constexpr uint8_t kPinScreenReset = 14;
constexpr uint8_t kPinScreenBusy = 21;  // low while the screen is working
