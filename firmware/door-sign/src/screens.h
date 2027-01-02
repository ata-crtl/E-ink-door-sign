// The pictures the sign draws by itself: how to connect, low battery and the self-test.
#pragma once
#include <string>

#include "canvas.h"

// A little battery in the corner of the sign that's on show.
void drawLowBatteryBadge(Canvas& c);
void drawChargeMe(Canvas& c);
// On the home Wi-Fi: scan one code to open the page.
void drawEditScreen(Canvas& c, const std::string& ssid, const std::string& address, const std::string& code, int minutes);
// On the sign's own Wi-Fi: join with one code, open the page with the other.
void drawSetupScreen(Canvas& c, const std::string& ssid, const std::string& password, const std::string& address,
                     const std::string& code, const std::string& why);
void drawMessage(Canvas& c, const std::string& title, const std::string& line1, const std::string& line2);
void drawSelfTest(Canvas& c, const std::string& version, int millivolts, int signs);
