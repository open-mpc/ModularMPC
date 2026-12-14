#!/usr/bin/env python3
"""ModularMPC's cards: every pack's.
    python3 tools/cards.py --check build/modules.txt"""
import sys
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check
from packs import PACKS, cards_of, theirs

CARDS = {}
for _p, _m in zip(PACKS, cards_of()):    # a name two packs share keeps the first pack's card, unless it is moved (packs.py)
    for _t, _c in theirs(_p, _m.CARDS).items():
        CARDS.setdefault(_t, _c)

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
