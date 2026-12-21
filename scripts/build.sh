#!/bin/bash
# Builds Peel Brew 3DS inside WSL (Ubuntu 24.04). Nothing outside OUT is written.
#   build.sh device   aarch64 program for BananaOS        -> OUT/device/peel-brew
#   build.sh host     the same UI without a display, for PC renders -> OUT/host/peel-brew-host
#   build.sh tests    test programs (local test server allowed, address sanitizer) -> OUT/tests/
# OUT defaults to /root/build/peel-brew, separate from every Peel 3DS build folder.
# Needs: g++, g++-aarch64-linux-gnu, and freetype, png, drm and curl headers for arm64. No BananaOS image needed.
set -euo pipefail
cd "$(dirname "$0")/.."
what=${1:?device, host or tests}
out=${OUT:-/root/build/peel-brew}/$what
mkdir -p "$out"
banana=third_party/banana/ui
core=(src/database/catalog.cpp src/database/update.cpp src/storage/storage.cpp src/network/http.cpp src/download/download.cpp)
ui=(src/main.cpp src/settings.cpp src/ui/app.cpp src/ui/canvas.cpp src/ui/sound.cpp src/ui/strings.cpp)
raster=$banana/rnds/RndsRaster.cpp
flags=(-std=c++17 -Wall -Wextra -ffunction-sections -fdata-sections "-ffile-prefix-map=$PWD=." -Isrc -I$banana)
curl_headers=/usr/include/aarch64-linux-gnu

# Compile one file per core at most four at a time, with low priority: this PC is in use.
compile() {
    local cxx=$1; shift
    local list=("$@") pids=() f o
    objects=()
    for f in "${list[@]}"; do
        o=$out/$(echo "${f%.*}" | tr '/' '_').o
        objects+=("$o")
        while (( $(jobs -rp | wc -l) >= 4 )); do wait -n; done
        nice -n 19 "$cxx" "${flags[@]}" -c "$f" -o "$o" &
        pids+=($!)
    done
    for f in "${pids[@]}"; do wait "$f"; done
}

case $what in
device)
    export PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig
    read -ra cflags <<<"$(pkg-config --cflags freetype2 libdrm libpng)"
    read -ra libs <<<"$(pkg-config --libs freetype2 libdrm libpng)"
    # Ubuntu's libcurl has versioned symbols and the device's has none, so link against a stand-in with its soname.
    { for s in curl_global_init curl_easy_init curl_easy_cleanup curl_easy_reset curl_easy_setopt curl_easy_perform \
        curl_easy_getinfo curl_easy_strerror; do echo "void $s(void) {}"; done; } > "$out/curl-stand-in.c"
    aarch64-linux-gnu-gcc -shared -nostdlib -Wl,-soname,libcurl.so.4 -o "$out/libcurl.so.4" "$out/curl-stand-in.c"
    flags+=(-Os -mcpu=cortex-a55 -fstack-protector-strong -D_FORTIFY_SOURCE=2 -fPIE -DPEEL_BREW_DEVICE "${cflags[@]}")
    compile aarch64-linux-gnu-g++ "${core[@]}" "${ui[@]}" "$raster" $banana/src/{kms,colors,input}.cpp
    aarch64-linux-gnu-g++ -pie -s -Wl,--gc-sections,-z,relro,-z,now,--build-id=none -o "$out/peel-brew" "${objects[@]}" \
        "${libs[@]}" "$out/libcurl.so.4" -pthread -ldl
    aarch64-linux-gnu-readelf -d "$out/peel-brew" | grep NEEDED
    ls -l "$out/peel-brew"
    ;;
host|tests)
    # Only the arm64 packages carry headers here; they are the same for both.
    read -ra cflags <<<"$(PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig pkg-config --cflags freetype2 libpng)"
    mkdir -p "$out/include"
    ln -sfn $curl_headers/curl "$out/include/curl"
    flags+=(-O1 -g "-I$out/include" "${cflags[@]}")
    libs=(-l:libfreetype.so.6 -l:libpng16.so.16 -l:libcurl.so.4 -pthread)
    if [ "$what" = host ]; then
        flags+=(-DPEEL_BREW_TEST)
        compile g++ "${core[@]}" "${ui[@]}" "$raster"
        g++ -o "$out/peel-brew-host" "${objects[@]}" "${libs[@]}"
    else
        flags+=(-DPEEL_BREW_TEST "-fsanitize=${SANITIZE:-address,undefined}")
        compile g++ "${core[@]}" src/settings.cpp tests/core.cpp
        g++ "-fsanitize=${SANITIZE:-address,undefined}" -o "$out/core" "${objects[@]}" "${libs[@]}"
    fi
    ;;
*) echo "unknown target: $what" >&2; exit 2 ;;
esac
