#!/bin/sh
# Blender renders (Docker image analogspice-blender): the bottom row, the empty case, and (once core/tools/blender/centum.py has the
# 3D studio route, "stparts") the cards and their moving parts. Run ./build.sh before (for build/modules.txt) and after.
#   ./render.sh [panels|stparts|parts|plugs|ui|all] [samples] [module ...]    (none: the panels, then the studio parts)
set -e
cd "$(dirname "$0")"
mkdir -p build/skin/render
python3 ../core/tools/make_skin.py blender
[ $# -eq 0 ] && { "$0" panels 48 && "$0" stparts 48; exit; }
what=$1; samples=${2:-48}
[ $# -ge 2 ] && shift 2 || shift $#
docker run --rm -u "$(id -u)" -e SCALE=1 -e PACK=/w/"$(basename "$PWD")" -v "$(dirname "$PWD")":/w analogspice-blender \
	blender -b -P /w/core/tools/blender/centum.py -- /w/"$(basename "$PWD")"/build/skin/render "$what" "$samples" "$@" | grep -E "done|Error|Traceback"
