#!/usr/bin/env bash
# Tells the reactor how busy and how warm this Raspberry Pi is, every 2 seconds.
cd "$(dirname "$0")/.." || exit 1
cpu() { awk '/^cpu /{idle=$5+$6; for(i=2;i<=9;i++) all+=$i; print idle, all}' /proc/stat; }
read -r idle all < <(cpu)
while sleep 2; do
  read -r idle2 all2 < <(cpu)
  span=$((all2 - all)); [ "$span" -gt 0 ] || continue
  load=$((100 - 100 * (idle2 - idle) / span)); idle=$idle2; all=$all2
  temp=$(($(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo 50000) / 1000))
  address=$(sed -n 's/^address = //p' ota.ini)   # read each time, since update.sh can change it
  curl -sm 2 -o /dev/null -X POST "http://$address/pi?load=$load&temp=$temp"
done
