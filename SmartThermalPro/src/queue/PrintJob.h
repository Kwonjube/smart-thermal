// PrintJob.h — Section 18.
//
// A job is a self-contained description of something to print, with its
// payload on the heap and owned by the job. Once submitted, the submitting
// task must not touch it again — the printer task owns it and frees it.

#pragma once
#include "../printer/RasterPieces.h"
#include <Arduino.h>
#include <IPAddress.h>

enum class JobType : uint8_t {
  Text   = 0,
  Raster = 1,
  Raw    = 2,     // arbitrary ESC/POS, dev use only
  Event  = 3      // not a print: a boot or other system event, logged so
                  // the history explains gaps rather than just showing one
};

enum class JobStatus : uint8_t {
  Unknown = 0,
  Queued,
  Printing,
  Done,
  Failed
};

inline const char* jobTypeName(JobType t) {
  switch (t) {
    case JobType::Text:   return "text";
    case JobType::Raster: return "raster";
    case JobType::Raw:    return "raw";
    case JobType::Event:  return "event";
  }
  return "unknown";
}

inline const char* jobStatusName(JobStatus s) {
  switch (s) {
    case JobStatus::Queued:   return "queued";
    case JobStatus::Printing: return "printing";
    case JobStatus::Done:     return "done";
    case JobStatus::Failed:   return "failed";
    default:                  return "unknown";
  }
}

// Where a job came from. Attached at submission, because by the time the
// printer task runs the job the HTTP connection is long gone.
struct JobSource {
  const char* label;      // "web (iPhone)", "curl", "serial", ...
  IPAddress   ip;         // 0.0.0.0 for locally submitted jobs
  // Pro Waiting list (v0.27): the sending browser's random token (?c=), so
  // a visitor can hold or cancel their own prints. Null for everything
  // the unit makes itself (slips, schedules, kiosk).
  const char* client = nullptr;
  // Pro (v0.27.0-s3): the visitor's name (?n=), online prints only. Printed
  // small at the bottom right; null when none.
  const char* from = nullptr;

  static JobSource local(const char* label) {
    return { label, IPAddress(0, 0, 0, 0) };
  }
};

struct PrintJob {
  uint32_t id;
  JobType  type;
  uint32_t createdMs;
  uint32_t epoch;         // unix seconds at submission, 0 if clock unset
  char     source[24];
  uint8_t  sourceIp[4];

  uint8_t* payload;      // malloc'd. Text is NUL-terminated; raster is packed 1bpp.
  size_t   payloadLen;

  // Text options
  uint8_t  align;        // 0 left, 1 centre, 2 right
  uint8_t  scale;        // 1..8
  bool     bold;
  uint8_t  font;         // 0 = Font A (12x24 cell), 1 = Font B (9x17)
  bool     noTail;       // raster: skip the white tail (bench, raw panels)
  // raster: held in pieces when no single block was big enough (v0.24.6).
  // payload is then null. Printed as exactly the same commands.
  RasterPieces pieces;
  // Compressed image (v0.25): pieces hold Heatshrink-compressed
  // pixels (payloadLen = compressed bytes; rows x rowBytes when decoded).
  bool     packedZ;

  // Raster options
  uint16_t widthDots;
  uint16_t rows;
  // "No gaps" (v0.27.0-s10), 0 = off. The cutter sits about 19 mm past the
  // print head, so every print starts with that much blank paper. After this
  // many rows the top of the picture has just passed the cutter: cut there,
  // then carry on, and the blank strip is left behind.
  uint16_t trimRows;

  // Percentage of black dots in the packed raster, 0-100. This is the one
  // number that decides how long the printer must rest afterwards: it
  // faults when coverage% x duty% exceeds roughly 1000, so the queue uses
  // it to compute the gap before the next job.
  //
  // The browser counts the set bits while packing and sends the figure with
  // the upload, because it has the buffer in hand already. 0 means "not
  // supplied" — the printer task then counts the bits itself rather than
  // assuming a safe value, so a job posted by curl is paced too.
  uint8_t  coverage;
  // Common
  bool     cut;
  char     client[12];   // JobSource::client, "" when none (v0.27)
  char     from[25];     // JobSource::from, "" when none (v0.27.0-s3)
};
