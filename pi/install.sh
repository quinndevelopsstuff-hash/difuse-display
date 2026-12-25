#!/usr/bin/env bash
# Runs pi_core.sh in the background, and again after every restart.
here=$(cd "$(dirname "$0")" && pwd)
# Before 0.9 it had another name
if [ -e /etc/systemd/system/tiny-reactor-pi.service ]; then
  sudo systemctl disable --now tiny-reactor-pi && sudo rm /etc/systemd/system/tiny-reactor-pi.service
fi
printf '[Unit]\nDescription=Tell Difuse how busy this Pi is\nAfter=network-online.target\nWants=network-online.target\n\n[Service]\nUser=%s\nExecStart="%s/pi_core.sh"\nRestart=always\nRestartSec=10\nNice=10\n\n[Install]\nWantedBy=multi-user.target\n' "$USER" "$here" | sudo tee /etc/systemd/system/difuse-pi.service > /dev/null
sudo systemctl daemon-reload && sudo systemctl enable difuse-pi && sudo systemctl restart difuse-pi && echo "Pi core is on. To remove it: sudo systemctl disable --now difuse-pi"
