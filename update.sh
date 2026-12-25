#!/usr/bin/env bash
# Gets the newest code from GitHub, builds it and sends it to the reactor over WiFi.
#   ./update.sh            pull, then update
#   ./update.sh --no-pull  update with the code that's here
status() { curl -sm 3 "http://$1/status"; }
get() { status "$address" | python3 -c "import json,sys; print(json.load(sys.stdin)['$1'])" 2>/dev/null; }
answers() { status "$1" | grep -q '"slot"'; }

find_board() {
  address=$(sed -n 's/^address = //p' ota.ini)
  [ -n "$address" ] && answers "$address" && return
  echo "Looking for the reactor on your network. This can take 20 seconds..."
  local net; net=$(ip -4 route show default | awk '{print $3; exit}' | cut -d. -f1-3)
  address=$(seq 254 | xargs -P 60 -I{} sh -c "curl -sm 3 http://$net.{}/status | grep -q '\"slot\"' && echo $net.{}" | head -1)
  [ -n "$address" ] || { echo "Can't find it. Is it plugged in, and does its page open on your phone?"; exit 1; }
  sed -i '/^address = /d' ota.ini && echo "address = $address" >> ota.ini
}

main() {
  cd "$(dirname "$0")" || exit 1
  if [ "$1" != --no-pull ]; then
    git pull --ff-only || { echo "Couldn't get the new code, so nothing was changed."; exit 1; }
    exec ./update.sh --no-pull   # this script may be part of what just changed
  fi
  grep -qs OTA_HASH src/secrets.h && grep -qs '^password = ' ota.ini || { echo "Run ./setup.sh first."; exit 1; }
  find_board
  local before; before=$(get slot)
  echo "Reactor found at $address, running version $(get version). Building..."

  # The filter hides thousands of progress lines, and one line that would show the password
  pio run -e wifi -t upload 2>&1 | grep --line-buffered -v -e 'Chunk response' -e 'Options:'
  [ "${PIPESTATUS[0]}" = 0 ] || { echo "Update failed. The reactor is still running the old version."; exit 1; }

  echo "Sent. Waiting for the new version to prove itself (about 30 seconds)..."
  for _ in $(seq 40); do
    sleep 3
    if [ "$(get slot)" != "$before" ] && [ "$(get proven)" = True ]; then
      echo "Done. The reactor is running version $(get version)."; exit 0
    fi
  done
  if [ "$(get slot)" = "$before" ]; then echo "The new version had a problem, so the reactor went back to version $(get version)."
  else echo "It was sent, but the reactor hasn't confirmed it yet. Check the bottom line of its page."; fi
  exit 1
}
main "$@"; exit
