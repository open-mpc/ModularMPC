#!/bin/sh
# ModularMPC: every pack's modules in one rack (native + arm32 + arm64 into build/stage/pack/build/OpenMPC - VST - ModularMPC/).
# ./build.sh test also runs the host test. The panels are the packs' own renders (their ./render.sh), copied.
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
EXTRA="sys-100m basics sys-55" WRAPS="../basics/rack/*.cpp"
. ../core/tools/stage.sh
g++ -std=c++17 -O1 -ffunction-sections -I src $CORE/tools/dump_modules.cpp build/librk.a -Wl,--gc-sections -o build/dump_modules
./build/dump_modules > build/modules.txt
PYTHONPATH=$CORE/tools python3 tools/cards.py --check build/modules.txt
mkdir -p build/skin/render
for p in sys-100m basics sys-55; do # their cards and the moving parts; not their bottom rows or interface pages (ModularMPC has its own)
	[ -d ../$p/build/skin/render ] && for f in ../$p/build/skin/render/*; do
		case $(basename $f) in bg_ui_* | bg_strip.png) ;; *) cp -u $f build/skin/render/ ;; esac
	done
done
python3 $CORE/tools/make_skin.py
cp src/params.h src/layout.h $S/src/
cp -r skins $S/skins
python3 "$SDK/tools/build.py" $S --define _USE_MATH_DEFINES > build/sdk.log 2>&1 || { grep -m20 -E "error|Error" build/sdk.log; exit 1; }
tail -4 build/sdk.log
OUT="$S/build/OpenMPC - VST - ModularMPC"
g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I $CORE/src -I tools $CORE/tools/gen_presets.cpp build/librk.a -ffunction-sections -Wl,--gc-sections -o build/gen_presets -ldl
SO=$(ls $S/build/native/*.so)
rm -rf "$OUT/Presets" && ./build/gen_presets $SO "$OUT/Presets" | tail -1
rm -rf "$OUT/Store" && cp -r store "$OUT/Store"     # what the plugin puts its skin together from, for another set of modules
if [ "$1" = "test" ]; then
	g++ -std=c++17 -O1 -I "$SDK/framework" -I src -I $CORE/src tests/plugin_test.cpp -o build/plugin_test -ldl
	mkdir -p build/dumps
	./build/plugin_test $SO "$OUT/Presets" build/dumps
	# a smaller set: its skin put together from the store, then the plugin with it
	I=build/itest; rm -rf $I && mkdir -p "$I/Plugin Skins" && cp -r skins/. "$I/Plugin Skins/"
	# (by the plugin's own composer, core/src/skin_compose.h, which core/tests/compose_check.sh holds to the Python one)
	sh $CORE/tests/compose_check.sh store | tail -3
	g++ -std=c++17 -O2 -I $CORE/src $CORE/tests/compose_test.cpp -o build/compose_test
	./build/compose_test store "$I/Plugin Skins" basics.keys basics.vco basics.vcf sysm100.110 sysm100.140s | tail -1
	g++ -std=c++17 -O1 -I $CORE/src $CORE/tests/manager_test.cpp -o build/manager_test && ./build/manager_test "$PWD/store" > build/manager_test.log || { grep -v ^PASS build/manager_test.log; exit 1; }
	tail -1 build/manager_test.log
	g++ -std=c++17 -O1 -I "$SDK/framework" -I src tests/install_test.cpp -o build/install_test -ldl
	./build/install_test $SO $I build/dumps/installed.txt > build/install_test.log || { grep -v ^PASS build/install_test.log; exit 1; }
	tail -1 build/install_test.log
	# the MODULES page: its filters, queue and apply, on a copy of the folder (apply rewrites its skin and rackset.txt)
	M=build/mtest; rm -rf $M && mkdir -p $M && cp -r store $M/Store && cp -r skins $M/"Plugin Skins"
	g++ -std=c++17 -O1 -I "$SDK/framework" -I src tests/modules_page_test.cpp -o build/modules_page_test -ldl
	./build/modules_page_test $SO $PWD/$M > build/modules_page_test.log || { grep -v ^PASS build/modules_page_test.log; exit 1; }
	tail -1 build/modules_page_test.log
	# undo and redo of cable changes (the ACTIONS menu's buttons)
	rm -rf $M && mkdir -p $M && cp -r store $M/Store && cp -r skins $M/"Plugin Skins"
	g++ -std=c++17 -O1 -I "$SDK/framework" -I src tests/undo_test.cpp -o build/undo_test -ldl
	./build/undo_test $SO $PWD/$M > build/undo_test.log || { grep -v ^PASS build/undo_test.log; exit 1; }
	tail -1 build/undo_test.log
	# starred presets
	g++ -std=c++17 -O1 -I $CORE/src $CORE/tests/preset_fav_test.cpp -o build/preset_fav_test && ./build/preset_fav_test > build/preset_fav_test.log || { grep -v ^PASS build/preset_fav_test.log; exit 1; }
	tail -1 build/preset_fav_test.log
	# the factory presets in the list
	g++ -std=c++17 -O1 -I $CORE/src $CORE/tests/preset_factory_test.cpp -o build/preset_factory_test && ./build/preset_factory_test > build/preset_factory_test.log || { grep -v ^PASS build/preset_factory_test.log; exit 1; }
	tail -1 build/preset_factory_test.log
	# the rack's guards: bad values, bypass, the meter
	g++ -std=c++17 -O1 -I $CORE/src/cm $CORE/tests/guard_test.cpp -o build/guard_test && ./build/guard_test > build/guard_test.log || { grep -v ^PASS build/guard_test.log; exit 1; }
	tail -1 build/guard_test.log
	# the signal probe
	rm -rf $M && mkdir -p $M && cp -r store $M/Store && cp -r skins $M/"Plugin Skins"
	g++ -std=c++17 -O1 -I "$SDK/framework" -I src tests/probe_test.cpp -o build/probe_test -ldl
	./build/probe_test $SO $PWD/$M > build/probe_test.log || { grep -v ^PASS build/probe_test.log; exit 1; }
	tail -1 build/probe_test.log
fi
