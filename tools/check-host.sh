#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 tests/reference.py
cd examples/gc2145-camera
c++ -std=c++17 -Wall -Wextra -Werror tests/frame_reading.cpp -o "$tmp/frame"
"$tmp/frame"
echo "PASS RGB565 frame statistics"
node tests/dashboard.mjs
