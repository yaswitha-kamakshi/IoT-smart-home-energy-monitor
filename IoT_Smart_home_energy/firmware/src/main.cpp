#include <Arduino.h>
#include <Preferences.h>
#include <time.h>
#include "energy_math.h"
#include "net.h"

#ifdef USE_ADS1115
#include <Adafruit_ADS1X15.h>
Adafruit_ADS1115 ads;
const uint16_t MUX[4] = {ADS1X15_REG_CONFIG_MUX_SINGLE_0, ADS1X15_REG_CONFIG_MUX_SINGLE_1,
                         ADS1X15_REG_CONFIG_MUX_SINGLE_2, ADS1X15_REG_CONFIG_MUX_SINGLE_3};
const uint32_t SAMPLE_US = 1163;   // 860 samples/s
#else
const int PINS[4] = {34, 35, 32, 33};  // ADC1 only: ADC2 clashes with Wi-Fi
const uint32_t SAMPLE_US = 250;    // 4 kHz
#endif
const uint32_t WINDOW_US = 500000; // 25 mains cycles at 50 Hz

static_assert(NUM_CHANNELS >= 1 && NUM_CHANNELS <= 4, "NUM_CHANNELS must be 1..4");

Preferences prefs;
float cal[NUM_CHANNELS], vrms[NUM_CHANNELS];
double wh[NUM_CHANNELS];
uint32_t lastMs[NUM_CHANNELS];

static String key(const char *p, int ch) { return String(p) + ch; }

float measureVrms(int ch) {
  RmsAccumulator acc;
#ifdef USE_ADS1115
  ads.startADCReading(MUX[ch], true);
  delay(5);                          // let the new input settle
#endif
  uint32_t start = micros(), next = start;
  while (micros() - start < WINDOW_US) {
    while ((int32_t)(micros() - next) < 0) {}
    next += SAMPLE_US;
#ifdef USE_ADS1115
    acc.add(ads.computeVolts(ads.getLastConversionResults()));
#else
    acc.add(analogReadMilliVolts(PINS[ch]) / 1000.0);
#endif
  }
  return acc.rms();
}

// Serial commands:  cal <channel> <true amps>   |   reset
void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  int ch; float amps;
  if (sscanf(line.c_str(), "cal %d %f", &ch, &amps) == 2 &&
      ch >= 1 && ch <= NUM_CHANNELS && amps > 0 && vrms[ch - 1] > 0.005f) {
    cal[ch - 1] = amps / vrms[ch - 1];
    prefs.putFloat(key("cal", ch - 1).c_str(), cal[ch - 1]);
    Serial.printf("channel %d calibrated: %.3f A/V\n", ch, cal[ch - 1]);
  } else if (line == "reset") {
    for (int i = 0; i < NUM_CHANNELS; i++) {
      wh[i] = 0;
      prefs.putDouble(key("wh", i).c_str(), 0);
    }
    Serial.println("energy counters cleared");
  } else {
    Serial.println("use: cal <channel> <amps>  (load must be on)  |  reset");
  }
}

void setup() {
  Serial.begin(115200);
  prefs.begin("energy", false);
  for (int i = 0; i < NUM_CHANNELS; i++) {
    cal[i] = prefs.getFloat(key("cal", i).c_str(), AMPS_PER_VOLT);
    wh[i] = prefs.getDouble(key("wh", i).c_str(), 0);
  }
#ifdef USE_ADS1115
  Wire.begin();
  while (!ads.begin()) { Serial.println("ADS1115 not found"); delay(1000); }
  ads.setGain(GAIN_ONE);             // +/-4.096 V, covers the biased signal
  ads.setDataRate(RATE_ADS1115_860SPS);
#else
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
#endif
  netBegin();
  for (int i = 0; i < NUM_CHANNELS; i++) lastMs[i] = millis();
}

void loop() {
  static uint32_t lastSave = 0;
  for (int i = 0; i < NUM_CHANNELS; i++) {
    netLoop();
    vrms[i] = measureVrms(i);
    float irms = toAmps(vrms[i], cal[i], NOISE_FLOOR_A);
    float va = irms * V_NOMINAL;
    uint32_t now = millis();
    wh[i] = addWh(wh[i], va, now - lastMs[i]);
    lastMs[i] = now;

    char topic[64], msg[160];
    snprintf(topic, sizeof(topic), TOPIC_BASE "/c%d", i + 1);
    snprintf(msg, sizeof(msg), "{\"Irms\":%.3f,\"apparent_w\":%.1f,\"wh_total\":%.3f,\"ts\":%lu}",
             irms, va, wh[i], (unsigned long)time(nullptr));
    if (mqtt.connected()) mqtt.publish(topic, msg);
    Serial.printf("c%d vrms=%.4f %s\n", i + 1, vrms[i], msg);
  }
  if (millis() - lastSave > 300000UL) {  // every 5 min, to limit flash wear
    for (int i = 0; i < NUM_CHANNELS; i++) prefs.putDouble(key("wh", i).c_str(), wh[i]);
    lastSave = millis();
  }
  handleSerial();
}
