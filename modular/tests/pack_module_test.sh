#!/bin/sh
# The SDK's example LFO as a module pack, copied over a copy of the plugin folder, then used through the plugin. After ./build.sh.
set -e
cd "$(dirname "$0")/.."
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
export TMPDIR=${PACK_TMP:-/var/tmp}
python3 ../core/tools/make_pack.py ../sdk/template LFO build/lfopack --native
F=build/packtest
rm -rf $F && mkdir -p $F && cp -r store $F/Store && cp -r skins $F/"Plugin Skins"
cp -r build/lfopack/. $F/
g++ -std=c++17 -O1 -I "$SDK/framework" -I src tests/pack_module_test.cpp -o build/pack_module_test -ldl
./build/pack_module_test "$(ls $PWD/build/stage/pack/build/native/*.so)" "$PWD/$F"
# damaged and too many pack files, with the checkers on
R=build/packfiles
rm -rf $R && mkdir -p $R && cp -r store $R/Store && cp -r skins $R/"Plugin Skins" && cp -r build/lfopack/. $R/
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -I "$SDK/framework" -I src -I ../core/src -I ../core/src/cm tests/pack_files_test.cpp -o build/pack_files_test -ldl
ASAN_OPTIONS=detect_leaks=0 ./build/pack_files_test "$PWD/$R"
