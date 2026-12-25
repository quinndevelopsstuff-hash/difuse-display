#!/usr/bin/env bash
# One-time setup: saves the WiFi details and makes a random password for updates. Both stay on this computer.
cd "$(dirname "$0")" || exit 1
quote() { printf %s "$1" | sed 's/[\\"]/\\&/g'; }

if ! grep -qs WIFI_NAME src/secrets.h; then
  read -rp 'WiFi name (2.4 GHz): ' name
  read -rsp 'WiFi password: ' password; echo
  printf '#pragma once\n#define WIFI_NAME "%s"\n#define WIFI_PASSWORD "%s"\n' "$(quote "$name")" "$(quote "$password")" > src/secrets.h
fi
if ! grep -qs '^password = ' ota.ini; then
  password=$(openssl rand -hex 12)
  printf '[ota]\npassword = %s\n' "$password" > ota.ini
  sed -i '/OTA_HASH/d' src/secrets.h
  printf '#define OTA_HASH "0x%s"\n' "$(printf %s "$password" | sha256sum | cut -d' ' -f1)" >> src/secrets.h
fi
grep -q '^address = ' ota.ini || echo 'address = reactor.local' >> ota.ini
chmod 600 src/secrets.h ota.ini
echo "Ready. The first time, plug the board in with USB and run: pio run -t upload"
