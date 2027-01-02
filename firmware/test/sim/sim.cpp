#include <Network.h>
#include <FS.h>
#include <WiFi.h>
#include <SPI.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <esp_rom_crc.h>
#include <lwip/sockets.h>
#include "sim.h"
#include "pins.h"
FakeWiFi WiFi; FakeSPI SPI; FakeMdns MDNS;
static const uint32_t born = millis(); static uint32_t since() { return millis() - born; }  // the simulator's clock runs on through a restart
static int stepNow = -1; static bool clientUp = false; static std::string code, pass; static uint64_t wakeMask = 0; static uint64_t timerUs = 0;
static int step() { if (stepNow < 0) { Preferences p; p.begin("sim"); stepNow = p.getInt("step", 0); p.end(); Serial.printf("### STEP %d\n", stepNow); } return stepNow; }
static void next() { Preferences p; p.begin("sim"); p.putInt("step", step() + 1); p.end(); }
#define T(c) Serial.printf("%s %s\n", (c) ? "PASS" : "FAIL", #c)
// ---- buttons ----
static void (*isr[8])(); void simAttach(uint8_t p, void (*f)(), int) { isr[p] = f; }
struct Press { int step; uint8_t pin; uint32_t from, to; };
static const Press presses[] = {{2, kPinNext, 0, 300}, {3, kPinNext, 0, 250}, {3, kPinNext, 900, 1000}, {3, kPinNext, 1300, 1400}, {4, kPinBack, 0, 200}, {7, kPinEdit, 0, 300}, {8, kPinNext, 0, 11500}, {8, kPinBack, 200, 11500}, {9, kPinEdit, 0, 6000}, {12, kPinNext, 0, 900000}, {13, kPinNext, 0, 4000}};
int simRead(uint8_t pin) { if (pin == kPinScreenBusy) return HIGH; for (auto& p : presses) if (p.step == step() && p.pin == pin && since() >= p.from && since() < p.to) return LOW; return HIGH; }
static void buttonTask(void*) { bool was[sizeof presses / sizeof *presses] = {}; while (true) { int i = 0; for (auto& p : presses) { bool on = p.step == step() && p.from && since() >= p.from && since() < p.to; if (on && !was[i] && isr[p.pin]) isr[p.pin](); was[i++] = on; } delay(5); } }
uint32_t simMillivolts(uint8_t) { const int s = step(); return (s == 5 ? 3350 : s == 6 ? 3550 : s == 7 ? 3480 : 3900) / 2; }
// ---- sleep ----
uint32_t simCauses() { xTaskCreate(buttonTask, "b", 3072, nullptr, 2, nullptr);
#ifdef CRASH  // a broken update: the old version should come back
  if (esp_ota_get_running_partition()->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1) { Serial.println("new version crashes"); abort(); }
#endif
  const int s = step(); if (simPins()) return BIT(ESP_SLEEP_WAKEUP_EXT1); return s == 5 || s == 6 ? BIT(ESP_SLEEP_WAKEUP_TIMER) : 0; }
