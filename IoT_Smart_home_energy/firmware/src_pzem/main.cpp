// PZEM-004T v3: true power. The mains side must be wired by an electrician.
// PZEM TX -> level shifter/divider -> GPIO16, PZEM RX <- GPIO17.
#include <Arduino.h>
#include <ModbusMaster.h>
#include "net.h"

ModbusMaster pzem;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  pzem.begin(1, Serial2);
  netBegin();
}

static uint32_t u32(uint8_t lo) {  // low word comes first
  return pzem.getResponseBuffer(lo) | ((uint32_t)pzem.getResponseBuffer(lo + 1) << 16);
}

void loop() {
  static uint32_t last = 0;
  netLoop();
  if (millis() - last < 1000) return;
  last = millis();
  uint8_t rc = pzem.readInputRegisters(0x0000, 10);
  if (rc != pzem.ku8MBSuccess) { Serial.printf("modbus error 0x%02X\n", rc); return; }
  char msg[200];
  snprintf(msg, sizeof(msg),
           "{\"volts\":%.1f,\"Irms\":%.3f,\"watts\":%.1f,\"wh_total\":%lu,\"hz\":%.1f,\"pf\":%.2f}",
           pzem.getResponseBuffer(0) / 10.0, u32(1) / 1000.0, u32(3) / 10.0,
           (unsigned long)u32(5), pzem.getResponseBuffer(7) / 10.0,
           pzem.getResponseBuffer(8) / 100.0);
  if (mqtt.connected()) mqtt.publish(TOPIC_BASE "/main", msg);
  Serial.println(msg);
}
