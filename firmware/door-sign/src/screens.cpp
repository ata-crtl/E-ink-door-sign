#include "screens.h"

#include "fonts.h"

void drawLowBatteryBadge(Canvas& c) {
  const int x = kWidth - 62, y = 12;
  c.rect(x - 6, y - 6, 56, 34, false);
  c.frame(x, y, 38, 22, 3);
  c.rect(x + 38, y + 6, 5, 10);
  c.rect(x + 6, y + 6, 5, 10);
}

void drawChargeMe(Canvas& c) {
  c.clear();
  c.frame(300, 120, 184, 100, 8);
  c.rect(484, 150, 16, 40);
  c.rect(316, 136, 18, 68);
  c.textCentred(kTitle, 400, 252, "Battery empty");
  c.textCentred(kBody, 400, 328, "Take the sign off the door and charge it with USB-C.");
  c.textCentred(kBody, 400, 360, "Stay nearby, and unplug it when it's full.");
}

static void step(Canvas& c, int x, int y, const char* n, const char* words) {
  c.rect(x, y, 44, 44);
  c.textCentred(kHead, x + 22, y + 3, n, false);
  c.text(kHead, x + 58, y + 3, words);
}

void drawEditScreen(Canvas& c, const std::string& ssid, const std::string& address, const std::string& code,
                    int minutes) {
  c.clear();
  c.qr(20, 40, 400, "http://" + address + "/?k=" + code);
  c.text(kTitle, 440, 58, "Change me");
  c.text(kBody, 440, 134, "Scan this with your phone.");
  c.rect(440, 178, 330, 3);
  c.text(kBody, 440, 194, "Phone must be on Wi-Fi:");
  c.text(kHead, 440, 222, c.fit(kHead, ssid, 340));
  c.text(kBody, 440, 276, "No camera? Go to:");
  c.text(kHead, 440, 304, c.fit(kHead, address, 340));
  c.text(kBody, 440, 358, "and type this code:");
  c.text(kCode, 440, 386, code);
  c.textCentred(kBody, 400, 446, "Press Edit again to stop. I go to sleep after " + std::to_string(minutes) +
                                     (minutes == 1 ? " quiet minute." : " quiet minutes."));
}

void drawSetupScreen(Canvas& c, const std::string& ssid, const std::string& password, const std::string& address,
                     const std::string& code, const std::string& why) {
  c.clear();
  c.textCentred(kHead, 400, 8, why);
  c.rect(399, 62, 2, 360);
  step(c, 30, 62, "1", "Join my Wi-Fi");
  step(c, 430, 62, "2", "Open my page");
  c.qr(70, 108, 260, "WIFI:T:WPA;S:" + ssid + ";P:" + password + ";;");
  c.qr(470, 108, 260, "http://" + address + "/?k=" + code);
  c.textCentred(kBody, 200, 368, "Wi-Fi: " + ssid);
  c.textCentred(kBody, 200, 396, "Password: " + password);
  c.textCentred(kBody, 600, 368, address);
  c.textCentred(kBody, 600, 396, "Code: " + code);
  c.textCentred(kBody, 400, 440, "If your phone says there's no internet, stay connected.");
}

void drawMessage(Canvas& c, const std::string& title, const std::string& line1, const std::string& line2) {
  c.clear();
  c.textCentred(kTitle, 400, 160, title);
  c.textCentred(kBody, 400, 240, line1);
  c.textCentred(kBody, 400, 274, line2);
}

void drawSelfTest(Canvas& c, const std::string& version, int millivolts, int signs) {
  c.clear();
  c.frame(0, 0, kWidth, kHeight, 2);  // all four edges should show
  c.rect(10, 10, 60, 60);             // one big square, top left
  c.text(kBody, 82, 24, "This square belongs in the top left corner");
  for (int i = 0; i < 6; i++) {       // stripes from fine to coarse
    const int w = i + 1;
    for (int x = 0; x < 110; x++)
      for (int y = 0; y < 60; y++)
        if ((x / w) % 2 == 0) c.dot(20 + i * 128 + x, 90 + y);
    for (int x = 0; x < 110; x++)
      for (int y = 0; y < 60; y++)
        if ((y / w) % 2 == 0) c.dot(20 + i * 128 + x, 160 + y);
  }
  c.text(kTitle, 20, 240, "Self-test");
  c.text(kBody, 20, 312, "Firmware " + version + "     Saved signs: " + std::to_string(signs));
  c.text(kBody, 20, 344, "Battery: " + std::to_string(millivolts) + " mV  (check it with a multimeter)");
  c.text(kBody, 20, 388, "Press Edit, Next and Back. Each one is named on the computer's");
  c.text(kBody, 20, 416, "serial monitor. I go back to normal after 60 seconds.");
  c.rect(530, 250, 250, 60);
  c.textCentred(kHead, 655, 262, "White on black", false);
}
