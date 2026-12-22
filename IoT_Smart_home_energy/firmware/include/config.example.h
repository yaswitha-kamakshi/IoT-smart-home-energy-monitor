// Copy to config.h and edit. Never commit config.h.
#pragma once
#define WIFI_SSID   "YOUR_SSID"
#define WIFI_PASS   "YOUR_WIFI_PASSWORD"
#define MQTT_HOST   "192.168.1.10"   // PC or Pi running the stack
#define MQTT_PORT   1883
#define MQTT_USER   "energy"
#define MQTT_PASS   "PASTE_FROM_stack/.env"
#define OTA_PASS    "change-me"
#define NODE_ID     "node1"

#define NUM_CHANNELS  1       // 1..4. Only count clamps actually plugged in.
#define V_NOMINAL     230.0f
#define AMPS_PER_VOLT 50.0f   // SCT-013-050 default, refine with "cal"
#define NOISE_FLOOR_A 0.10f
