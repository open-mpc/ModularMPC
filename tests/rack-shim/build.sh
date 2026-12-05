#!/bin/sh
# ./build.sh [x64|arm64|arm32 ...]: the benchmark in build/bench-<arch> (needs zig; run ./fetch.sh first).
set -e
cd "$(dirname "$0")"
ZIG=${ZIG:-zig}
./fetch.sh
R=build/Rack
INC="-Istand-ins -Ibuild/inc -I$R/include -I../../sysm-100/src"
for d in nanovg/src nanosvg/src simde glfw/include pffft speexdsp/include filesystem/include oui-blendish osdialog fuzzysearchdatabase/src rtaudio rtmidi tinyexpr; do
	INC="$INC -I$R/dep/$d"
done
mkdir -p build/gen
for m in VCO:VCO VCF:VCF ADSR:ADSR VCA_1:VCA-1; do # beside the originals, so that "plugin.hpp" is Fundamental's
	python3 -I strip.py ${m%:*} build/Fundamental/src/${m#*:}.cpp build/Fundamental/src/gen_${m%:*}.cpp
done
for a in ${@:-x64 arm64 arm32}; do
	case $a in
	x64) T="-target x86_64-linux-gnu.2.31" ;;
	arm64) T="-target aarch64-linux-gnu.2.31" ;;
	arm32) T="-target arm-linux-gnueabihf.2.31 -mcpu=cortex_a17" ;;
	esac
	$ZIG cc $T -O2 -c stubs.c -o build/gen/stubs-$a.o
	$ZIG c++ $T -std=c++17 -O3 -DNDEBUG -funsafe-math-optimizations -D_USE_MATH_DEFINES -ffunction-sections -fdata-sections -w $INC \
		bench.cpp shim.cpp build/Fundamental/src/gen_*.cpp $R/src/engine/Module.cpp $R/src/engine/ParamQuantity.cpp \
		$R/src/engine/PortInfo.cpp $R/src/Quantity.cpp $R/src/random.cpp $R/src/string.cpp build/gen/stubs-$a.o \
		-Wl,--gc-sections -o build/bench-$a
	echo build/bench-$a
done
