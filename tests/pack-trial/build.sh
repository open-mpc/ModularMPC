#!/bin/sh
# The module-pack trial: build the pack (this computer, and arm32 / arm64 with the SDK's zig and the SDK's targets) and run the offline test.
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
mkdir -p build/folder/Packs build/out
FLAGS="-std=c++17 -O3 -fPIC -shared -fvisibility=hidden -fvisibility-inlines-hidden -I ../../core/src/cm"
g++ $FLAGS trial_pack.cpp -o build/folder/Packs/trial-native.so
ZIG=$(command -v zig || true)
[ -n "$ZIG" ] || ZIG="$SDK/.sdk-tools/zigenv/bin/python -m ziglang"
$ZIG c++ -target aarch64-linux-gnu.2.31 -mcpu=cortex_a55 $FLAGS -s trial_pack.cpp -o build/out/trial-arm64.so
$ZIG c++ -target arm-linux-gnueabihf.2.31 -mcpu=cortex_a17 $FLAGS -s trial_pack.cpp -o build/out/trial-arm32.so
g++ -std=c++17 -O3 -I ../../core/src/cm pack_test.cpp -o build/pack_test -ldl
./build/pack_test "$PWD/build/folder"
ls -l build/out | awk 'NR>1{print $9": "$5" bytes"}'
