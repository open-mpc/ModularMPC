#!/bin/sh
# Upstream sources at the tested commits, into build/ (never committed).
set -e
cd "$(dirname "$0")" && mkdir -p build/inc && cd build
get() { # dir url commit
	[ -d "$1" ] || { git init -q "$1" && git -C "$1" remote add origin "$2" && git -C "$1" fetch -q --depth 1 origin "$3" && git -C "$1" checkout -q FETCH_HEAD; }
}
get Rack https://github.com/VCVRack/Rack.git 061ccf63c1758599396ac1bb10d47345d9d34076
get Fundamental https://github.com/VCVRack/Fundamental.git ce3326407eb49ba188509b07912d58772b22e284
get jansson https://github.com/akheron/jansson.git 71c4e8ec215afa225ac20eed269a14963cd37b50
# speexdsp from its GitHub mirror (gitlab.xiph.org is often down; the commit is the same one, so the content is too), and a few tries for the others
DEPS="dep/nanovg dep/nanosvg dep/simde dep/glfw dep/speexdsp dep/filesystem dep/oui-blendish dep/osdialog dep/fuzzysearchdatabase dep/rtaudio dep/rtmidi dep/tinyexpr"
git -C Rack submodule init -q $DEPS
git -C Rack config submodule.dep/speexdsp.url https://github.com/xiph/speexdsp.git
for wait in 10 30 60 0; do
	git -C Rack submodule update -q --depth 1 $DEPS && break
	[ $wait = 0 ] && { echo "fetch.sh: some of Rack's parts could not be downloaded" >&2; exit 1; }
	sleep $wait
done
# (dep/pffft was on a Bitbucket workspace that no longer exists: our copy of the two files)
mkdir -p Rack/dep/pffft && cp ../vendor/pffft/pffft.c ../vendor/pffft/pffft.h Rack/dep/pffft/
cp jansson/src/jansson.h inc/
sed -e 's/@JSON_INLINE@/inline/' -e 's/@json_inline@/inline/' -e 's/@[a-zA-Z_]*@/1/g' jansson/src/jansson_config.h.in > inc/jansson_config.h
