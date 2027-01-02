#pragma once
#include <stdint.h>

enum Button : uint8_t { kEdit, kNext, kBack };

void buttonsBegin();
// How many times it was pressed since the last time you asked.
int buttonPresses(Button b);
bool buttonHeld(Button b);
bool anyButtonHeld();
