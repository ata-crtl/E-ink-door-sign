// A 800 x 480 black-and-white picture held in memory, and the few things the sign draws itself.
// One bit per dot, left to right, top to bottom. 1 is black.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>

constexpr int kWidth = 800;
constexpr int kHeight = 480;
constexpr size_t kPictureBytes = kWidth / 8 * kHeight;  // 48,000

struct Glyph { uint32_t offset; uint8_t w, h; int8_t x; int8_t y; uint8_t advance; };
struct Font { const uint8_t* bits; const Glyph* glyphs; uint8_t line; };

class Canvas {
 public:
  explicit Canvas(uint8_t* picture) : p_(picture) {}
  void clear(bool black = false);
  void dot(int x, int y, bool black = true);
  void rect(int x, int y, int w, int h, bool black = true);
  void frame(int x, int y, int w, int h, int thick, bool black = true);
  int textWidth(const Font& f, const std::string& s) const;
  // Draws one line. y is the top of the line.
  void text(const Font& f, int x, int y, const std::string& s, bool black = true);
  void textCentred(const Font& f, int cx, int y, const std::string& s, bool black = true);
  // Shortens with "..." when it is too wide.
  std::string fit(const Font& f, const std::string& s, int width) const;
  // Draws a QR code inside a size x size box, with its white margin. False if the text is too long.
  bool qr(int x, int y, int size, const std::string& s);

 private:
  uint8_t* p_;
};
