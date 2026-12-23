// BenchPattern.h - the Test bench's test patterns, made a slice of rows at a
// time, so a pattern of any length needs no memory beyond one slice.
//
//   Ruled grey  grey at the chosen coverage, with a solid 2-row line every
//               10 mm: bands and steps show against the lines (the way
//               banding has always been judged: ruled panels, never photos)
//   Grey        grey at the chosen coverage (8x8 ordered dots)
//   Solid       all black
//
// Every pattern has a ruler down its left edge: a tick every 1 mm, longer
// every 5 and 10 mm, a block every 50 mm, so a step, band or pause can be
// read off the paper in mm.

#pragma once
#include <stdint.h>
#include <string.h>

namespace BenchPattern {

enum class Kind : uint8_t { Ruled = 0, Grey = 1, Solid = 2 };

// The 8x8 ordered-dither matrix (Bayer), values 0..63.
static const uint8_t BAYER[8][8] = {
  { 0, 32,  8, 40,  2, 34, 10, 42}, {48, 16, 56, 24, 50, 18, 58, 26},
  {12, 44,  4, 36, 14, 46,  6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
  { 3, 35, 11, 43,  1, 33,  9, 41}, {51, 19, 59, 27, 49, 17, 57, 25},
  {15, 47,  7, 39, 13, 45,  5, 37}, {63, 31, 55, 23, 61, 29, 53, 21}
};

class Maker {
public:
  // widthDots: a multiple of 8. coverage: 0..100 (Solid ignores it).
  void begin(Kind kind, uint16_t widthDots, uint8_t coverage) {
    _kind = kind;
    _rowBytes = widthDots / 8;
    const uint8_t level = kind == Kind::Solid ? 64 : (uint8_t)((coverage * 64 + 50) / 100);
    // The matrix repeats every 8 dots, so one byte per row phase is the row.
    for (uint8_t y = 0; y < 8; y++) {
      uint8_t b = 0;
      for (uint8_t x = 0; x < 8; x++) if (BAYER[y][x] < level) b |= 0x80 >> x;
      _byte[y] = b;
    }
  }

  uint16_t rowBytes() const { return _rowBytes; }

  // Fills out with rows [y, y + n) of the pattern.
  void rows(uint8_t* out, uint32_t y, uint16_t n) const {
    for (uint16_t i = 0; i < n; i++, y++) {
      uint8_t* r = out + (size_t)i * _rowBytes;
      const bool line = _kind == Kind::Ruled && (y % 80) < 2;      // every 10 mm
      memset(r, line ? 0xFF : _byte[y & 7], _rowBytes);
      ruler(r, y);
    }
  }

private:
  Kind     _kind = Kind::Ruled;
  uint16_t _rowBytes = 0;
  uint8_t  _byte[8] = {0};

  // Left edge: 3 bytes (24 dots). White, then a tick of 4 / 8 / 16 dots
  // every 1 / 5 / 10 mm (8 rows = 1 mm), and 24 dots, 4 rows tall, every 50 mm.
  void ruler(uint8_t* r, uint32_t y) const {
    if (_rowBytes < 4) return;
    r[0] = r[1] = r[2] = 0;
    const uint32_t mm8 = y % 8;
    if (y % 400 < 4)               { r[0] = r[1] = r[2] = 0xFF; return; }
    if (mm8 >= 2) return;                                 // ticks 2 rows tall
    const uint32_t mm = y / 8;
    if (mm % 10 == 0)      { r[0] = r[1] = 0xFF; }
    else if (mm % 5 == 0)  { r[0] = 0xFF; }
    else                   { r[0] = 0xF0; }
  }
};

}  // namespace BenchPattern
