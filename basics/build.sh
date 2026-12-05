#!/bin/sh
# BASICS: fetch the open-source modules, panel check, skin, plugin build (native + arm32 + arm64 into
# build/stage/pack/build/sd88me - VST - BASICS/). ./build.sh test also runs the host test.
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
EXTRA= WRAPS="rack/*.cpp"
. ../core/tools/stage.sh
g++ -std=c++17 -O1 -ffunction-sections -I src $CORE/tools/dump_modules.cpp build/librk.a -Wl,--gc-sections -o build/dump_modules
./build/dump_modules > build/modules.txt
PYTHONPATH=$CORE/tools python3 tools/cards.py --check build/modules.txt
python3 $CORE/tools/make_skin.py
cp src/params.h src/layout.h $S/src/
cp -r skins $S/skins
python3 "$SDK/tools/build.py" $S --define _USE_MATH_DEFINES > build/sdk.log 2>&1 || { grep -m20 -E "error|Error" build/sdk.log; exit 1; }
tail -4 build/sdk.log
OUT="$S/build/sd88me - VST - BASICS"
g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I $CORE/src -I tools $CORE/tools/gen_presets.cpp build/librk.a -ffunction-sections -Wl,--gc-sections -o build/gen_presets -ldl
SO=$(ls $S/build/native/*.so)
rm -rf "$OUT/Presets" && ./build/gen_presets $SO "$OUT/Presets" | tail -1
if [ "$1" = "test" ]; then
	g++ -std=c++17 -O1 -I "$SDK/framework" -I src tests/plugin_test.cpp -o build/plugin_test -ldl
	./build/plugin_test $SO
fi
