#!/bin/bash
# Builds and runs the storage and download checks in WSL. Uses a temporary folder and a local test server only.
set -euo pipefail
cd "$(dirname "$0")/.."
export OUT=${OUT:-/root/build/peel-brew}
bash scripts/build.sh tests
tmp=$(mktemp -d)
server=
trap '[ -z "$server" ] || kill "$server" 2>/dev/null; rm -rf -- "$tmp"' EXIT
openssl req -x509 -newkey rsa:2048 -nodes -days 2 -subj /CN=localhost -addext subjectAltName=DNS:localhost \
    -keyout "$tmp/key.pem" -out "$tmp/cert.pem" 2>/dev/null
python3 tests/server.py "$tmp/cert.pem" "$tmp/key.pem" "$tmp/port" "$tmp/list" & server=$!
for _ in $(seq 100); do [ -s "$tmp/port" ] && break; sleep 0.1; done
url=https://localhost:$(cat "$tmp/port")
catalog=(tests/catalog.json)
mkdir "$tmp/work"
PEEL_BREW_TEST_CA=$tmp/cert.pem PEEL_BREW_TEST_LISTS=$tmp/list "$OUT/tests/core" "$tmp/work" "$url" "${catalog[@]}" 2> "$tmp/log" || { tail -60 "$tmp/log"; exit 1; }
# Without our test certificate the same server must be refused.
mkdir "$tmp/untrusted"
"$OUT/tests/core" "$tmp/untrusted" "$url" untrusted 2> "$tmp/log2" || { tail -5 "$tmp/log2"; exit 1; }
python3 tests/scripts.py
