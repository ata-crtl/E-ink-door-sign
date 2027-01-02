#include "store.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <memory>

#include "starter_signs.h"

bool unpack(const uint8_t* in, size_t size, uint8_t* out, size_t outSize) {
  size_t i = 0, o = 0;
  while (i < size) {
    const uint8_t n = in[i++];
    if (n < 128) {  // n + 1 bytes as they are
      const size_t count = n + 1u;
      if (i + count > size || o + count > outSize) return false;
      memcpy(out + o, in + i, count);
      i += count, o += count;
    } else {  // the next byte, n - 126 times
      const size_t count = n - 126u;
      if (i >= size || o + count > outSize) return false;
      memset(out + o, in[i++], count);
      o += count;
    }
  }
  return o == outSize;
}

bool Store::writeWhole(const std::string& path, const void* data, size_t size) {
  // Write beside it, then swap, so that losing power halfway leaves the old file whole.
  const std::string temp = path + ".new";
  FILE* f = fopen(temp.c_str(), "wb");
  if (!f) return false;
  bool ok = fwrite(data, 1, size, f) == size;
  ok = fclose(f) == 0 && ok;
  if (!ok || ::rename(temp.c_str(), path.c_str()) != 0) {
    unlink(temp.c_str());
    return false;
  }
  return true;
}

bool Store::readWhole(const std::string& path, std::string& out) {
  FILE* f = fopen(path.c_str(), "rb");
  if (!f) return false;
  out.clear();
  char part[256];
  size_t n;
  while ((n = fread(part, 1, sizeof part, f)) > 0) out.append(part, n);
  fclose(f);
  return true;
}

std::string Store::path(int id) const { return folder_ + "/s" + std::to_string(id) + ".bin"; }

std::string Store::tidy(const std::string& name) {
  std::string t;
  for (char c : name) t += static_cast<unsigned char>(c) < 32 || c == 127 ? ' ' : c;
  while (!t.empty() && t.front() == ' ') t.erase(t.begin());
  if (t.size() > 48) {
    t.resize(48);
    // Don't leave half of an accented letter or emoji at the end.
    size_t i = t.size();
    while (i > 0 && (static_cast<unsigned char>(t[i - 1]) & 0xC0) == 0x80) i--;
    if (i > 0) {
      const unsigned char lead = t[i - 1];
      const size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
      if (t.size() - (i - 1) < need) t.resize(i - 1);
    }
  }
  while (!t.empty() && t.back() == ' ') t.pop_back();
  return t.empty() ? "Sign" : t;
}

bool Store::begin(const std::string& folder) {
  folder_ = folder;
  signs_.clear();
  settings_.clear();
  current_ = 0, next_ = 1;

  std::string text;
  if (readWhole(folder_ + "/settings", text)) {
    size_t at = 0;
    while (at < text.size()) {
      const size_t end = text.find('\n', at), eq = text.find('=', at);
      const size_t stop = end == std::string::npos ? text.size() : end;
      if (eq != std::string::npos && eq < stop) settings_[text.substr(at, eq - at)] = text.substr(eq + 1, stop - eq - 1);
      at = stop + 1;
    }
  }

  if (readWhole(folder_ + "/index", text)) {
    // First line: the sign on show and the next number to use. Then one line for each sign.
    size_t at = text.find('\n');
    sscanf(text.c_str(), "%d %d", &current_, &next_);
    while (at != std::string::npos && at + 1 < text.size()) {
      const size_t start = at + 1;
      at = text.find('\n', start);
      const std::string line = text.substr(start, at == std::string::npos ? at : at - start);
      const size_t tab = line.find('\t');
      if (tab == std::string::npos) continue;
      const int id = atoi(line.c_str());
      struct stat st;
      if (id > 0 && stat(path(id).c_str(), &st) == 0 && st.st_size == static_cast<long>(kPictureBytes))
        signs_.push_back({id, line.substr(tab + 1)});
      if (id >= next_) next_ = id + 1;
    }
    if (!find(current_)) current_ = signs_.empty() ? 0 : signs_.front().id;
    return true;
  }

  std::unique_ptr<uint8_t[]> picture(new (std::nothrow) uint8_t[kPictureBytes]);
  if (!picture) return false;
  for (const StarterSign& s : kStarterSigns)
    if (!unpack(s.data, s.size, picture.get(), kPictureBytes) || !save(0, s.name, picture.get())) return false;
  return setCurrent(signs_.front().id);
}

