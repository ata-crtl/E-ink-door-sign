// E-ink door sign
//
// It sleeps nearly all the time. A button, or once a day a timer, wakes it. It does one job and sleeps again.
//   Next / Back                     show the next or previous saved sign
//   Edit                            turn on Wi-Fi and show a code to scan, so a phone can change the sign
//   Hold Edit for 5 seconds         the same, but on the sign's own Wi-Fi
//   Hold Next + Back for 10 seconds forget the Wi-Fi and PIN
//   Hold Next while switching on    self-test

#include <Arduino.h>
#include <LittleFS.h>
#include <esp_ota_ops.h>
#include <esp_sleep.h>

#include "api.h"
#include "buttons.h"
#include "canvas.h"
#include "net.h"
#include "pins.h"
#include "screen.h"
#include "screens.h"
#include "store.h"

// A new version is on trial until the sign has come up and run. If it crashes first, the old one returns.
extern "C" bool verifyRollbackLater() { return true; }

constexpr uint64_t kDay = 24ULL * 60 * 60 * 1000000;  // the screen's maker suggests a refresh every 24 hours
constexpr int kNoBattery = 2500;  // below this nothing is plugged in, and the sign is running from USB
constexpr int kEmpty = 3400;      // millivolts
constexpr int kTooLowForWifi = 3500;
constexpr int kRecovered = 3600;
constexpr int kLow = 3620;        // about 10%

// Kept while asleep, lost when switched off.
RTC_DATA_ATTR static int shownSign = 0;  // what the screen shows now. 0 is something else
RTC_DATA_ATTR static bool shownLow = false;
RTC_DATA_ATTR static bool shownEmpty = false;

static uint8_t picture[kPictureBytes];
static Store store;
static Net net;
static Api api(store, net);
static bool online = false;
#ifdef SIM
Api& simApi() { return api; }  // only for the tests in the chip simulator
#endif

static int batteryMillivolts() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(kPinBattery);
  return static_cast<int>(sum * 2 / 16);
}

static bool empty(int mv) { return mv > kNoBattery && mv < (shownEmpty ? kRecovered : kEmpty); }

static bool putOnScreen() {
  if (online) net.lock();
  const bool upsideDown = store.getInt("flip", 0, 0, 1) == 1;
  if (online) net.unlock();
  net.setScreenBusy(true);
  const bool ok = screenShow(picture, upsideDown);
  net.setScreenBusy(false);
  return ok;
}

static void showSign(int id) {
  if (online) net.lock();
  const bool loaded = store.load(id, picture);
  if (online) net.unlock();
  Canvas c(picture);
  if (!loaded) drawMessage(c, "No saved signs", "Press Edit to make one.", "");
  const int mv = batteryMillivolts();
  const bool low = mv > kNoBattery && mv < (shownLow ? kLow + 80 : kLow);
  if (low) drawLowBatteryBadge(c);
  Serial.printf("Showing sign %d, battery %d mV\n", id, mv);
  const bool ok = putOnScreen();
  shownSign = ok && loaded ? id : 0;
  shownLow = low;
  shownEmpty = false;
}

static void showChargeMe() {
  Canvas c(picture);
  drawChargeMe(c);
  putOnScreen();
  shownSign = 0;
  shownEmpty = true;
}

