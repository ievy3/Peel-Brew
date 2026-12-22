#!/bin/bash
# Draws every screen on the PC, in both panel sizes and four languages, and in the light theme, and fails when a label does not fit.
# usage: render.sh OUTPUT_FOLDER   (needs `build.sh host`, `pbdb.py images` and `pbdb.py build --include-untested` and the BananaOS fonts)
# These are renders of the app's own frame buffers, not captures from a device.
# BANANA_ROOTFS: a BananaOS rootfs.squashfs, read for its two fonts only.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(realpath -m "${1:?output folder}")
base=${OUT:-/root/build/peel-brew}
fonts=$base/fonts
if [ ! -d "$fonts/banana" ]; then
    rm -rf "$fonts.new"
    unsquashfs -q -n -d "$fonts.new" "${BANANA_ROOTFS:-/root/peel-080-check/banana-rgds-plus-0.8.0.update/rootfs.squashfs}" \
        usr/share/banana/banana/fonts/Inter-SemiBold.ttf usr/share/banana/rnds/fonts/fusion-pixel-12px-proportional-zh_hans.ttf > /dev/null
    mv "$fonts.new/usr/share/banana" "$fonts"; rm -rf "$fonts.new"
fi
tmp=$(mktemp -d); server=
trap '[ -z "$server" ] || kill "$server" 2>/dev/null; rm -rf -- "$tmp"' EXIT
mkdir -p "$out" "$tmp/assets"
cp -r assets/images assets/fonts "$tmp/assets/"
openssl req -x509 -newkey rsa:2048 -nodes -days 2 -subj /CN=localhost -addext subjectAltName=DNS:localhost \
    -keyout "$tmp/key.pem" -out "$tmp/cert.pem" 2>/dev/null
python3 tests/server.py "$tmp/cert.pem" "$tmp/key.pem" "$tmp/port" "$tmp/list" & server=$!
for _ in $(seq 100); do [ -s "$tmp/port" ] && break; sleep 0.1; done
python3 tests/fixture.py "$tmp" "$(cat "$tmp/port")"
run() {
    local size=$1 lang=$2 theme=${3:-dark}; local id=$2-${1%x*}; [ $theme = dark ] || id=$id-$theme
    local root=$tmp/root-$id state=$tmp/state-$id p=$out/$id
    cp -r "$tmp/cards" "$root"; mkdir -p "$state"
    printf 'language = %s\ntheme = %s\nupdates = off\n' $lang $theme > "$state/settings.conf"
    sed "s|@|$p-|" tests/screens.txt | PEEL_BREW_TEST_LIST=https://localhost:$(cat "$tmp/port")/list/ PEEL_BREW_TEST_FONTS=$fonts PEEL_BREW_TEST_CA=$tmp/cert.pem \
        nice "$base/host/peel-brew-host" --size "$size" --assets "$tmp/assets" --state "$state" --root "$root" --system /dev/null \
        --peel "$tmp/port" > "$p.log" 2>&1 || { echo "== $id"; grep -E 'OVERFLOW|OFF|stopped|fit|failed' "$p.log" | sort -u; return 1; }
}
pids=(); bad=0
for size in 1024x768 640x480; do for lang in en ko zh-cn zh-hant; do run $size $lang & pids+=($!); done; done
run 1024x768 ko light & pids+=($!)
run 640x480 en light & pids+=($!)
for p in "${pids[@]}"; do wait "$p" || bad=1; done
# Menu sounds: which cue each press gives (the PC build only records them)
cp -r "$tmp/cards" "$tmp/root-sound"; mkdir -p "$tmp/state-sound"
printf 'updates = off\n' > "$tmp/state-sound/settings.conf"
sounds=$(printf 'KEY DOWN\nKEY Y\nKEY B\nKEY START\nKEY B\nKEY R\nKEY L\nKEY START\nKEY UP\nKEY A\nSOUNDS\nQUIT\n' | PEEL_BREW_TEST_FONTS=$fonts \
    "$base/host/peel-brew-host" --assets "$tmp/assets" --state "$tmp/state-sound" --root "$tmp/root-sound" --system /dev/null \
    --peel "$tmp/port" --peel-settings /dev/null 2>&1 | grep '^SOUNDS' || true)
[ "$sounds" = "SOUNDS move select back select back move move select move back" ] || { echo "menu sounds: $sounds"; bad=1; }
# The old name: its tile and pictures go once the new tile is there, but only as that version put them
old() {
    local t=$tmp/tiles-$1; mkdir -p "$t/media/box" "$t/media/label"
    : > "$t/Peel 3DS.sh"; [ $1 = renamed ] && cp "packaging/Peel Brew.sh" "$t/Peel Brew.sh"
    sed '2s/^# Peel Brew: /# Peel Brew 3DS: /' "packaging/Peel Brew.sh" > "$t/Peel Brew 3DS.sh"
    python3 -c "import sys; sys.path.insert(0, 'scripts'); import package
sys.stdout.buffer.write(package.tile_art(open('tests/old-name/Peel-Brew-3DS-64.png', 'rb').read()))" > "$t/media/box/Peel Brew 3DS.png"
    { cat "$t/media/box/Peel Brew 3DS.png"; echo; } > "$t/media/label/Peel Brew 3DS.png"
    mkdir -p "$tmp/state-$1"; printf 'updates = off\n' > "$tmp/state-$1/settings.conf"
    echo QUIT | PEEL_BREW_TEST_FONTS=$fonts "$base/host/peel-brew-host" --assets "$tmp/assets" --state "$tmp/state-$1" --root "$tmp/root-sound" --system /dev/null \
        --peel "$t/Peel 3DS.sh" --peel-settings /dev/null > /dev/null 2>&1
    (cd "$t" && find . -name '*3DS*' -type f | LC_ALL=C sort | tr '\n' ' ')
}
[ "$(old renamed)" = "./Peel 3DS.sh ./media/label/Peel Brew 3DS.png " ] || { echo "old tile, renamed: $(ls -R "$tmp/tiles-renamed")"; bad=1; }
[ "$(old kept)" = "./Peel 3DS.sh ./Peel Brew 3DS.sh ./media/box/Peel Brew 3DS.png ./media/label/Peel Brew 3DS.png " ] || { echo "old tile, kept: $(ls -R "$tmp/tiles-kept")"; bad=1; }
[ $bad = 0 ] && echo "all labels fit"
exit $bad
