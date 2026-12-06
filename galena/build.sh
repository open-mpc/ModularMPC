#!/bin/sh
# GALENA-900: engine tests, panel check, skin, plugin build (native + arm32 + arm64 into build/sd88me - VST - GALENA-900/).
# ./build.sh test also runs the engine tests and the host test of the plugin (under ASan / UBSan).
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
mkdir -p build
CORE=../core
g++ -std=c++17 -O1 -I src $CORE/tools/dump_modules.cpp -o build/dump_modules && ./build/dump_modules > build/modules.txt
PYTHONPATH=$CORE/tools python3 tools/cards.py --check build/modules.txt
python3 $CORE/tools/make_skin.py
if [ "$1" = "test" ]; then
	g++ -std=c++17 -O2 -I src -I $CORE/src tests/engine_test.cpp -o build/engine_test && ./build/engine_test | tail -1
fi
python3 "$SDK/tools/build.py" . | tail -4
# the factory presets (with their cables, which the SDK's presets.json cannot carry), into the built folder
OUT="build/sd88me - VST - GALENA-900"
g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I $CORE/src -I tools $CORE/tools/gen_presets.cpp -o build/gen_presets -ldl
rm -rf "$OUT/Presets" && ./build/gen_presets build/native/galena-900.so "$OUT/Presets" | tail -1
if [ "$1" = "test" ]; then
	g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fPIC -shared -I "$SDK/framework" -I src -I $CORE/src src/GalenaPlugin.cpp -o build/galena_asan.so
	g++ -std=c++17 -g -fsanitize=address,undefined -I "$SDK/framework" -I src -I $CORE/src tests/plugin_test.cpp -o build/plugin_test -ldl
	rm -rf build/ptest && mkdir -p "build/ptest/VST2 Plugins/sd88me - VST - GALENA-900"
	cp -r "$OUT/Presets" "build/ptest/VST2 Plugins/sd88me - VST - GALENA-900/"
	MPC_PLUGIN_FOLDER="$PWD/build/ptest/VST2 Plugins/sd88me - VST - GALENA-900" ./build/plugin_test build/galena_asan.so build/rack.txt > build/plugin_test.log || { grep -v ^PASS build/plugin_test.log | tail -20; exit 1; }
	tail -1 build/plugin_test.log
fi
