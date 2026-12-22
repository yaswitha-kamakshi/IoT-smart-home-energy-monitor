#!/usr/bin/env bash
# Run once: creates random passwords and the MQTT password file.
set -euo pipefail
cd "$(dirname "$0")"
[ -f .env ] && { echo ".env already exists, nothing changed"; exit 0; }
gen() { head -c 24 /dev/urandom | od -An -tx1 | tr -d ' \n'; }
MQTT_PASSWORD=$(gen)
docker run --rm -v "$PWD/mosquitto:/c" eclipse-mosquitto:2 sh -c \
  "mosquitto_passwd -b -c /c/passwd energy $MQTT_PASSWORD && chown mosquitto:mosquitto /c/passwd"
umask 077
printf 'MQTT_PASSWORD=%s\nINFLUX_TOKEN=%s\nADMIN_PASSWORD=%s\n' "$MQTT_PASSWORD" "$(gen)" "$(gen)" > .env
echo "Done. Passwords are in stack/.env. Next: docker compose up -d"
