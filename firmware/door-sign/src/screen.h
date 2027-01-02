// The Waveshare 7.5 inch V2 screen, black and white, 800 x 480.
#pragma once
#include <stdint.h>

// Shows a picture (48,000 bytes, 1 is black) and puts the screen back to sleep. Takes about 4 to 5 seconds.
// False if the screen doesn't answer.
bool screenShow(const uint8_t* picture, bool upsideDown);
// Leaves the screen's wires steady for sleep, and takes them back after it.
void screenHoldPins();
void screenReleasePins();
