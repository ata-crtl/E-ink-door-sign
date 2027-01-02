// Wi-Fi and the small web server that the phone talks to.
#pragma once
#include <stdint.h>

#include <string>

#include "api.h"

class Net : public Hardware {
 public:
  // Joins the home Wi-Fi. False if it can't within about 12 seconds.
  bool joinHome(const std::string& name, const std::string& password);
  // Starts the sign's own Wi-Fi.
  bool startOwn(const std::string& name, const std::string& password);
  bool serve(Api& api);
  void stop();
  // Call often. True when it has just moved to a different home Wi-Fi, so the address has changed.
  bool loop(Store& store);
  std::string address() const;
  bool updated() const { return updated_; }

  void setBattery(int millivolts) { battery_ = millivolts; }
  void setScreenBusy(bool busy) { busy_ = busy; }

  // Keeps the phone's requests and the main loop from changing the saved signs at the same time.
  void lock();
  void unlock();

  uint32_t millis() override;
  uint32_t random() override;
  int batteryMillivolts() override { return battery_; }
  bool screenBusy() override { return busy_; }
  std::string wifiName() override { return name_; }
  bool ownWifi() override { return own_; }
  std::string nearbyWifi() override;
  void tryWifi(const std::string& name, const std::string& password) override;
  std::string wifiTry() override;

  void markUpdated() { updated_ = true; }

 private:
  enum Try { kNone, kAsked, kTrying, kOk, kFailed };
  std::string name_, password_, newName_, newPassword_;
  bool own_ = false;
  volatile bool updated_ = false;
  volatile bool busy_ = false;
  volatile int battery_ = 0;
  volatile Try try_ = kNone;
  uint32_t tryStart_ = 0;
};