[[noreturn]] static void sleepNow() {
  esp_ota_mark_app_valid_cancel_rollback();  // it got this far, so a new version works. Otherwise the old one returns
  // A button that's still down would wake it straight away.
  const uint32_t start = millis();
  while (anyButtonHeld() && millis() - start < 10000) delay(20);
  delay(50);
  uint64_t wake = 0;
  if (!buttonHeld(kEdit)) wake |= 1ULL << kPinEdit;
  if (!buttonHeld(kNext)) wake |= 1ULL << kPinNext;
  if (!buttonHeld(kBack)) wake |= 1ULL << kPinBack;
  const bool stuck = wake != ((1ULL << kPinEdit) | (1ULL << kPinNext) | (1ULL << kPinBack));
  if (stuck) Serial.println("A button is stuck down, so I'm ignoring it for an hour.");
  if (wake) esp_sleep_enable_ext1_wakeup_io(wake, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_sleep_enable_timer_wakeup(stuck ? kDay / 24 : kDay);
  Serial.println("Asleep");
  Serial.flush();
  screenHoldPins();
  esp_deep_sleep_start();
}

// Next is +1 and Back is -1. Quick presses add up, so three presses skip three signs with one redraw.
static int collectSteps(int steps) {
  const uint32_t start = millis();
  uint32_t last = start;
  while (millis() - last < 600 && millis() - start < 5000) {  // a stuck button can't keep it here
    const int more = buttonPresses(kNext) - buttonPresses(kBack);
    if (more || buttonHeld(kNext) || buttonHeld(kBack)) last = millis();
    steps += more;
    delay(10);
  }
  return steps;
}

static void flipThrough(int steps) {
  steps = collectSteps(steps);
  while (steps) {
    const int to = store.neighbour(store.current(), steps);
    store.setCurrent(to);
    if (to != shownSign) showSign(to);
    steps = buttonPresses(kNext) - buttonPresses(kBack);  // pressed while it was drawing
    if (steps) steps = collectSteps(steps);
  }
}

static std::string ownName() {
  char s[24];
  snprintf(s, sizeof s, "Door sign %04X", static_cast<unsigned>((ESP.getEfuseMac() >> 32) & 0xFFFF));
  return s;
}

static std::string ownPassword() {
  std::string p = store.get("ownpass");
  if (p.size() != 8) {
    p.clear();
    for (int i = 0; i < 8; i++) p += static_cast<char>('0' + esp_random() % 10);
    store.set({{"ownpass", p}});
  }
  return p;
}

static void showHowToConnect(const std::string& why) {
  Canvas c(picture);
  net.lock();
  if (net.ownWifi()) drawSetupScreen(c, net.wifiName(), ownPassword(), net.address(), api.code(), why);
  else drawEditScreen(c, net.wifiName(), net.address(), api.code(), store.getInt("awake", 3, 1, 10));
  net.unlock();
  putOnScreen();
  shownSign = 0;
}

// Turns on Wi-Fi and lets a phone change things, until it's done, nobody has used it for a while, or Edit is pressed.
static void session(bool own) {
  setCpuFrequencyMhz(160);
  std::string why = "Let's get me online";
  const std::string home = store.get("ssid");
  if (!own && !home.empty() && !net.joinHome(home, store.get("pass"))) {
    why = "I couldn't reach your home Wi-Fi";
    own = true;
  } else if (home.empty()) {
    own = true;
  } else if (own) {
    why = "On my own Wi-Fi";
  }
  if (own && !net.startOwn(ownName(), ownPassword())) return;
  net.setBattery(batteryMillivolts());
  api.startSession();
  if (!net.serve(api)) {
    net.stop();
    return;
  }
  online = true;
  esp_ota_mark_app_valid_cancel_rollback();
  buttonPresses(kEdit), buttonPresses(kNext), buttonPresses(kBack);
  showHowToConnect(why);
  Serial.printf("Open http://%s/?k=%s\n", net.address().c_str(), api.code().c_str());

  uint32_t lastBattery = millis();
  while (true) {
    if (net.loop(store)) showHowToConnect("");  // moved to another Wi-Fi, so there's a new address
    net.lock();
    const int show = api.takeShow();
    const bool over = api.sessionOver();
    net.unlock();
    if (show) showSign(show);
    if (net.updated()) {
      Serial.println("Updated. Restarting.");
      delay(1500);  // lets the answer reach the phone
      net.stop();
      ESP.restart();
    }
    if (millis() - lastBattery > 5000) {
      lastBattery = millis();
      net.setBattery(batteryMillivolts());
    }
    const int steps = buttonPresses(kNext) - buttonPresses(kBack);
    if (steps) {
      net.lock();
      api.touch();
      const int to = store.neighbour(store.current(), steps);
      store.setCurrent(to);
      net.unlock();
      showSign(to);
    }
    if (over || buttonPresses(kEdit) || (net.batteryMillivolts() > kNoBattery && net.batteryMillivolts() < kEmpty)) break;
    delay(20);
  }
  net.stop();
  online = false;
  setCpuFrequencyMhz(80);
  if (shownSign != store.current()) showSign(store.current());
}

static void selfTest() {
  Serial.println("Self-test");
  Canvas c(picture);
  drawSelfTest(c, kVersion, batteryMillivolts(), static_cast<int>(store.signs().size()));
  Serial.println(putOnScreen() ? "Screen: OK" : "Screen: FAILED");
  const uint32_t start = millis();
  uint32_t told = 0;
  while (millis() - start < 60000) {
    if (buttonPresses(kEdit)) Serial.println("Edit pressed");
    if (buttonPresses(kNext)) Serial.println("Next pressed");
    if (buttonPresses(kBack)) Serial.println("Back pressed");
    if (millis() - told > 5000) {
      told = millis();
      Serial.printf("Battery %d mV\n", batteryMillivolts());
    }
    delay(20);
  }
}

static void forgetEverything() {
  store.forget();
  Canvas c(picture);
  drawMessage(c, "All forgotten", "The Wi-Fi and PIN are gone. Your saved signs are still here.", "Press Edit to set me up again.");
  putOnScreen();
  shownSign = 0;
}

// What a press turned into, once the button is let go or has been held long enough.
static void onButton(Button first) {
  const uint32_t start = millis();
  if (first == kEdit) {
    while (buttonHeld(kEdit) && millis() - start < 5000) delay(10);
    const bool held = buttonHeld(kEdit);
    if (batteryMillivolts() > kNoBattery && batteryMillivolts() < kTooLowForWifi) return showChargeMe();
    return session(held);
  }
  uint32_t both = 0;
  while (buttonHeld(kNext) || buttonHeld(kBack)) {
    if (buttonHeld(kNext) && buttonHeld(kBack)) {
      if (!both) both = millis();
      if (millis() - both > 10000) return forgetEverything();
    } else {
      if (both) return;  // let go too soon
      if (millis() - start > 3000) break;
    }
    delay(10);
  }
  buttonPresses(first);  // the press that woke it may or may not have been counted. Count it once
  const int others = first == kNext ? -buttonPresses(kBack) : buttonPresses(kNext);
  flipThrough((first == kNext ? 1 : -1) + others);
}

void setup() {
  screenReleasePins();
  setCpuFrequencyMhz(80);
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(20);  // don't wait long for a computer that isn't there
#endif
  buttonsBegin();
  analogSetPinAttenuation(kPinBattery, ADC_11db);

  const uint32_t causes = esp_sleep_get_wakeup_causes();
  const uint64_t pins = causes & BIT(ESP_SLEEP_WAKEUP_EXT1) ? esp_sleep_get_ext1_wakeup_status() : 0;
  const bool timer = causes & BIT(ESP_SLEEP_WAKEUP_TIMER);
  const bool poweredOn = !pins && !timer;
  Serial.printf("\nDoor sign %s\n", kVersion);

  if (!LittleFS.begin(true, "/signs", 5, "signs") || !store.begin("/signs")) {
    Serial.println("The saved signs can't be read.");
    Canvas c(picture);
    drawMessage(c, "Something's wrong", "I can't read my memory.", "Switch me off and on. If that doesn't help, install me again.");
    putOnScreen();
    sleepNow();
  }

  const int mv = batteryMillivolts();
  if (empty(mv)) {
    Serial.printf("Battery empty: %d mV\n", mv);
    if (!shownEmpty) showChargeMe();
    sleepNow();
  }

  esp_ota_img_states_t state = ESP_OTA_IMG_VALID;
  esp_ota_get_state_partition(esp_ota_get_running_partition(), &state);

  if (pins & (1ULL << kPinEdit)) onButton(kEdit);
  else if (pins & (1ULL << kPinNext)) onButton(kNext);
  else if (pins & (1ULL << kPinBack)) onButton(kBack);
  else if (poweredOn && buttonHeld(kNext)) selfTest(), showSign(store.current());
  else if (poweredOn && (state == ESP_OTA_IMG_PENDING_VERIFY || store.get("ssid").empty())) session(false);
  else showSign(store.current());  // switched on, or the daily refresh

  sleepNow();
}

void loop() {}
