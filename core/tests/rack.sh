#!/bin/sh
# The combined rack's profile, from a pack's modules (run after the pack's ./build.sh): ../core/tests/rack.sh in the pack's folder.
# Checks that the parameter table does not depend on what is installed, then runs rack_test on the two builds.
set -e
CORE=$(cd "$(dirname "$0")/.." && pwd)
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
SRC=$(ls src/*.cpp)
all=$(sed -n 's/^I \([^|]*\)|.*/\1/p' build/modules.txt)
some=$(echo "$all" | grep -v -x -e 'sysm100.110' -e 'sysm100.112' | paste -sd, -) # all but two (SYS-100M's, for now)
for v in all some; do
	G=build/rack/$v
	if [ $v = all ]; then RACK_PROFILE=1 GEN=$G python3 "$CORE/tools/make_skin.py" | tail -1
	else RACK_PROFILE=1 GEN=$G INSTALLED=$some python3 "$CORE/tools/make_skin.py" | tail -1; fi
	g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fPIC -shared -I "$SDK/framework" -I $G/src -I src -I "$CORE/src" $SRC -o build/rack/$v.so
done
cmp build/rack/all/src/params.h build/rack/some/src/params.h && echo "PASS the same parameter table"
g++ -std=c++17 -g -fsanitize=address,undefined -I "$SDK/framework" -I build/rack/all/src "$CORE/tests/rack_test.cpp" -o build/rack/rack_test -ldl
./build/rack/rack_test build/rack/all.so build/rack/some.so
