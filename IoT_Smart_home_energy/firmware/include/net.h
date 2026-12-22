// Wi-Fi, MQTT and OTA shared by both firmwares. Never blocks on Wi-Fi.
#pragma once
#include <ArduinoOTA.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include "config.h"

#define TOPIC_BASE "home/energy/v1/" NODE_ID

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

inline void netBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(0, 0, "pool.ntp.org");
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setSocketTimeout(2);
  ArduinoOTA.setHostname(NODE_ID);
  ArduinoOTA.setPassword(OTA_PASS);
}

inline void netLoop() {
  static bool otaStarted = false;
  static uint32_t lastTry = 0;
  if (WiFi.status() != WL_CONNECTED) return;
  if (!otaStarted) { ArduinoOTA.begin(); otaStarted = true; }
  ArduinoOTA.handle();
  if (!mqtt.connected() && millis() - lastTry > 5000) {
    lastTry = millis();
    // Last will marks the node offline if it disappears
    if (mqtt.connect(NODE_ID, MQTT_USER, MQTT_PASS, TOPIC_BASE "/status", 1, true, "offline"))
      mqtt.publish(TOPIC_BASE "/status", "online", true);
  }
  mqtt.loop();
}
