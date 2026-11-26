// Raster.h - one band of a 1-bit image as a GS v 0 command. The print
// queue splits an image into bands (Printer::chunkRowsFor) and sends each
// through here, so the printer's ~96 KB input buffer never overflows.

#pragma once
#include <Arduino.h>
#include "Printer.h"

class Raster {
public:
  explicit Raster(Printer& printer);

  // Print one band: rows x ((widthDots + 7) / 8) bytes. Assumes a job is
  // already open (printer.begin() called). False if it does not fit the
  // loaded paper or the printer is not ready.
  bool printBand(const uint8_t* data,
                 uint16_t widthDots,
                 uint16_t rows,
                 RasterMode mode = RasterMode::Normal);

private:
  Printer& _p;
};
