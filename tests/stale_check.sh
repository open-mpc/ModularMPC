#!/bin/sh
# Fails if the generated files committed in the repo are not what the skin generator writes now: rebuilds each plugin's skin step and
# compares layout.h, params.h, ModularMPC's store (store.json, screen.txt, layout.json, cells) and the packs' ABI stamp with git. Run it after a UI or core change, before committing.
#   tests/stale_check.sh        (about five minutes)
set -e
cd "$(dirname "$0")/.."
for d in sys-100m sys-55 modular; do
	echo "== $d"
	( cd "$d"
	  mkdir -p build
	  # (ModularMPC's build/modules.txt comes from its own build: run modular/build.sh once on a new checkout)
	  [ "$d" = modular ] || { g++ -std=c++17 -O1 -I src ../core/tools/dump_modules.cpp -o build/dump_modules && ./build/dump_modules > build/modules.txt; }
	  PYTHONPATH=../core/tools:tools python3 ../core/tools/make_skin.py > build/stale_skin.log 2>&1 || { tail -5 build/stale_skin.log; exit 1; } )
done
python3 core/tools/stamps.py > /dev/null
if ! git diff --quiet -- sys-100m/src/layout.h sys-100m/src/params.h sys-55/src/layout.h sys-55/src/params.h modular/src/layout.h modular/src/params.h modular/store core/src/cm/abi_stamp.h; then
	echo "STALE: regenerate and commit:"; git diff --stat -- '*/src/layout.h' '*/src/params.h' modular/store core/src/cm/abi_stamp.h; exit 1
fi
echo "generated files are current"
