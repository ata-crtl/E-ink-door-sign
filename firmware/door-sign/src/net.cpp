#include "net.h"

#include <Arduino.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_http_server.h>

#include <memory>
#include <new>

#include "page.h"

static httpd_handle_t server = nullptr;
static DNSServer dns;
static SemaphoreHandle_t mutex = nullptr;
static Api* api = nullptr;
static Net* net = nullptr;

// ---------- the web server ----------

static std::string header(httpd_req_t* r, const char* name) {
  char v[96];
  return httpd_req_get_hdr_value_str(r, name, v, sizeof v) == ESP_OK ? v : "";
}

static esp_err_t answer(httpd_req_t* r, const Reply& a) {
  const char* status = a.status == 200   ? "200 OK"
                       : a.status == 400 ? "400 Bad Request"
                       : a.status == 401 ? "401 Unauthorized"
                       : a.status == 403 ? "403 Forbidden"
                       : a.status == 404 ? "404 Not Found"
                       : a.status == 405 ? "405 Method Not Allowed"
                       : a.status == 409 ? "409 Conflict"
                       : a.status == 413 ? "413 Payload Too Large"
                       : a.status == 429 ? "429 Too Many Requests"
                                         : "500 Internal Server Error";
  httpd_resp_set_status(r, status);
  httpd_resp_set_type(r, a.type.c_str());
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, a.body.data(), a.body.size());
}

// Reads some of the body. 0 or less means that it's all here, or that the phone has gone.
static int receive(httpd_req_t* r, char* to, size_t room) {
  for (int tries = 0; tries < 3; tries++) {
    const int n = httpd_req_recv(r, to, room);
    if (n != HTTPD_SOCK_ERR_TIMEOUT) return n;
  }
  return -1;
}

static esp_err_t refuse(httpd_req_t* r, int status, const char* why) {
  // Take in what the phone is still sending. If this hung up halfway, the phone would never see the reason.
  char scrap[512];
  const uint32_t start = ::millis();
  while (::millis() - start < 30000 && receive(r, scrap, sizeof scrap) > 0) {
  }
  Reply a;
  a.status = status;
  a.body = "{\"error\":" + jsonText(why) + "}";
  answer(r, a);
  return ESP_FAIL;  // closes the connection
}

static esp_err_t onUpdate(httpd_req_t* r, const Request& q) {
  net->lock();
  const bool allowed = api->allowed(q);
  if (allowed) api->touch();
  net->unlock();
  if (!allowed) return refuse(r, 401, "code");
  if (net->batteryMillivolts() > 2500 && net->batteryMillivolts() < 3600) return refuse(r, 409, "Charge the battery before you update.");

  constexpr size_t kPart = 4096;
  std::unique_ptr<char[]> part(new (std::nothrow) char[kPart]);
  if (!part) return refuse(r, 500, "Not enough memory. Try again.");
  size_t left = r->content_len, have = 0;
  // An app file says so 32 bytes in. This stops the whole-chip install file from being used here by mistake.
  while (have < 36 && have < left) {
    const int n = receive(r, part.get() + have, kPart - have);
    if (n <= 0) return ESP_FAIL;
    have += n;
  }
  uint32_t magic = 0;
  if (have >= 36) memcpy(&magic, part.get() + 32, 4);
  if (magic != 0xABCD5432) return refuse(r, 400, "That isn't an update file. Use door-sign-update.bin.");
  if (!Update.begin(left, U_FLASH)) return refuse(r, 400, "That file is too big.");

  while (true) {
    if (Update.write(reinterpret_cast<uint8_t*>(part.get()), have) != have) break;
    left -= have;
    if (!left) break;
    const int n = receive(r, part.get(), left < kPart ? left : kPart);
    if (n <= 0) break;
    have = n;
    api->touch();
  }
  if (left || !Update.end()) {
    Update.abort();
    return refuse(r, 500, "The update didn't arrive whole. The old version is still there.");
  }
  answer(r, Reply());
  net->markUpdated();
  return ESP_OK;
}

