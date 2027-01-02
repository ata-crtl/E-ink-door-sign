// What the phone page can ask the sign to do. Knows nothing about Wi-Fi or the screen,
// so the same code also runs in the tests on a computer.
#pragma once
#include <map>
#include <string>

#include "store.h"

struct Request {
  std::string method, path;
  std::map<std::string, std::string> query, form;
  std::string code, pass;  // the X-Code and X-Pass headers
  const uint8_t* body = nullptr;
  size_t size = 0;
};

struct Reply {
  int status = 200;
  std::string type = "application/json";
  std::string body = "{\"ok\":true}";
  int sign = 0;  // when set, the answer is this saved sign's picture instead
};

// What the hardware side tells this code, and what it's asked to do.
struct Hardware {
  virtual ~Hardware() = default;
  virtual uint32_t millis() = 0;
  virtual uint32_t random() = 0;
  virtual int batteryMillivolts() = 0;
  virtual bool screenBusy() = 0;
  virtual std::string wifiName() = 0;        // the network it's on, or its own
  virtual bool ownWifi() = 0;                // true when the phone is on the sign's own Wi-Fi
  virtual std::string nearbyWifi() = 0;      // a JSON list of names
  virtual void tryWifi(const std::string& name, const std::string& password) = 0;
  virtual std::string wifiTry() = 0;         // "", "trying", "ok" or "failed"
};

class Api {
 public:
  Api(Store& store, Hardware& hardware) : store_(store), hw_(hardware) {}

  void startSession();
  const std::string& code() const { return code_; }
  bool sessionOver();
  void touch() { lastUse_ = hw_.millis(); }

  Reply handle(const Request& r);
  // Whether this request may do anything beyond asking for the code or PIN.
  bool allowed(const Request& r) const;
  bool load(int id, uint8_t* picture) const { return store_.load(id, picture); }

  // For the main loop: the sign it should put on the screen now, or 0 for none.
  int takeShow() { const int id = show_; show_ = 0; return id; }
  bool showWaiting() const { return show_ != 0; }

 private:
  Reply state();
  Reply login(const Request& r);
  Reply settings(const Request& r);

  Store& store_;
  Hardware& hw_;
  std::string code_, pass_;
  int wrongPins_ = 0;
  int show_ = 0;
  bool done_ = false;
  uint32_t lastUse_ = 0, started_ = 0;
};

int batteryPercent(int millivolts);
std::string urlDecode(const std::string& s);
std::map<std::string, std::string> parseForm(const std::string& s);
std::string jsonText(const std::string& s);

constexpr const char* kVersion = "1.0";
