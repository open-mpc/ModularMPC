#!/bin/sh
# ModularMPC's own render: the bottom row (panels 48 strip); cards and parts come from the packs, and the studio theme draws the pages. Blender (Docker image analogspice-blender); run ./build.sh before (for build/modules.txt) and after.
#   ./render.sh [panels|parts|plugs|ui|all] [samples] [module ...]
set -e
cd "$(dirname "$0")"
mkdir -p build/skin/render
python3 ../core/tools/make_skin.py blender
[ $# -eq 0 ] && set -- panels 48 strip
what=$1; samples=${2:-48}
[ $# -ge 2 ] && shift 2 || shift $#
docker run --rm -u "$(id -u)" -e SCALE=1 -e PACK=/w/"$(basename "$PWD")" -v "$(dirname "$PWD")":/w analogspice-blender \
	blender -b -P /w/core/tools/blender/centum.py -- /w/"$(basename "$PWD")"/build/skin/render "$what" "$samples" "$@" | grep -E "done|Error|Traceback"
