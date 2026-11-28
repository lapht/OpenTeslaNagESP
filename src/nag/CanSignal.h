#pragma once
#include <stddef.h>
#include <stdint.h>

// Pure little-endian (Intel, DBC "@1") unsigned signal extraction, no Arduino
// or ESP-IDF headers so it can be unit-tested on the host.
//
// Bit numbering follows the DBC convention used by model3dbc: the start bit is
// the least-significant bit of the signal, byte = bit / 8, position = bit % 8.

namespace otn {

// Extract `length` bits (1..32) starting at `startBit` from up to 8 data bytes,
// little-endian. Bits that fall outside [0, dlc*8) read as 0.
inline uint32_t extractUnsignedLE(const uint8_t* data, uint8_t dlc, uint16_t startBit,
                                  uint8_t length) {
  uint32_t value = 0;
  for (uint8_t i = 0; i < length && i < 32; i++) {
    uint16_t bit = startBit + i;
    uint8_t byte = bit >> 3;
    if (byte >= dlc) continue;
    uint8_t pos = bit & 0x7;
    value |= (uint32_t)((data[byte] >> pos) & 0x1) << i;
  }
  return value;
}

}  // namespace otn
