#!/bin/sh
# The website: build it, and push the built files as the repository's gh-pages branch (https://open-mpc.github.io/modularmpc/).
set -e
cd "$(dirname "$0")/../.."
URL=$(git remote get-url origin)
W=$(mktemp -d "${TMPDIR:-/var/tmp}/modularmpc-site.XXXXXX")
trap 'rm -rf "$W"' EXIT
python3 docs/site/build_site.py "$W"
# the packs' catalogs (modular/release.sh writes dist/packs/<abi>-<screen>/): the plugin fetches packs/<abi>-<screen>/catalog.json
[ -d dist/packs ] && cp -r dist/packs "$W/packs"
touch "$W/.nojekyll"
cd "$W"
git init -q -b gh-pages
git add -A
git commit -qm "Website, built from the source branch"
git push -qf "$URL" gh-pages
echo "published"
