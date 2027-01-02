#include "canvas.h"

#include <string.h>

#include <vector>

extern "C" {
#include "qr_code.h"
}

void Canvas::clear(bool black) { memset(p_, black ? 0xFF : 0x00, kPictureBytes); }

void Canvas::dot(int x, int y, bool black) {
  if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return;
  uint8_t& b = p_[y * (kWidth / 8) + x / 8];
  const uint8_t m = 0x80 >> (x & 7);
  if (black) b |= m; else b &= ~m;
}

void Canvas::rect(int x, int y, int w, int h, bool black) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) dot(i, j, black);
}

void Canvas::frame(int x, int y, int w, int h, int t, bool black) {
  rect(x, y, w, t, black);
  rect(x, y + h - t, w, t, black);
  rect(x, y, t, h, black);
  rect(x + w - t, y, t, h, black);
}

static const Glyph& glyphFor(const Font& f, char c) {
  const uint8_t u = static_cast<uint8_t>(c);
  return f.glyphs[(u < 32 || u > 126 ? '?' : u) - 32];
}

int Canvas::textWidth(const Font& f, const std::string& s) const {
  int w = 0;
  for (char c : s) w += glyphFor(f, c).advance;
  return w;
}

void Canvas::text(const Font& f, int x, int y, const std::string& s, bool black) {
  for (char c : s) {
    const Glyph& g = glyphFor(f, c);
    const int stride = (g.w + 7) / 8;
    for (int j = 0; j < g.h; j++)
      for (int i = 0; i < g.w; i++)
        if (f.bits[g.offset + j * stride + i / 8] & (0x80 >> (i & 7))) dot(x + g.x + i, y + g.y + j, black);
    x += g.advance;
  }
}

void Canvas::textCentred(const Font& f, int cx, int y, const std::string& s, bool black) {
  text(f, cx - textWidth(f, s) / 2, y, s, black);
}

std::string Canvas::fit(const Font& f, const std::string& s, int width) const {
  if (textWidth(f, s) <= width) return s;
  std::string t = s;
  while (!t.empty() && textWidth(f, t + "...") > width) t.pop_back();
  return t + "...";
}

bool Canvas::qr(int x, int y, int size, const std::string& s) {
  // Bytes that fit in each QR version at error correction level M.
  static const uint8_t room[] = {14, 26, 42, 62, 84, 106, 122, 152, 180, 213};
  int version = 1;
  while (version <= 10 && s.size() > room[version - 1]) version++;
  if (version > 10) return false;
  std::vector<uint8_t> modules(qrcode_getBufferSize(version));
  QRCode q;
  if (qrcode_initText(&q, modules.data(), version, ECC_MEDIUM, s.c_str()) != 0) return false;
  const int cells = q.size + 8;  // four white cells all round, so that phones find it
  const int cell = size / cells;
  rect(x, y, size, size, false);
  const int x0 = x + (size - q.size * cell) / 2, y0 = y + (size - q.size * cell) / 2;
  for (int j = 0; j < q.size; j++)
    for (int i = 0; i < q.size; i++)
      if (qrcode_getModule(&q, i, j)) rect(x0 + i * cell, y0 + j * cell, cell, cell);
  return true;
}
