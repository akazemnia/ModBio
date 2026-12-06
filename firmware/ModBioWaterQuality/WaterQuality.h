#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

// Independent implementation of the SEN0680 documented Modbus register map.
// https://wiki.dfrobot.com/sen0680/docs/21672
namespace WaterQuality {
inline uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= *p++;
    for (uint8_t i = 0; i < 8; ++i)
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

inline void request(uint8_t address, uint8_t *out) {
  const uint8_t body[] = {address, 3, 0, 0, 0, 6};
  memcpy(out, body, 6);
  uint16_t crc = crc16(out, 6);
  out[6] = crc & 0xFF;
  out[7] = crc >> 8;
}

inline float bigEndianFloat(const uint8_t *p) {
  static_assert(sizeof(float) == 4, "Requires 32-bit float");
  uint32_t bits = (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16)
                | (uint32_t(p[2]) << 8) | p[3];
  float value;
  memcpy(&value, &bits, sizeof(value));
  return value;
}

enum DOStatus { WAITING, OK, TIMEOUT, BAD_FRAME, BAD_CRC, EXCEPTION, OUT_OF_RANGE, DISABLED };
struct DOReading { float saturationPct, mgL, temperatureC; };

// Never modify the caller's reading unless the entire packet is valid.
inline DOStatus decode(const uint8_t *p, size_t n, uint8_t address, DOReading &out) {
  if (n != 5 && n != 17) return BAD_FRAME;
  if (p[0] != address) return BAD_FRAME;
  uint16_t crc = crc16(p, n - 2);
  if (p[n-2] != (crc & 0xFF) || p[n-1] != (crc >> 8)) return BAD_CRC;
  if (n == 5 && p[1] == 0x83) return EXCEPTION;
  if (n != 17 || p[1] != 3 || p[2] != 12) return BAD_FRAME;
  DOReading v = {bigEndianFloat(p+3) * 100.0f,
                 bigEndianFloat(p+7), bigEndianFloat(p+11)};
  if (!isfinite(v.saturationPct) || !isfinite(v.mgL) || !isfinite(v.temperatureC)
      || v.saturationPct < 0 || v.saturationPct > 200
      || v.mgL < 0 || v.mgL > 20 || v.temperatureC < 0 || v.temperatureC > 40)
    return OUT_OF_RANGE;
  out = v;
  return OK;
}

// A two-point linear calibration using ADC counts. This cancels the nominal
// voltage reference only while the actual reference remains stable.
// No pH temperature compensation is claimed or applied.
struct PHCalibration { uint32_t magic; float ph7Counts, ph4Counts; uint16_t checksum; };
const uint32_t PH_MAGIC = 0x4D425731UL;
inline bool validPoints(float seven, float four) {
  return isfinite(seven) && isfinite(four)
      && seven > 1322.0f * 1024 / 5000 && seven < 1678.0f * 1024 / 5000
      && four > 1854.0f * 1024 / 5000 && four < 2210.0f * 1024 / 5000;
}
inline void seal(PHCalibration &c) {
  c.magic = PH_MAGIC;
  c.checksum = crc16(reinterpret_cast<const uint8_t *>(&c), offsetof(PHCalibration, checksum));
}
inline bool valid(const PHCalibration &c) {
  return c.magic == PH_MAGIC && validPoints(c.ph7Counts, c.ph4Counts)
      && c.checksum == crc16(reinterpret_cast<const uint8_t *>(&c), offsetof(PHCalibration, checksum));
}
inline float phValue(float counts, const PHCalibration &c) {
  if (!valid(c) || !isfinite(counts)) return NAN;
  return 7.0f - 3.0f * (counts - c.ph7Counts) / (c.ph4Counts - c.ph7Counts);
}

// Rolling 10-second window, one sample every 100 ms.
struct PHWindow {
  uint16_t samples[100] = {};
  uint8_t count = 0, next = 0;
  void clear() { count = next = 0; }
  void add(uint16_t v) {
    samples[next] = v; next = (next + 1) % 100;
    if (count < 100) ++count;
  }
  float mean() const {
    if (!count) return NAN;
    uint32_t sum = 0;
    for (uint8_t i = 0; i < count; ++i) sum += samples[i];
    return float(sum) / count;
  }
  bool stable() const {
    if (count != 100) return false;
    uint16_t lo = 1023, hi = 0;
    for (uint8_t i = 0; i < count; ++i) {
      if (samples[i] < lo) lo = samples[i];
      if (samples[i] > hi) hi = samples[i];
    }
    return hi - lo <= 3;
  }
};
}
