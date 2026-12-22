#include "../lib/energy/energy_math.h"
#include <assert.h>
#include <stdio.h>

int main() {
  // 0.5 V RMS sine at 50 Hz on a 1.65 V bias, 4 kHz, 25 cycles
  RmsAccumulator a;
  for (int i = 0; i < 2000; i++)
    a.add(1.65 + 0.5 * sqrt(2.0) * sin(2 * M_PI * 50 * i / 4000.0));
  assert(fabs(a.rms() - 0.5) < 1e-6);
  assert(fabs(toAmps(a.rms(), 50, 0.1f) - 25.0f) < 1e-3);
  assert(toAmps(0.001f, 50, 0.1f) == 0.0f);            // noise floor
  assert(fabs(addWh(0, 1000, 3600000) - 1000) < 1e-9); // 1 kW for 1 h
  RmsAccumulator empty;
  assert(empty.rms() == 0);
  puts("all tests passed");
}
