#include "Raster.h"

Raster::Raster(Printer& printer) : _p(printer) {}

bool Raster::printBand(const uint8_t* data,
                       uint16_t widthDots,
                       uint16_t rows,
                       RasterMode mode) {
  if (!data || rows == 0 || widthDots == 0) return false;
  if (!_p.ok()) return false;

  // Clipping silently would produce a mysteriously wrong print. Refuse.
  // Note this is validated against the loaded PAPER, not the printhead:
  // a 576-dot image on a 57 mm roll is an error, not something to trim.
  if (widthDots > _p.printableDots()) return false;

  const uint16_t rowBytes = (widthDots + 7) / 8;
  _p.escpos().rasterBitImage(mode, rowBytes, rows, data,
                             static_cast<size_t>(rowBytes) * rows);
  return true;
}
