#!/bin/sh
# BASICS: fetch the open-source modules, panel check, skin, plugin build (native + arm32 + arm64 into
# build/stage/pack/build/sd88me - VST - BASICS/). ./build.sh test also runs the host test.
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
CORE=$PWD/../core
RC=$CORE/rack-compat
$RC/fetch.sh
R=$RC/build/Rack
F=$RC/build/Fundamental/src
for m in VCO:VCO VCF:VCF ADSR:ADSR VCA_1:VCA-1; do # beside the originals, so that "plugin.hpp" is Fundamental's
	python3 -I $RC/strip.py ${m%:*} $F/${m#*:}.cpp $F/gen_${m%:*}.cpp
done
# The SDK builds a plugin folder's src/*.cpp with -I src only. So: a staged copy, with Rack's headers linked into src/ and a
# one-line source for everything upstream.
S=build/stage/pack
rm -rf build/stage && mkdir -p $S/src build/host
ln -s "$CORE" build/stage/core
cp -r src/. $S/src/
cp plugin.json $S/
for d in $R/include $R/dep/nanovg/src $R/dep/nanosvg/src $R/dep/simde $R/dep/glfw/include $R/dep/pffft $R/dep/speexdsp/include \
	$R/dep/filesystem/include $R/dep/oui-blendish $R/dep/osdialog $R/dep/fuzzysearchdatabase/src $R/dep/rtaudio $R/dep/rtmidi \
	$R/dep/tinyexpr $RC/build/inc $RC/stand-ins; do
	for e in $d/*; do
		case $e in *.h | *.hpp) ;; *) [ -d $e ] || continue ;; esac
		n=$S/src/$(basename $e)
		[ -e $n ] || ln -s $e $n
	done
done
ln -s $F $S/src/up
for f in rack/*.cpp; do cp $f $S/src/rk_$(basename $f); done
for f in engine/Module engine/ParamQuantity engine/PortInfo Quantity random string; do
	echo "#include \"$R/src/$f.cpp\"" > $S/src/rk_rack_$(basename $f).cpp
done
cp $RC/shim.cpp $S/src/rk_shim.cpp
{ echo 'extern "C" {'; cat $RC/stubs.c; echo '}'; } > $S/src/rk_stubs.cpp
# the same modules for the host's tools
for f in $S/src/rk_*.cpp; do
	echo "g++ -std=c++17 -O2 -fPIC -w -D_USE_MATH_DEFINES -ffunction-sections -I $S/src -c $f -o build/host/$(basename $f .cpp).o"
done | xargs -d '\n' -P 8 -I{} sh -c '{}'
rm -f build/librk.a && ar rcs build/librk.a build/host/*.o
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