static esp_err_t onRequest(httpd_req_t* r) {
  Request q;
  q.method = r->method == HTTP_GET ? "GET" : r->method == HTTP_POST ? "POST" : "OTHER";
  const std::string uri = r->uri;
  const size_t mark = uri.find('?');
  q.path = uri.substr(0, mark);
  if (mark != std::string::npos) q.query = parseForm(uri.substr(mark + 1));

  if (q.path.compare(0, 5, "/api/") != 0) {
    if (q.path != "/" || (net->ownWifi() && q.query.count("k") == 0 && header(r, "Host") != net->address())) {
      if (!net->ownWifi()) return refuse(r, 404, "Not found");
      // Phones test a new Wi-Fi by opening a page of their own. Send them to this one.
      net->lock();
      const std::string to = "http://" + net->address() + "/?k=" + api->code();
      net->unlock();
      httpd_resp_set_status(r, "302 Found");
      httpd_resp_set_hdr(r, "Location", to.c_str());
      httpd_resp_set_hdr(r, "Cache-Control", "no-store");
      return httpd_resp_send(r, nullptr, 0);
    }
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    httpd_resp_set_hdr(r, "Content-Security-Policy", "default-src 'self' 'unsafe-inline' blob: data:; frame-ancestors 'none'");
    return httpd_resp_send(r, reinterpret_cast<const char*>(kPage), sizeof kPage);
  }

  q.code = header(r, "X-Code");
  q.pass = header(r, "X-Pass");
  if (q.path == "/api/update" && q.method == "POST") return onUpdate(r, q);

  // Only the sign's own page gets to send a picture, so check before taking in 48,000 bytes.
  net->lock();
  const bool allowed = api->allowed(q);
  net->unlock();
  const size_t size = r->content_len;
  if (size > (allowed ? kPictureBytes : 1024)) return refuse(r, allowed ? 413 : 401, allowed ? "That's too big." : "code");
  std::unique_ptr<char[]> body(new (std::nothrow) char[size + 1]);
  if (!body) return refuse(r, 500, "Not enough memory. Try again.");
  for (size_t got = 0; got < size;) {
    const int n = receive(r, body.get() + got, size - got);
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  if (header(r, "Content-Type").find("x-www-form-urlencoded") != std::string::npos) q.form = parseForm(std::string(body.get(), size));
  q.body = reinterpret_cast<const uint8_t*>(body.get());
  q.size = size;
  net->lock();
  const Reply a = api->handle(q);
  net->unlock();
  if (!a.sign) return answer(r, a);

  body.reset();
  std::unique_ptr<uint8_t[]> picture(new (std::nothrow) uint8_t[kPictureBytes]);
  if (!picture) return refuse(r, 500, "Not enough memory. Try again.");
  net->lock();
  const bool loaded = api->load(a.sign, picture.get());
  net->unlock();
  if (!loaded) return refuse(r, 404, "That sign is gone.");
  httpd_resp_set_type(r, a.type.c_str());
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, reinterpret_cast<const char*>(picture.get()), kPictureBytes);
}

bool Net::serve(Api& a) {
  api = &a;
  net = this;
  if (!mutex) mutex = xSemaphoreCreateMutex();
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.stack_size = 10240;
  c.max_req_hdr_len = 2048;
  c.uri_match_fn = httpd_uri_match_wildcard;
  c.lru_purge_enable = true;
  c.recv_wait_timeout = 5;
  c.send_wait_timeout = 10;
  if (httpd_start(&server, &c) != ESP_OK) return false;
  httpd_uri_t get = {};
  get.uri = "/*";
  get.method = HTTP_GET;
  get.handler = onRequest;
  httpd_uri_t post = get;
  post.method = HTTP_POST;
  httpd_register_uri_handler(server, &get);
  httpd_register_uri_handler(server, &post);
  if (own_) {
    dns.start(53, "*", WiFi.softAPIP());  // every name leads here
  } else if (MDNS.begin("doorsign")) {
    MDNS.addService("http", "tcp", 80);
  }
  return true;
}

