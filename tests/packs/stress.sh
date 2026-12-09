#!/bin/sh
# Build the stress packs and run the stress test, with the address and undefined-behaviour checkers on.
set -e
cd "$(dirname "$0")"
SDK=${SDK:-$HOME/mpc-plugin-builder-sdk-next}
ZIG=$(command -v zig || true)
[ -n "$ZIG" ] || ZIG="$SDK/.sdk-tools/zigenv/bin/python -m ziglang"
S=build/stress
export TMPDIR=${PACK_TMP:-/var/tmp}      # compilers need room: /tmp is often a small RAM disk
rm -rf $S && mkdir -p $S/nothing $S/mixed/Packs
SAN="-g -fsanitize=address,undefined -fno-sanitize-recover=undefined"
INC="-I ../../core/src/cm -I ."
python3 ../../core/tools/stamps.py > /dev/null
for n in 0 1 2 3 4 5 6 7 8 9 10 15; do
	mkdir -p $S/c$n/Packs
	g++ -std=c++17 -O1 $SAN -fPIC -shared -fvisibility=hidden $INC -DCASE=$n stress_pack.cpp -o $S/c$n/Packs/p-native.so &
done
wait
for n in 11 12 13 14; do mkdir -p $S/c$n/Packs; done
head -c 20000 /dev/urandom > $S/c11/Packs/p-native.so
head -c 3000 $S/c0/Packs/p-native.so > $S/c12/Packs/p-native.so
: > $S/c13/Packs/p-native.so
$ZIG c++ -target aarch64-linux-gnu.2.31 -std=c++17 -O2 -fPIC -shared -s $INC stress_pack.cpp -o $S/c14/Packs/p-native.so
cp $S/c11/Packs/p-native.so $S/mixed/Packs/a-broken-native.so
cp $S/c0/Packs/p-native.so $S/mixed/Packs/b-good-native.so
g++ -std=c++17 -O1 $SAN $INC stress_test.cpp -o $S/stress_test -ldl -pthread
UBSAN_OPTIONS=print_stacktrace=1 $S/stress_test "$PWD/$S"
