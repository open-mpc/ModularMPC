#!/bin/sh
# ModularMPC's own renders: the interface pages (ui); cards and parts come from the packs. Blender (Docker image analogspice-blender); run ./build.sh before (for build/modules.txt) and after.
#   ./render.sh [panels|parts|plugs|ui|all] [samples] [module ...]
set -e
cd "$(dirname "$0")"
mkdir -p build/skin/render
python3 ../core/tools/make_skin.py blender
what=${1:-ui}; samples=${2:-48}
[ $# -ge 2 ] && shift 2 || shift $#
docker run --rm -u "$(id -u)" -e SCALE=1 -e PACK=/w/"$(basename "$PWD")" -v "$(dirname "$PWD")":/w analogspice-blender \
	blender -b -P /w/core/tools/blender/centum.py -- /w/"$(basename "$PWD")"/build/skin/render "$what" "$samples" "$@" | grep -E "done|Error|Traceback"