// ---------- Wi-Fi ----------

bool Net::joinHome(const std::string& name, const std::string& password) {
  own_ = false;
  name_ = name, password_ = password;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("doorsign");
  WiFi.begin(name.c_str(), password.empty() ? nullptr : password.c_str());
  WiFi.setTxPower(WIFI_POWER_15dBm);  // plenty indoors, and gentler on a small battery
  const uint32_t start = ::millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (::millis() - start > 12000) {
      Serial.printf("Wi-Fi: couldn't join \"%s\"\n", name.c_str());
      WiFi.disconnect(true);
      return false;
    }
    delay(50);
  }
  Serial.printf("Wi-Fi: on \"%s\" as %s\n", name.c_str(), address().c_str());
  return true;
}

bool Net::startOwn(const std::string& name, const std::string& password) {
  own_ = true;
  name_ = name;
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  const bool ok = WiFi.softAP(name.c_str(), password.c_str());
  WiFi.setTxPower(WIFI_POWER_15dBm);
  Serial.printf("Wi-Fi: my own, \"%s\", %s\n", name.c_str(), ok ? "started" : "failed to start");
  return ok;
}

std::string Net::address() const { return (own_ ? WiFi.softAPIP() : WiFi.localIP()).toString().c_str(); }

void Net::stop() {
  if (own_) dns.stop(); else MDNS.end();
  if (server) httpd_stop(server);
  server = nullptr;
  WiFi.disconnect(true);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
}

std::string Net::nearbyWifi() {
  const int n = WiFi.scanNetworks();
  std::string j = "[";
  std::vector<String> seen;
  for (int i = 0; i < n && seen.size() < 12; i++) {  // strongest first
    const String s = WiFi.SSID(i);
    bool known = s.isEmpty();
    for (const String& k : seen) known = known || k == s;
    if (known) continue;
    if (!seen.empty()) j += ",";
    j += jsonText(s.c_str());
    seen.push_back(s);
  }
  WiFi.scanDelete();
  return j + "]";
}

void Net::tryWifi(const std::string& name, const std::string& password) {
  if (try_ == kAsked || try_ == kTrying) return;
  newName_ = name, newPassword_ = password;
  try_ = kAsked;
}

std::string Net::wifiTry() {
  return try_ == kAsked || try_ == kTrying ? "trying" : try_ == kOk ? "ok" : try_ == kFailed ? "failed" : "";
}

bool Net::loop(Store& store) {
  if (try_ == kAsked) {
    delay(300);  // lets the answer reach the phone first
    if (own_) WiFi.mode(WIFI_AP_STA); else WiFi.disconnect();
    WiFi.begin(newName_.c_str(), newPassword_.empty() ? nullptr : newPassword_.c_str());
    tryStart_ = ::millis();
    try_ = kTrying;
  } else if (try_ == kTrying) {
    // For the first moment the status can still be the old network's.
    const uint32_t waited = ::millis() - tryStart_;
    if (waited > 1000 && WiFi.status() == WL_CONNECTED && newName_ == WiFi.SSID().c_str()) {
      lock();
      const bool saved = store.set({{"ssid", newName_}, {"pass", newPassword_}});
      const bool moved = !own_ && name_ != newName_;
      if (!own_) name_ = newName_, password_ = newPassword_;
      unlock();
      try_ = saved ? kOk : kFailed;
      return moved;
    } else if (waited > 15000) {
      WiFi.disconnect();
      if (!own_) WiFi.begin(name_.c_str(), password_.empty() ? nullptr : password_.c_str());
      try_ = kFailed;
    }
  }
  return false;
}

void Net::lock() { xSemaphoreTake(mutex, portMAX_DELAY); }
void Net::unlock() { xSemaphoreGive(mutex); }
uint32_t Net::millis() { return ::millis(); }
uint32_t Net::random() { return esp_random(); }
