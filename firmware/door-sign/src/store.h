// The saved signs and settings, kept as ordinary files in the chip's flash.
// Uses only standard file calls, so the same code also runs in the tests on a computer.
#pragma once
#include <stdint.h>
#include <map>
#include <string>
#include <vector>

#include "canvas.h"

struct Sign { int id; std::string name; };

class Store {
 public:
  static constexpr int kMaxSigns = 24;

  // Opens the store in this folder, and adds the starter signs the first time.
  bool begin(const std::string& folder);

  const std::vector<Sign>& signs() const { return signs_; }
  const Sign* find(int id) const;
  int current() const { return current_; }
  bool setCurrent(int id);
  // The sign that is `steps` after the current one, going round at the ends. 0 if there are none.
  int neighbour(int from, int steps) const;

  // Saves a picture. id 0 makes a new sign, any other replaces that one. Returns its id, or 0 if it failed or is full.
  int save(int id, const std::string& name, const uint8_t* picture);
  bool load(int id, uint8_t* picture) const;
  bool rename(int id, const std::string& name);
  bool remove(int id);
  // delta -1 moves it earlier, 1 later.
  bool move(int id, int delta);

  std::string get(const std::string& key, const std::string& otherwise = "") const;
  int getInt(const std::string& key, int otherwise, int low, int high) const;
  bool set(const std::map<std::string, std::string>& changes);
  // Forgets the Wi-Fi and PIN. Saved signs stay.
  bool forget();

  static std::string tidy(const std::string& name);

 private:
  std::string path(int id) const;
  bool saveIndex();
  bool saveSettings();
  static bool writeWhole(const std::string& path, const void* data, size_t size);
  static bool readWhole(const std::string& path, std::string& out);

  std::string folder_;
  std::vector<Sign> signs_;
  int current_ = 0;
  int next_ = 1;
  std::map<std::string, std::string> settings_;
};

// Simple run-length packing, used for the starter signs. False if it doesn't fill the picture exactly.
bool unpack(const uint8_t* in, size_t size, uint8_t* out, size_t outSize);
