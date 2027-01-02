#include "api.h"

#include <stdlib.h>

namespace {
constexpr uint32_t kLongestSession = 20 * 60 * 1000;
constexpr int kPinTries = 5;

Reply fail(int status, const std::string& why) {
  Reply r;
  r.status = status;
  r.body = "{\"error\":" + jsonText(why) + "}";
  return r;
}

int number(const std::map<std::string, std::string>& m, const char* key) {
  const auto it = m.find(key);
  return it == m.end() ? 0 : atoi(it->second.c_str());
}

std::string text(const std::map<std::string, std::string>& m, const char* key) {
  const auto it = m.find(key);
  return it == m.end() ? "" : it->second;
}

// Takes the same time whether the first letter is wrong or the last.
bool same(const std::string& a, const std::string& b) {
  if (a.empty() || a.size() != b.size()) return false;
  unsigned char d = 0;
  for (size_t i = 0; i < a.size(); i++) d |= a[i] ^ b[i];
  return d == 0;
}

bool digits(const std::string& s) {
  for (char c : s)
    if (c < '0' || c > '9') return false;
  return true;
}
}  // namespace

std::string urlDecode(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '+') o += ' ';
    else if (s[i] == '%' && i + 2 < s.size() && isxdigit(static_cast<unsigned char>(s[i + 1])) &&
             isxdigit(static_cast<unsigned char>(s[i + 2]))) {
      o += static_cast<char>(strtol(s.substr(i + 1, 2).c_str(), nullptr, 16));
      i += 2;
    } else o += s[i];
  }
  return o;
}

std::map<std::string, std::string> parseForm(const std::string& s) {
  std::map<std::string, std::string> m;
  size_t at = 0;
  while (at < s.size()) {
    size_t end = s.find('&', at);
    if (end == std::string::npos) end = s.size();
    const std::string part = s.substr(at, end - at);
    const size_t eq = part.find('=');
    if (eq != std::string::npos) m[urlDecode(part.substr(0, eq))] = urlDecode(part.substr(eq + 1));
    at = end + 1;
  }
  return m;
}

std::string jsonText(const std::string& s) {
  std::string o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') o += '\\', o += c;
    else if (static_cast<unsigned char>(c) < 32) o += ' ';
    else o += c;
  }
  return o + "\"";
}

// A resting lithium battery's voltage against how full it is. Rough, as voltage also dips with cold and use.
int batteryPercent(int mv) {
  static const int table[][2] = {{4150, 100}, {4050, 90}, {3970, 80}, {3900, 70}, {3840, 60}, {3800, 50},
                                 {3770, 40},  {3740, 30}, {3700, 20}, {3620, 10}, {3500, 3},  {3400, 0}};
  if (mv >= table[0][0]) return 100;
  for (size_t i = 1; i < sizeof table / sizeof *table; i++)
    if (mv >= table[i][0])
      return table[i][1] + (mv - table[i][0]) * (table[i - 1][1] - table[i][1]) / (table[i - 1][0] - table[i][0]);
  return 0;
}

