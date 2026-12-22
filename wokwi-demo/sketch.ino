// Smart Home Energy Monitor - Wokwi demo. The potentiometer stands in for the clamp.
#include <WiFi.h>
#include <PubSubClient.h>

const char* TOPIC = "vizag/energydemo/7q4k9x/c1";   // must match Node-RED
const int POT_PIN = 34;

WiFiClient net;
PubSubClient mqtt(net);
double wh = 0;
unsigned long last = 0;

void setup() {
  Serial.begin(115200);
  WiFi.begin("Wokwi-GUEST", "", 6);
  while (WiFi.status() != WL_CONNECTED) delay(250);
  Serial.println("WiFi connected");
  mqtt.setServer("broker.hivemq.com", 1883);
  last = millis();
}

void loop() {
  if (!mqtt.connected()) {
    String id = "energy-" + String((uint32_t)esp_random(), HEX);
    if (!mqtt.connect(id.c_str())) { Serial.println("MQTT retry"); delay(2000); return; }
    Serial.println("MQTT connected");
  }
  mqtt.loop();
  if (millis() - last < 1000) return;

  float amps = analogRead(POT_PIN) * 15.0 / 4095.0;   // 0-15 A
  float va = amps * 230.0;
  unsigned long now = millis();
  wh += va * (now - last) / 3600000.0;
  last = now;

  char msg[120];
  snprintf(msg, sizeof(msg), "{\"Irms\":%.2f,\"apparent_w\":%.0f,\"wh_total\":%.2f}", amps, va, wh);
  mqtt.publish(TOPIC, msg);
  Serial.println(msg);
}
