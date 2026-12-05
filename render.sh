#!/bin/sh
# Blender renders of the panels and parts (Docker image analogspice-blender, as Jupe-6), then ./build.sh uses them.
#   ./render.sh [panels|parts|plugs|ui|all] [samples] [module ...]
set -e
cd "$(dirname "$0")"
mkdir -p build build/skin/render
g++ -std=c++17 -O1 -I src tools/dump_modules.cpp -o build/dump_modules && ./build/dump_modules > build/modules.txt
python3 tools/make_skin.py blender
what=${1:-all}; samples=${2:-48}
[ $# -ge 2 ] && shift 2 || shift $#
docker run --rm -u "$(id -u)" -e SCALE=1 -v "$PWD":/w analogspice-blender blender -b -P tools/blender/centum.py -- /w/build/skin/render "$what" "$samples" "$@" \
	| grep -E "done|Error|Traceback"
