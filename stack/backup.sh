#!/usr/bin/env bash
# Nightly (root crontab, Home Assistant files are root-owned): 0 2 * * * /path/to/stack/backup.sh
set -euo pipefail
umask 077
cd "$(dirname "$0")"
set -a; . ./.env; set +a
d="backups/$(date +%F)"; mkdir -p "$d"
docker compose exec -T influxdb sh -c "rm -rf /tmp/b && influx backup /tmp/b -t $INFLUX_TOKEN"
docker compose cp influxdb:/tmp/b "$d/influx"
tar czf "$d/config.tgz" --exclude='*.db*' --exclude='mosquitto/passwd' homeassistant grafana mosquitto telegraf .env
