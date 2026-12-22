// Pure C++ (no Arduino) so it can be unit tested on a PC.
#pragma once
#include <math.h>
#include <stdint.h>

// RMS of the AC part only. The DC bias is measured, not assumed (Welford).
struct RmsAccumulator {
  uint32_t n = 0;
  double mean = 0, m2 = 0;
  void add(double x) {
    n++;
    double d = x - mean;
    mean += d / n;
    m2 += d * (x - mean);
  }
  double rms() const { return n ? sqrt(m2 / n) : 0.0; }
};

// Clamp volts RMS -> amps RMS. Readings under the noise floor count as zero.
inline float toAmps(float vrms, float ampsPerVolt, float floorA) {
  float a = vrms * ampsPerVolt;
  return a < floorA ? 0.0f : a;
}

inline double addWh(double total, float watts, uint32_t elapsedMs) {
  return total + (double)watts * elapsedMs / 3600000.0;
}
