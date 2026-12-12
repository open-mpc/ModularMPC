#!/bin/sh
# The website: build it, and push the built files as the repository's gh-pages branch (https://open-mpc.github.io/modularmpc/).
# The packs already on the site stay (CI publishes the community ones: .github/workflows/publish.yml); those of dist/packs are added to them.
set -e
cd "$(dirname "$0")/../.."
URL=$(git remote get-url origin)
W=$(mktemp -d "${TMPDIR:-/var/tmp}/modularmpc-site.XXXXXX")
trap 'rm -rf "$W"' EXIT
git clone -q --depth 1 -b gh-pages "$URL" "$W/old"
WAS=$(git -C "$W/old" rev-parse HEAD)
mkdir "$W/new"
python3 docs/site/build_site.py "$W/new"
[ -d "$W/old/packs" ] && cp -r "$W/old/packs" "$W/new/packs"
# the packs' catalogs (modular/release.sh writes dist/packs/<abi>-<screen>/): the plugin fetches packs/<abi>-<screen>/catalog.json
[ -d dist/packs ] && python3 core/tools/publish_packs.py merge --site "$W/new" --new dist/packs
touch "$W/new/.nojekyll"
cd "$W/new"
git init -q -b gh-pages
git add -A
git commit -qm "Website, built from the source branch"
git push -q --force-with-lease="gh-pages:$WAS" "$URL" gh-pages      # (refused if CI published something meanwhile: run it again)
echo "published"
