#!/bin/bash
# Peel Brew 3DS: homebrew store for Peel 3DS. Started by the BananaOS menu.
# The app also starts when the card cannot be written; the log then goes to memory.
log=/data/peel-brew/app.log
mkdir -p /data/peel-brew 2>/dev/null
{ : > "$log"; } 2>/dev/null || log=/tmp/peel-brew.log
{ : > "$log"; } 2>/dev/null || log=/dev/null
exec > "$log" 2>&1
cd "$(dirname "$0")/../apps/peelbrew" || exit 1
[ -x ./peel-brew ] || chmod +x ./peel-brew
exec ./peel-brew
