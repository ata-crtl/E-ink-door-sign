#pragma once
#include <Arduino.h>
#include <Network.h>
#include <string>
enum { WL_CONNECTED = 3 }; enum { WIFI_OFF, WIFI_STA, WIFI_AP, WIFI_AP_STA }; enum { WIFI_POWER_15dBm = 60 };
struct FakeWiFi { String s; uint32_t t = 0; bool good = false;
 void persistent(bool) {} void mode(int) { Network.begin(); } void setHostname(const char*) {} void setTxPower(int) {}
 void begin(const char* n, const char* p) { s = n; t = millis(); good = p && !strcmp(p, "rightpass"); }
 int status() { return good && millis() - t > 400 ? WL_CONNECTED : 0; } void disconnect(bool = false) {} bool softAP(const char*, const char*) { return true; } void softAPdisconnect(bool) {}
 IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); } IPAddress localIP() { return IPAddress(192, 168, 1, 77); }
 int scanNetworks() { return 3; } String SSID() { return s; } String SSID(int i) { return i == 0 ? "Home" : i == 1 ? "Home" : "Caf\"e"; } void scanDelete() {} };
extern FakeWiFi WiFi;
