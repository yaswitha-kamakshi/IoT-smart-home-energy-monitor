#!/usr/bin/env python3
"""Publishes realistic fake readings so the stack can be tested without hardware."""
import argparse, json, random, time
import paho.mqtt.client as mqtt

BASE = "home/energy/v1/node1"
V = 230.0

def load_va(ch, t):
    """ch1 base load + heater, ch2 washer, ch3 fridge, ch4 lights."""
    if ch == 1: return 90 + (1000 if t % 600 < 120 else 0)
    if ch == 2: return 450 if t % 900 < 480 else 0
    if ch == 3: return 160 if t % 300 < 180 else 0
    return 60

def reading(ch, t, wh, dt):
    va = load_va(ch, t)
    va = va * random.uniform(0.97, 1.03) if va else 0.0
    wh += va * dt / 3600
    return {"Irms": round(va / V, 3), "apparent_w": round(va, 1),
            "wh_total": round(wh, 3), "ts": int(time.time())}, wh

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--host", default="localhost")
    p.add_argument("--port", type=int, default=1883)
    p.add_argument("--user", default="energy")
    p.add_argument("--password", default="")
    p.add_argument("--count", type=int, default=0, help="rounds to send, 0 = forever")
    a = p.parse_args()
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    c.username_pw_set(a.user, a.password)
    c.will_set(BASE + "/status", "offline", retain=True)
    c.connect(a.host, a.port)
    c.loop_start()
    c.publish(BASE + "/status", "online", retain=True)
    wh, start, n = [0.0] * 4, time.time(), 0
    try:
        while not a.count or n < a.count:
            for i in range(4):
                msg, wh[i] = reading(i + 1, time.time() - start, wh[i], 1.0)
                c.publish(f"{BASE}/c{i+1}", json.dumps(msg)).wait_for_publish(5)
            n += 1
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    c.publish(BASE + "/status", "offline", retain=True).wait_for_publish(5)
    c.disconnect()
    c.loop_stop()

if __name__ == "__main__":
    main()
