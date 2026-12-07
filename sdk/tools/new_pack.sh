#!/bin/sh
# Start a pack of modules from the template.
#   sdk/tools/new_pack.sh <pack folder name> <FAMILY NAME> [author]
#   sdk/tools/new_pack.sh acid-bits "ACID BITS" "Your name"
# Makes ./<pack>/ at the repo's top (beside basics/ and sys-55/) with two working example modules renamed to your family; delete them
# or edit them into your own. Then: python3 sdk/tools/modcheck.py <pack>
set -e
[ $# -ge 2 ] || { sed -n 2,6p "$0"; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
PACK=$1 FAMILY=$2 AUTHOR=${3:-"Your name or handle"}
case "$PACK" in *[!a-z0-9-]* | "" | -*) echo "pack name: lowercase letters, digits and hyphens" >&2; exit 2 ;; esac
[ -e "$REPO/$PACK" ] && { echo "$PACK already exists" >&2; exit 1; }
# the id prefix and the C++ function: letters and digits of the pack name
ID=$(printf %s "$PACK" | tr -d '-')
FN=add$(printf %s "$ID" | sed 's/^./\U&/')
cp -r "$HERE/../template" "$REPO/$PACK"
rm -rf "$REPO/$PACK/build" "$REPO/$PACK/modules.lock"
cd "$REPO/$PACK"
for f in pack.json src/cm/entries.h tools/pack.py tools/cards.py; do
	sed -i -e "s/addExample/$FN/g" -e "s/\"example\./\"$ID./g" -e "s/\"pack\": \"example\"/\"pack\": \"$PACK\"/" \
	       -e "s/EXAMPLE/$FAMILY/g" -e "s/Your name or handle/$AUTHOR/" "$f"
done
cat > README.md <<R
# $FAMILY

Modules for ModularMPC. Check it: \`python3 sdk/tools/modcheck.py $PACK\` (the rules: sdk/docs/CONTRACT.md).
Preview the cards: \`python3 sdk/tools/preview_cards.py $PACK\`.

| Type | Id | What it is |
| --- | --- | --- |
R
echo "Created $PACK/. Next: python3 sdk/tools/modcheck.py $PACK --update-lock"
