<div align="center">

# ⚡ Smart Home Energy Monitoring System

**Measure • Store • Visualise • Get alerted**

ESP32 &nbsp;|&nbsp; SCT-013 clamp sensors &nbsp;|&nbsp; MQTT &nbsp;|&nbsp; InfluxDB &nbsp;|&nbsp; Grafana &nbsp;|&nbsp; Home Assistant &nbsp;|&nbsp; Node-RED

</div>

An IoT system that measures how much electricity each circuit in a home uses, keeps the history, and warns about wasted or excessive load.

## 📸 Live demo (no hardware needed)

The Wokwi + Node-RED version runs entirely in your browser and on your PC. A potentiometer stands in for the current clamp.

| Low load | High load with alert |
|---|---|
| ![Dashboard at low load](docs/images/dashboard-low-load.png) | ![Dashboard at high load with alert](docs/images/dashboard-high-load-alert.png) |

**Node-RED flow:**

![Node-RED flow](docs/images/nodered-flow.png)

## 🗺️ Two versions

| | 🧪 Demo | 🔧 Full build |
|---|---|---|
| Folder | [`wokwi-demo/`](wokwi-demo/) | [`firmware/`](firmware/), [`stack/`](stack/) |
| Needs | Browser, Node-RED | ESP32, clamps, Docker |
| Shows | Gauges, chart, cost, alert | Grafana history, Home Assistant alerts |

## 🏗️ Architecture

```mermaid
flowchart LR
  A[SCT-013 clamp] --> B[ESP32]
  B -- MQTT --> C[Mosquitto]
  C --> D[Telegraf]
  D --> E[(InfluxDB)]
  E --> F[Grafana dashboard]
  C --> G[Home Assistant alerts]
```

## ⚠️ Safety
- 🔌 Clamps go around **one insulated conductor** (live only, never the whole cable).
- 👷 If reaching that conductor means opening a panel or stripping a cable sheath, a **licensed electrician** does it. The same applies to all PZEM mains wiring.

## 🧰 Parts
- ESP32-DevKitC
- 1–4 × SCT-013-050 (50 A : 1 V)
- Per board: 2 × 10 kΩ and 10 µF
- Per clamp: 1 kΩ, 100 nF and a 3.5 mm jack
- Optional: ADS1115, PZEM-004T v3

## 🔧 Wiring (low-voltage side)

    3V3 ──10k──┬──10k── GND
               ├──10µF── GND        (bias ≈ 1.65 V, shared by all clamps)
               │
         clamp lead A
         clamp lead B ──1k──┬── GPIO34 (ch2: 35, ch3: 32, ch4: 33)
                            └──100nF── GND      (low-pass ≈ 1.6 kHz)

ADS1115: VDD 3V3, GND, ADDR→GND, SDA 21, SCL 22; clamp outputs to A0–A3 instead of the GPIOs.

## 🚀 Quick start: Wokwi + Node-RED demo
1. In Wokwi, create an ESP32 project. Replace `sketch.ino` and `diagram.json` with the files in [`wokwi-demo/`](wokwi-demo/), add `libraries.txt`, and press ▶.
2. In Node-RED, install `node-red-dashboard`, import `node-red-flow.json`, and click **Deploy**.
3. Open http://localhost:1880/ui and choose **Energy Monitor**.
4. Turn the knob. Above 2000 VA an alert appears.

> 🔒 The demo uses a public MQTT broker (broker.hivemq.com). Send demo data only, and change the topic in both the sketch and the flow.

## 🖥️ Full build

### 1. Start the server (PC or Raspberry Pi with Docker)

    cd stack
    ./setup.sh
    docker compose up -d

- 📊 Grafana: http://HOST:3000, user `admin`, password `ADMIN_PASSWORD` from `.env`. Open "Home Energy".
- 🏠 Home Assistant: http://HOST:8123. Add the **MQTT** integration: broker `mosquitto`, port 1883, user `energy`, password `MQTT_PASSWORD`.
- Energy dashboard: Settings → Dashboards → Energy, add the "Circuit N energy" sensors.

### 2. Test without hardware

    cd simulator
    python3 -m venv .venv && . .venv/bin/activate
    pip install -r requirements.txt
    python3 simulate.py --password <MQTT_PASSWORD>

Simulated data stays in InfluxDB. Before real use, clear it with `docker compose down -v` (this erases Grafana and InfluxDB data) and start again.

### 3. Flash the ESP32 (PlatformIO)

    cd firmware
    cp include/config.example.h include/config.h     # edit it
    pio run -e esp32-adc -t upload && pio device monitor

Other builds: `-e esp32-ads1115`, `-e esp32-pzem`. For updates over Wi-Fi add `--upload-port node1.local` and `upload_protocol = espota` with `upload_flags = --auth=<OTA_PASS>`.

### 4. 🎯 Calibrate
1. Switch on a large resistive load (heater or kettle, ideally 1 kW or more).
2. Measure its true current with a clamp meter or plug-in meter.
3. In the serial monitor, type `cal 1 4.35` (channel, true amps). The value is saved on the ESP32.
4. Check a second, different load. With the load off, raise `NOISE_FLOOR_A` if the reading is not zero.

### 5. ✅ Validate
Compare 24 h of kWh with a reference meter on the same circuit and record both.

| Date | Reference kWh | System kWh | Error % |
|---|---|---|---|
| | | | |

## 🚧 Limits
- Clamp readings are **apparent power (VA)** at an assumed 230 V, so "kWh" and cost are estimates. Loads with poor power factor read high.
- Loads under about 23 VA (0.1 A) read as zero.
- The ESP32's own ADC loses linearity above roughly 28 A RMS here. Use the ADS1115 for more.
- Channels are sampled in turn (0.5 s each), so very short spikes can be missed.
- A power cut can lose up to 5 minutes of the energy count.
- Alerts assume circuit 2 is the washer. Edit `automations.yaml` to match your house.
- MQTT is unencrypted. Keep it on your home network and do not forward these ports.
- The system sends alerts but does **not** switch appliances off.

## 🛠️ Fixes to the original project document
| Document said | Problem | Now |
|---|---|---|
| 100 kΩ series with 0.1 µF | Cuts off near 16 Hz, losing about 70% of a 50 Hz signal | 1 kΩ with 100 nF |
| 100 Ω from signal to ground | Loads the clamp output | Removed |
| Telegraf topic `c+` | Invalid MQTT wildcard | Explicit topics |
| ADS1115 at ±2.048 V | Clips a signal biased at 1.65 V | ±4.096 V |
| Fixed mid-bias, assumed 4 kHz timing | Offset and energy errors | Bias measured, real elapsed time used |
| Blocking connect, no reconnect | Stops after a broker restart | Reconnects, keeps counting |
| PZEM code excerpt | Syntax error, incomplete | Full firmware |

📚 Viva answers matching this build: [docs/VIVA.md](docs/VIVA.md)
