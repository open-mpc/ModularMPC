#!/bin/sh
# The README's pictures (docs/img), composed offline from the skin and the running plugin. After ./build.sh.
set -e
cd "$(dirname "$0")/.."
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
OUT="build/sd88me - VST - SYS-100M"
rm -rf build/shots && mkdir -p build/shots/dump "build/shots/VST2 Plugins/sd88me - VST - SYS-100M" docs/img
cp -r "$OUT/Presets" "build/shots/VST2 Plugins/sd88me - VST - SYS-100M/"
g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I ../core/src tools/screenshots.cpp -o build/shots/shoot -ldl
MPC_PLUGIN_FOLDER="$PWD/build/shots/VST2 Plugins/sd88me - VST - SYS-100M" build/shots/shoot build/native/sys-100m.so build/shots/dump
python3 tools/screenshots.py