bool Store::saveIndex() {
  std::string t = std::to_string(current_) + " " + std::to_string(next_) + "\n";
  for (const Sign& s : signs_) t += std::to_string(s.id) + "\t" + s.name + "\n";
  return writeWhole(folder_ + "/index", t.data(), t.size());
}

const Sign* Store::find(int id) const {
  for (const Sign& s : signs_)
    if (s.id == id) return &s;
  return nullptr;
}

bool Store::setCurrent(int id) {
  if (!find(id)) return false;
  if (id == current_) return true;
  current_ = id;
  return saveIndex();
}

int Store::neighbour(int from, int steps) const {
  const int n = static_cast<int>(signs_.size());
  for (int i = 0; i < n; i++)
    if (signs_[i].id == from) return signs_[((i + steps) % n + n) % n].id;
  return n ? signs_.front().id : 0;
}

int Store::save(int id, const std::string& name, const uint8_t* picture) {
  if (id ? !find(id) : signs_.size() >= static_cast<size_t>(kMaxSigns)) return 0;
  const int to = id ? id : next_;
  if (!writeWhole(path(to), picture, kPictureBytes)) return 0;
  if (id) {
    for (Sign& s : signs_)
      if (s.id == id) s.name = tidy(name);
  } else {
    signs_.push_back({to, tidy(name)});
    next_++;
  }
  return saveIndex() ? to : 0;
}

bool Store::load(int id, uint8_t* picture) const {
  if (!find(id)) return false;
  FILE* f = fopen(path(id).c_str(), "rb");
  if (!f) return false;
  const bool ok = fread(picture, 1, kPictureBytes, f) == kPictureBytes;
  fclose(f);
  return ok;
}

bool Store::rename(int id, const std::string& name) {
  for (Sign& s : signs_)
    if (s.id == id) {
      s.name = tidy(name);
      return saveIndex();
    }
  return false;
}

bool Store::remove(int id) {
  for (size_t i = 0; i < signs_.size(); i++)
    if (signs_[i].id == id) {
      signs_.erase(signs_.begin() + i);
      if (current_ == id) current_ = signs_.empty() ? 0 : signs_[i < signs_.size() ? i : 0].id;
      const bool ok = saveIndex();
      unlink(path(id).c_str());
      return ok;
    }
  return false;
}

bool Store::move(int id, int delta) {
  for (int i = 0; i < static_cast<int>(signs_.size()); i++)
    if (signs_[i].id == id) {
      const int to = i + (delta < 0 ? -1 : 1);
      if (to < 0 || to >= static_cast<int>(signs_.size())) return false;
      std::swap(signs_[i], signs_[to]);
      return saveIndex();
    }
  return false;
}

std::string Store::get(const std::string& key, const std::string& otherwise) const {
  const auto it = settings_.find(key);
  return it == settings_.end() ? otherwise : it->second;
}

int Store::getInt(const std::string& key, int otherwise, int low, int high) const {
  const std::string v = get(key);
  if (v.empty()) return otherwise;
  const int n = atoi(v.c_str());
  return n < low || n > high ? otherwise : n;
}

bool Store::saveSettings() {
  std::string t;
  for (const auto& s : settings_) t += s.first + "=" + s.second + "\n";
  return writeWhole(folder_ + "/settings", t.data(), t.size());
}

bool Store::set(const std::map<std::string, std::string>& changes) {
  for (const auto& c : changes) {
    if (c.second.find('\n') != std::string::npos) return false;
    if (c.second.empty()) settings_.erase(c.first); else settings_[c.first] = c.second;
  }
  return saveSettings();
}

bool Store::forget() { return set({{"ssid", ""}, {"pass", ""}, {"pin", ""}}); }
