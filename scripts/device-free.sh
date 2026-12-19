#!/bin/bash
# Waits until nobody uses the test device: three free answers in a row, 30 s apart. Only reads, claims nothing.
# usage: device-free.sh [minutes]      DEVICE=root@address KEY=file
set -u
env="$(dirname "$0")/../tests/device/local.env"; [ -n "${DEVICE:-}" ] || { [ -e "$env" ] && . "$env"; }
: "${DEVICE:?set DEVICE=root@address, or put it in tests/device/local.env}" "${KEY:=$HOME/.ssh/id_ed25519}"
end=$(( $(date +%s) + ${1:-120} * 60 )) free=0 last=
while (( $(date +%s) < end )); do
    now=$(ssh -n -o ConnectTimeout=8 -o BatchMode=yes -i "$KEY" "$DEVICE" '
        cat /run/peel-device-owner 2>/dev/null
        if [ -e /run/peel-device-owner ] || [ -e /run/banana/game.pid ] || [ -e /run/banana/launch ] || grep -q /store/tiles/Peel /proc/mounts ||
            ps | grep -E "run-store-app|runtime/peel|run-peel|retroarch|zrun|ap2|peel-resume|\./library|peel-brew" | grep -v grep >/dev/null
        then echo busy; else echo free; fi' 2>/dev/null) || now=unreachable
    [ "$now" = "$last" ] || { echo "$(date +%H:%M) ${now//$'\n'/ }"; last=$now; }
    if [ "$now" = free ]; then free=$((free + 1)); else free=0; fi
    (( free >= 3 )) && { echo "device is free"; exit 0; }
    sleep 30
done
echo "still busy"; exit 1
