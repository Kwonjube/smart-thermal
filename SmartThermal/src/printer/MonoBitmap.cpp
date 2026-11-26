#include "MonoBitmap.h"

MonoBitmap::MonoBitmap(uint16_t widthDots, uint16_t heightRows)
  : _w(widthDots), _h(heightRows), _rowBytes((widthDots + 7) / 8) {
  _buf = static_cast<uint8_t*>(calloc(size(), 1));
}

MonoBitmap::~MonoBitmap() {
  free(_buf);
  _buf = nullptr;
}

void MonoBitmap::clear() { if (_buf) memset(_buf, 0x00, size()); }
void MonoBitmap::fill()  { if (_buf) memset(_buf, 0xFF, size()); }

void MonoBitmap::invert() {
  if (!_buf) return;
  const size_t n = size();
  for (size_t i = 0; i < n; i++) _buf[i] = ~_buf[i];
}

void MonoBitmap::setPixel(uint16_t x, uint16_t y, bool black) {
  if (!_buf || x >= _w || y >= _h) return;
  uint8_t* b = &_buf[static_cast<size_t>(y) * _rowBytes + (x >> 3)];
  const uint8_t mask = 0x80 >> (x & 7);
  if (black) *b |= mask; else *b &= ~mask;
}

// --- primitives ---------------------------------------------------------
void MonoBitmap::hLine(uint16_t x, uint16_t y, uint16_t len, bool black) {
  for (uint16_t i = 0; i < len; i++) setPixel(x + i, y, black);
}

void MonoBitmap::vLine(uint16_t x, uint16_t y, uint16_t len, bool black) {
  for (uint16_t i = 0; i < len; i++) setPixel(x, y + i, black);
}
