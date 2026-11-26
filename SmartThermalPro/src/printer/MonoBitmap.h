// MonoBitmap.h — Section 7 (/image).
//
// A packed 1-bit-per-pixel buffer in exactly the layout ESC/POS GS v 0
// expects: MSB first, left to right, top to bottom, set bit = black.
//
// Memory cost is (width/8) x height bytes. At 576 dots that is 72 bytes
// per row, so a 256-row band costs 18 KB — comfortable on a WROOM-32
// with no PSRAM, which is why the design streams in bands rather than
// holding whole images.

#pragma once
#include <Arduino.h>

class MonoBitmap {
public:
  MonoBitmap(uint16_t widthDots, uint16_t heightRows);
  ~MonoBitmap();

  bool valid() const { return _buf != nullptr; }

  uint16_t width()    const { return _w; }
  uint16_t height()   const { return _h; }
  uint16_t rowBytes() const { return _rowBytes; }
  size_t   size()     const { return static_cast<size_t>(_rowBytes) * _h; }
  const uint8_t* data() const { return _buf; }

  void clear();                                   // all white
  void fill();                                    // all black
  void setPixel(uint16_t x, uint16_t y, bool black = true);
  void invert();

  // --- primitives -------------------------------------------------------
  void hLine(uint16_t x, uint16_t y, uint16_t len, bool black = true);
  void vLine(uint16_t x, uint16_t y, uint16_t len, bool black = true);

private:
  uint16_t _w, _h, _rowBytes;
  uint8_t* _buf = nullptr;
};
