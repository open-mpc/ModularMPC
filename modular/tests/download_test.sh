#!/bin/sh
# Downloads, end to end and offline: the 900 Series taken out of a copy of the plugin folder, then fetched back from a catalog on this
# computer through the Modules page. Then what a pack file may not do (address and undefined-behaviour checkers on). After ./build.sh.
set -e
cd "$(dirname "$0")/.."
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
export TMPDIR=${PACK_TMP:-/var/tmp}
OUT="build/stage/pack/build/OpenMPC - VST - ModularMPC"
python3 ../core/tools/make_pack.py ../sys-55 build/dlpack --default --native --native-in-mpk
rm -rf build/catalog && python3 ../core/tools/make_catalog.py build/catalog build/dlpack
F=build/dltest
rm -rf $F && mkdir -p $F && cp -r "$OUT/Store" "$OUT/Packs" "$OUT/Plugin Skins" "$OUT/skin.set" "$OUT/Presets" $F/
python3 -I - "$PWD/$F" build/dlpack/sys-55.mpk <<'PY'
# take the pack out again: exactly the files it holds (the native library too)
import os, sys
folder, data = sys.argv[1], open(sys.argv[2], "rb").read()
for line in data[5:data.index(b"\n\n") + 1].decode().split("\n"):
    if line:
        os.remove(os.path.join(folder, line.split("\t")[0]))
PY
echo "file://$PWD/build/catalog/" > $F/catalog.url
g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I ../core/src tests/download_test.cpp -o build/download_test -ldl
./build/download_test "$(ls $PWD/build/stage/pack/build/native/*.so)" "$PWD/$F"
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -I ../core/src tests/unpack_test.cpp -o build/unpack_test -ldl -pthread
rm -rf build/unpack && mkdir -p build/unpack
./build/unpack_test "$PWD/build/unpack"
