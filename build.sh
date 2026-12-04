#!/bin/sh
# SYSM-100: engine tests, panel check, skin, plugin build (native + arm32 + arm64 into build/sd88me - VST - SYSM-100/).
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
mkdir -p build
g++ -std=c++17 -O1 -I src tools/dump_modules.cpp -o build/dump_modules && ./build/dump_modules > build/modules.txt
python3 tools/cards.py --check build/modules.txt
python3 tools/make_skin.py
if [ "$1" = "test" ]; then
	g++ -std=c++17 -O2 -I src tests/engine_test.cpp -o build/engine_test && ./build/engine_test | tail -1
fi
python3 "$SDK/tools/build.py" . | tail -4
if [ "$1" = "test" ]; then
	g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fPIC -shared -I "$SDK/framework" -I src src/CentumPlugin.cpp -o build/centum_asan.so
	g++ -std=c++17 -g -fsanitize=address,undefined -I "$SDK/framework" -I src tests/plugin_test.cpp -o build/plugin_test -ldl
	mkdir -p build/dump && ./build/plugin_test build/centum_asan.so build/dump | tail -1
fi
