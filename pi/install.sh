#!/usr/bin/env bash
# Runs pi_core.sh in the background, and again after every restart.
here=$(cd "$(dirname "$0")" && pwd)
printf '[Unit]\nDescription=Tell the tiny reactor how busy this Pi is\nAfter=network-online.target\nWants=network-online.target\n\n[Service]\nUser=%s\nExecStart="%s/pi_core.sh"\nRestart=always\nRestartSec=10\nNice=10\n\n[Install]\nWantedBy=multi-user.target\n' "$USER" "$here" | sudo tee /etc/systemd/system/tiny-reactor-pi.service > /dev/null
sudo systemctl daemon-reload && sudo systemctl enable tiny-reactor-pi && sudo systemctl restart tiny-reactor-pi && echo "Pi core is on. To remove it: sudo systemctl disable --now tiny-reactor-pi"
