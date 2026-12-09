#!/bin/sh
# The SDK's example LFO as a module pack, copied over a copy of the plugin folder, then used through the plugin. After ./build.sh.
set -e
cd "$(dirname "$0")/.."
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
export TMPDIR=${PACK_TMP:-/var/tmp}
OUT="build/stage/pack/build/OpenMPC - VST - ModularMPC"
python3 ../core/tools/make_pack.py ../sdk/template build/lfopack --types LFO --native
F=build/packtest
rm -rf $F && mkdir -p $F && cp -r "$OUT/Store" "$OUT/Packs" "$OUT/Plugin Skins" "$OUT/skin.set" $F/
cp -r build/lfopack/folder/. $F/
echo "file:///nowhere/" > $F/catalog.url
g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I ../core/src tests/pack_module_test.cpp -o build/pack_module_test -ldl
./build/pack_module_test "$(ls $PWD/build/stage/pack/build/native/*.so)" "$PWD/$F"
# damaged and too many pack files, with the checkers on: this test program loads the pack itself, so the pack is built with its compiler
python3 ../core/tools/make_pack.py ../sdk/template build/lfopack-gcc --types LFO --native-gcc
R=build/packfiles
rm -rf $R && mkdir -p $R && cp -r store $R/Store && cp -r skins $R/"Plugin Skins" && cp -r build/lfopack-gcc/folder/. $R/
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -I "$SDK/framework" -I src -I ../core/src -I ../core/src/cm tests/pack_files_test.cpp -o build/pack_files_test -ldl
ASAN_OPTIONS=detect_leaks=0 ./build/pack_files_test "$PWD/$R"
# BASICS EXTRA (VCV Fundamental's LFO, mixer and noise, hosted): the audio of the pack's own library
python3 ../core/tools/make_pack.py ../basics-extra build/extrapack --native-gcc
rm -rf build/extratest && mkdir -p build/extratest && cp -r build/extrapack/folder/. build/extratest/
g++ -std=c++17 -O1 -I ../core/src/cm tests/extra_modules_test.cpp -o build/extra_modules_test -ldl
./build/extra_modules_test "$PWD/build/extratest"
