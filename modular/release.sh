#!/bin/sh
# The beta zip: the ModularMPC plugin folder, the licence and notices, and the install steps.
#   ./build.sh test && ./release.sh 0.9.0-beta.1       -> ../dist/ModularMPC-<version>.zip (+ SHA256SUMS)
# Only ModularMPC ships: it holds every module. The series' own plugins (sys-100m, sys-55, basics) are older builds that have not been rebuilt since
# the shared core changed (tests/stale_check.sh), so they are left out until they are.
set -e
cd "$(dirname "$0")"
VER=${1:?usage: release.sh <version>, for example 0.9.0-beta.1}
SRC="build/stage/pack/build/OpenMPC - VST - ModularMPC"
[ -d "$SRC" ] || { echo "no build at $SRC: run ./build.sh test first" >&2; exit 1; }
[ -f "$SRC/VST/modularmpc-arm64.so" ] || { echo "no arm64 build in $SRC/VST" >&2; exit 1; }
DIST=../dist
NAME=ModularMPC-$VER
W=$(mktemp -d "${TMPDIR:-/var/tmp}/modularmpc-release.XXXXXX")
trap 'rm -rf "$W"' EXIT
mkdir -p "$W/$NAME/VST2 Plugins" "$DIST"
cp -r "$SRC" "$W/$NAME/VST2 Plugins/"
rm -f "$W/$NAME/VST2 Plugins/"*/modularmpc.log "$W/$NAME/VST2 Plugins/"*/modularmpc-stacks.txt
cp ../LICENSE ../NOTICE.md "$W/$NAME/"
cat > "$W/$NAME/INSTALL.txt" <<T
ModularMPC $VER (beta)
A modular synthesizer plugin for Akai MPC OS standalone devices.

NEEDS: MPC OS 3.10.1 or later, with Preferences > Enhancements (Beta) > Enable Enhancements and External Plugin Support turned on.
TESTED ON: MPC Live III. Other models are not tested yet.

INSTALL
1. Save your MPC project. A beta can misbehave; do not try it on work you have not saved.
2. Put the folder "OpenMPC - VST - ModularMPC" (inside "VST2 Plugins" in this zip) into the "VST2 Plugins" folder of the MPC's own drive,
   the folder MPC OS 3.10.1 scans for plugins. On a Live III that is /nvme/VST2 Plugins. Keep the folder as it is: its name, plugin.json, VST,
   Plugin Skins, Presets and Store belong together.
3. Restart the MPC.
4. On a track, choose ModularMPC as the instrument. The first time it opens with a small synth already patched: hold a pad.

IF YOU ADD OR REMOVE MODULES on the Modules page, press "Apply and re-skin", then remove ModularMPC from the track and add it again.
Each add of the plugin to a track uses memory until the MPC restarts: after many adds, restart the MPC.

REMOVE: delete the folder and restart the MPC.

LICENCE: AGPL-3.0-only (LICENSE). Third-party code and what is not under the AGPL: NOTICE.md. Source: https://github.com/sd88me/ModularMPC, at the tag v$VER.
T
(cd "$W" && python3 -m zipfile -c "$NAME.zip" "$NAME")
mv "$W/$NAME.zip" "$DIST/"
(cd "$DIST" && sha256sum "$NAME.zip" > SHA256SUMS && cat SHA256SUMS && ls -la "$NAME.zip" | awk '{print $5" bytes"}')
