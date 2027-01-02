// Stands in for the parts that a chip simulator doesn't have: radio, screen, buttons, battery and deep sleep.
#pragma once
#ifdef __cplusplus
#include <Arduino.h>
#include <esp_sleep.h>
int simRead(uint8_t pin); uint32_t simMillivolts(uint8_t pin); void simAttach(uint8_t pin, void (*f)(), int mode);
uint32_t simCauses(); uint64_t simPins(); [[noreturn]] void simSleep(); void simWake(uint64_t mask); void simTimer(uint64_t us);
#define digitalRead simRead
#define analogReadMilliVolts simMillivolts
#define attachInterrupt(p, f, m) simAttach(p, f, m)
#undef digitalPinToInterrupt
#define digitalPinToInterrupt(p) (p)
#define esp_sleep_get_wakeup_causes simCauses
#define esp_sleep_get_ext1_wakeup_status simPins
#define esp_deep_sleep_start simSleep
#define esp_sleep_enable_ext1_wakeup_io(m, l) simWake(m)
#define esp_sleep_enable_timer_wakeup simTimer
#endif