void Api::startSession() {
  static const char letters[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";  // none that look alike
  code_.clear();
  pass_.clear();
  for (int i = 0; i < 6; i++) code_ += letters[hw_.random() % (sizeof letters - 1)];
  for (int i = 0; i < 20; i++) pass_ += letters[hw_.random() % (sizeof letters - 1)];
  wrongPins_ = 0, show_ = 0, done_ = false;
  started_ = lastUse_ = hw_.millis();
}

bool Api::sessionOver() {
  const uint32_t now = hw_.millis();
  return done_ || now - lastUse_ > store_.getInt("awake", 3, 1, 10) * 60000u || now - started_ > kLongestSession;
}

bool Api::allowed(const Request& r) const {
  return same(code_, r.code) && (store_.get("pin").empty() || same(pass_, r.pass));
}

Reply Api::state() {
  const int mv = hw_.batteryMillivolts();
  std::string j = "{\"version\":" + jsonText(kVersion) + ",\"max\":" + std::to_string(Store::kMaxSigns) +
                  ",\"current\":" + std::to_string(store_.current()) +
                  ",\"busy\":" + (hw_.screenBusy() || show_ ? "true" : "false") +
                  ",\"battery\":{\"percent\":" + std::to_string(batteryPercent(mv)) + ",\"mv\":" + std::to_string(mv) +
                  "},\"wifi\":{\"name\":" + jsonText(hw_.wifiName()) + ",\"own\":" + (hw_.ownWifi() ? "true" : "false") +
                  ",\"saved\":" + jsonText(store_.get("ssid")) + ",\"try\":" + jsonText(hw_.wifiTry()) +
                  "},\"pin\":" + (store_.get("pin").empty() ? "false" : "true") +
                  ",\"awake\":" + std::to_string(store_.getInt("awake", 3, 1, 10)) +
                  ",\"flip\":" + (store_.getInt("flip", 0, 0, 1) ? "true" : "false") + ",\"signs\":[";
  bool first = true;
  for (const Sign& s : store_.signs()) {
    if (!first) j += ",";
    first = false;
    j += "{\"id\":" + std::to_string(s.id) + ",\"name\":" + jsonText(s.name) + "}";
  }
  Reply r;
  r.body = j + "]}";
  return r;
}

Reply Api::login(const Request& r) {
  const std::string pin = store_.get("pin");
  if (wrongPins_ >= kPinTries) return fail(429, "Too many wrong PINs. Press Edit on the sign to start again.");
  if (!pin.empty() && !same(pin, text(r.form, "pin"))) {
    wrongPins_++;
    return fail(403, "That PIN isn't right.");
  }
  wrongPins_ = 0;
  Reply ok;
  ok.body = "{\"pass\":" + jsonText(pass_) + "}";
  return ok;
}

Reply Api::settings(const Request& r) {
  std::map<std::string, std::string> change;
  if (r.form.count("pin")) {
    const std::string pin = text(r.form, "pin");
    if (!digits(pin) || (!pin.empty() && (pin.size() < 4 || pin.size() > 8))) return fail(400, "A PIN is 4 to 8 digits.");
    change["pin"] = pin;
  }
  if (r.form.count("awake")) {
    const int n = number(r.form, "awake");
    if (n < 1 || n > 10) return fail(400, "Choose 1 to 10 minutes.");
    change["awake"] = std::to_string(n);
  }
  bool redraw = false;
  if (r.form.count("flip")) {
    const std::string flip = text(r.form, "flip") == "1" ? "1" : "0";
    redraw = (flip == "1") != (store_.getInt("flip", 0, 0, 1) == 1);
    change["flip"] = flip;
  }
  if (!store_.set(change)) return fail(500, "I couldn't save that.");
  if (redraw) show_ = store_.current();
  Reply ok;  // whoever sets a PIN stays signed in
  ok.body = "{\"pass\":" + jsonText(pass_) + "}";
  return ok;
}

Reply Api::handle(const Request& r) {
  if (!same(code_, r.code)) return fail(401, "code");
  if (r.path == "/api/login" && r.method == "POST") {
    touch();
    return login(r);
  }
  if (!allowed(r)) return fail(401, "pin");

  if (r.method == "GET") {
    if (r.path == "/api/state") return state();  // the page asks every few seconds, so it doesn't count as use
    touch();
    if (r.path == "/api/wifi") {
      Reply ok;
      ok.body = hw_.nearbyWifi();
      return ok;
    }
    if (r.path == "/api/sign") {
      Reply ok;
      ok.type = "application/octet-stream";
      ok.sign = number(r.query, "id");
      if (!store_.find(ok.sign)) return fail(404, "That sign is gone.");
      return ok;
    }
    return fail(404, "Not found");
  }
  if (r.method != "POST") return fail(405, "Not allowed");
  touch();

  if (r.path == "/api/touch") return Reply();
  if (r.path == "/api/sign") {
    if (!r.body || r.size != kPictureBytes) return fail(400, "That picture is the wrong size.");
    const int id = number(r.query, "id");
    if (!id && store_.signs().size() >= static_cast<size_t>(Store::kMaxSigns))
      return fail(409, "The sign is full. Delete a saved sign first.");
    if (id && !store_.find(id)) return fail(404, "That sign is gone.");
    const int saved = store_.save(id, text(r.query, "name"), r.body);
    if (!saved) return fail(500, "I couldn't save that.");
    if (text(r.query, "show") == "1") {
      store_.setCurrent(saved);
      show_ = saved;
    } else if (saved == store_.current()) {
      show_ = saved;
    }
    Reply ok;
    ok.body = "{\"id\":" + std::to_string(saved) + "}";
    return ok;
  }
  const int id = number(r.form, "id");
  if (r.path == "/api/show") {
    if (!store_.setCurrent(id)) return fail(404, "That sign is gone.");
    show_ = id;
    return Reply();
  }
  if (r.path == "/api/rename") return store_.rename(id, text(r.form, "name")) ? Reply() : fail(404, "That sign is gone.");
  if (r.path == "/api/move") return store_.move(id, number(r.form, "by")) ? Reply() : fail(400, "It can't move that way.");
  if (r.path == "/api/delete") {
    if (store_.signs().size() == 1) return fail(409, "Keep at least one sign.");
    const bool showing = store_.current() == id;
    if (!store_.remove(id)) return fail(404, "That sign is gone.");
    if (showing) show_ = store_.current();
    return Reply();
  }
  if (r.path == "/api/settings") return settings(r);
  if (r.path == "/api/wifi") {
    const std::string name = text(r.form, "name"), password = text(r.form, "password");
    if (name.empty() || name.size() > 32) return fail(400, "Choose a Wi-Fi network.");
    if (!password.empty() && (password.size() < 8 || password.size() > 64)) return fail(400, "A Wi-Fi password is 8 to 64 characters.");
    if (name.find('\n') != std::string::npos || password.find('\n') != std::string::npos) return fail(400, "That name or password can't be used.");
    hw_.tryWifi(name, password);
    return Reply();
  }
  if (r.path == "/api/done") {
    done_ = true;
    return Reply();
  }
  return fail(404, "Not found");
}
