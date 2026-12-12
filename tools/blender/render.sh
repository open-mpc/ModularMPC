#!/bin/sh
# Renders the cards and their parts into art/ (needs Docker with a Blender 4.2 image, BLENDER_IMAGE, and a clone of ModularMPC: MODULARMPC=...; the pictures are committed, so building the
# pack needs neither). tools/blender/render.sh [samples] [only a card or part ...]
set -e
here=$(cd "$(dirname "$0")/../.." && pwd); root=${MODULARMPC:-$(cd "$here/../modularmpc" && pwd)}; work="$here/build/blender"; mkdir -p "$work"
export PACK="$here" PYTHONPATH="$root/core/tools:$here/tools"
python3 "$here/tools/panel_look.py" job "$work"
gpu=""; [ -z "$NOGPU" ] && docker run --rm --gpus all --entrypoint true "${BLENDER_IMAGE:-analogspice-blender}" 2>/dev/null && gpu="--gpus all -e GPU=CUDA"      # (an NVIDIA card, if Docker can use one; NOGPU=1: don't)
docker run --rm $gpu -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$here/tools/blender:/s:ro" -v "$work:/w" "${BLENDER_IMAGE:-analogspice-blender}" \
    blender -b -noaudio -P /s/panel.py -- /w "$@" | grep -vE "^(Fra:|Saved|$| Time)" || true
python3 "$here/tools/panel_look.py" finish "$work"