uint64_t simPins() { switch (step()) { case 2: case 3: case 8: case 12: return 1ULL << kPinNext; case 4: return 1ULL << kPinBack; case 1: case 7: case 9: case 10: return 1ULL << kPinEdit; } return 0; }
void simWake(uint64_t m) { wakeMask = m; } void simTimer(uint64_t u) { timerUs = u; }
void simSleep() { esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED; esp_ota_get_state_partition(esp_ota_get_running_partition(), &st); Serial.printf("SLEEP buttons=%llx minutes=%llu after %lu ms, heap low %lu, app state %x on %s\n", wakeMask, timerUs / 60000000, since(), ESP.getMinFreeHeap(), (unsigned)st, esp_ota_get_running_partition()->label); next(); Serial.flush(); delay(50); if (step() >= 13) { Serial.println("### END"); while (true) delay(1000); } ESP.restart(); while (true) {} }
// ---- screen ----
static std::string cmds; static uint32_t crc10 = 0, crc13 = 0; static size_t n10 = 0, n13 = 0; static uint8_t cur = 0; static uint32_t black = 0;
void FakeSPI::begin(int sck, int miso, int mosi, int) { cmds.clear(); crc10 = crc13 = n10 = n13 = black = 0; T(sck == 12 && mosi == 11 && miso == -1); }
void FakeSPI::transfer(uint8_t b) { char t[8]; const bool data = gpio_get_level(GPIO_NUM_13); (void)data; snprintf(t, sizeof t, "%02X ", b); cmds += t; cur = b; }
void FakeSPI::writeBytes(const uint8_t* p, size_t n) { for (size_t i = 0; i < n; i++) { const uint8_t v = cur == 0x10 ? ~p[i] : p[i]; if (cur == 0x10) crc10 = esp_rom_crc32_le(crc10, &v, 1), n10++; else crc13 = esp_rom_crc32_le(crc13, &v, 1), n13++, black += __builtin_popcount(p[i]); } }
static void client(void*);
void FakeSPI::end() { Serial.printf("SCREEN %s picture %08lx black %lu\n", cmds.c_str(), crc13, black); T(n10 == 48000 && n13 == 48000 && crc10 == crc13); if (!clientUp && (step() == 0 || step() == 1 || step() == 9 || step() == 10 || step() == 11)) { clientUp = true; xTaskCreate(client, "c", 8192, nullptr, 1, nullptr); } }
// ---- a phone, talking to the real web server inside the chip ----
#include "api.h"
static int talk(const std::string& req, std::string& body, const char* extra = nullptr, size_t extraSize = 0, std::string* head = nullptr) {
  int s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(80); a.sin_addr.s_addr = inet_addr("127.0.0.1"); timeval tv = {20, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  if (connect(s, (sockaddr*)&a, sizeof a)) { close(s); return -1; }
  send(s, req.data(), req.size(), 0); for (size_t o = 0; o < extraSize;) { int k = send(s, extra + o, std::min<size_t>(1400, extraSize - o), 0); if (k <= 0) break; o += k; }
  std::string r; body.clear(); body.shrink_to_fit(); r.reserve(2048); char b[512]; int n; size_t want = std::string::npos; while ((n = recv(s, b, sizeof b, 0)) > 0) { r.append(b, n); const size_t h = r.find("\r\n\r\n"); if (h != std::string::npos && want == std::string::npos) { const size_t c = r.find("Content-Length: "); want = h + 4 + (c < h ? atoi(r.c_str() + c + 16) : 0); r.reserve(want); } if (r.size() >= want) break; } close(s);
  const size_t h = r.find("\r\n\r\n"); if (h == std::string::npos) return -2; if (head) *head = r.substr(0, h); const int st = atoi(r.c_str() + 9); r.erase(0, h + 4); body = std::move(r); return st; }
static std::string rq(const char* m, const std::string& p, size_t len = 0, const char* type = "application/x-www-form-urlencoded;charset=UTF-8", const char* host = "192.168.4.1") { std::string r = std::string(m) + " " + p + " HTTP/1.1\r\nHost: " + host + "\r\nX-Code: " + code + "\r\nX-Pass: " + pass + "\r\nUser-Agent: " + std::string(700, 'u') + "\r\nAccept: " + std::string(500, 'a') + "\r\n"; if (!strcmp(m, "POST")) r += "Content-Type: " + std::string(type) + "\r\nContent-Length: " + std::to_string(len) + "\r\n"; return r + "\r\n"; }
static int post(const char* p, const std::string& f, std::string& b) { return talk(rq("POST", p, f.size()) + f, b); }
extern Api& simApi();
static void client(void*) {
  delay(200); code = ""; std::string b, h; const int s = step(); Api& api = simApi();
  T(talk(rq("GET", "/api/state"), b) == 401); code = api.code();
  if (s == 0) {
    T(talk(rq("GET", "/generate_204", 0, "", "connectivitycheck.gstatic.com"), b, 0, 0, &h) == 302); T(h.find("Location: http://192.168.4.1/?k=" + code) != std::string::npos);
    T(talk(rq("GET", "/", 0, "", "captive.apple.com"), b) == 302); T(talk(rq("GET", "/"), b, 0, 0, &h) == 200); T(b.size() > 10000 && b[0] == 0x1f && h.find("gzip") != std::string::npos); T(talk(rq("GET", "/?k=" + code, 0, "", "x"), b) == 200);
    T(talk(rq("GET", "/api/state"), b) == 200); Serial.println(b.c_str()); T(b.find("\"own\":true") != std::string::npos); T(talk(rq("GET", "/api/sign?id=3"), b) == 200 && b.size() == 48000);
    std::string pic(48000, '\x0F'); T(talk(rq("POST", "/api/sign?show=1&name=My%20sign", 48000, "application/octet-stream"), b, pic.data(), pic.size()) == 200); T(b == "{\"id\":5}"); delay(1500);
    T(talk(rq("GET", "/api/sign?id=5"), b) == 200 && b == pic); T(talk(rq("POST", "/api/sign", 48001, "application/octet-stream"), b, (pic + "x").data(), 48001) == 413);
    const std::string keep = code; code = "WRONG1"; T(talk(rq("POST", "/api/sign", 48000, "application/octet-stream"), b, pic.data(), 48000) == 401); T(talk(rq("POST", "/api/update", 48000, "application/octet-stream"), b, pic.data(), 48000) == 401); code = keep;
    T(talk(rq("POST", "/api/update", 48000, "application/octet-stream"), b, pic.data(), 48000) == 400); T(talk(rq("GET", "/api/wifi"), b) == 200 && b == "[\"Home\",\"Caf\\\"e\"]");
    T(post("/api/wifi", "name=Home&password=wrongpass", b) == 200); for (int i = 0; i < 40; i++) { delay(500); talk(rq("GET", "/api/state"), b); if (b.find("trying") == std::string::npos) break; } T(b.find("\"try\":\"failed\"") != std::string::npos);
    T(post("/api/wifi", "name=Home&password=rightpass", b) == 200); for (int i = 0; i < 40; i++) { delay(500); talk(rq("GET", "/api/state"), b); if (b.find("trying") == std::string::npos) break; } T(b.find("\"try\":\"ok\"") != std::string::npos); T(b.find("\"saved\":\"Home\"") != std::string::npos);
    T(post("/api/settings", "pin=2468", b) == 200); pass = ""; T(talk(rq("GET", "/api/state"), b) == 401); T(post("/api/login", "pin=2468", b) == 200); pass = b.substr(9, 20); T(post("/api/done", "", b) == 200);
  } else if (s == 1 || s == 11) { // on the home Wi-Fi, with a PIN
    T(post("/api/login", "pin=2468", b) == 200); pass = b.substr(9, 20); T(talk(rq("GET", "/api/state"), b) == 200); T(b.find("\"own\":false") != std::string::npos); T(talk(rq("GET", "/nothing"), b) == 404); T(post("/api/settings", "pin=", b) == 200); T(post("/api/done", "", b) == 200);
  } else if (s == 9) { T(talk(rq("GET", "/api/state"), b) == 200); T(b.find("\"own\":true") != std::string::npos); T(b.find("\"pin\":false") != std::string::npos); T(post("/api/wifi", "name=Home&password=rightpass", b) == 200); delay(3000); T(post("/api/done", "", b) == 200);
  } else if (s == 10) { // update with a copy of the running firmware
    const esp_partition_t* me = esp_ota_get_running_partition(); esp_partition_pos_t pos = {me->address, me->size}; (void)pos; uint32_t size = 0; esp_partition_read(esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, nullptr), 0, &size, 4); Serial.printf("update %lu\n", size); int k = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(80); a.sin_addr.s_addr = inet_addr("127.0.0.1"); connect(k, (sockaddr*)&a, sizeof a); const std::string q = rq("POST", "/api/update", size, "application/octet-stream"); send(k, q.data(), q.size(), 0); static uint8_t part[1024]; for (size_t o = 0; o < size; o += 1024) { const size_t n = std::min<size_t>(1024, size - o); esp_partition_read(me, o, part, n); size_t d = 0; while (d < n) { int w = send(k, part + d, n - d, 0); if (w <= 0) break; d += w; } } char r[64] = {}; recv(k, r, 63, 0); T(!strncmp(r, "HTTP/1.1 200", 12)); close(k); next();
  }
  vTaskDelete(nullptr); }
extern "C" void __wrap_adc_calc_hw_calibration_code(int, int) {}  // waits for hardware that the simulator lacks
extern "C" { void __wrap_rtc_clk_bbpll_add_consumer() {} void __wrap_rtc_clk_bbpll_remove_consumer() {} bool __wrap_setCpuFrequencyMhz(uint32_t) { return true; } }
