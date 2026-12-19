#!/usr/bin/env python3
"""core/tools/panel_layout.py: docked panels are even; hand-placed ones are found out."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
from panel_layout import Box, check_panels, panels_of

W, H = 208.7, 122.17
f = Box(W, H)
left, top, bottom, rest = f.left(40), f.top(30), f.bottom(30), None
rest = f.box
assert check_panels([left, top, bottom, rest], W, H) == [], "docked panels must pass"
assert round(top[0] - left[2], 6) == 2.5 and round(rest[1] - top[3], 6) == 2.5

def found(panels, word):
    got = check_panels(panels, W, H)
    assert any(word in g for g in got), (word, got)

found([(4, 4, 100, 100), (100, 4, 200, 100)], "touch")                                   # side by side with no gap
found([(4, 4, 50, 100), (52.5, 4, 100, 100), (102.5, 4, 150, 100), (152, 4, 200, 100)], "gap 2.0")             # one gap of the three is different
found([(4, 4, 100, 100), (50, 50, 150, 150)], "overlap")
found([(4, 4, 100, 100), (6, 6, 96, 98)], "unevenly")                                   # a plate not centred in its panel
found([(6, 4, 100, 118), (102.5, 4, 202.7, 118)], "margins")                               # 6 left, 6 right, 4 top and bottom: fine; make them differ
assert check_panels([(4, 4, 100, 118), (102.5, 4, 204.7, 118)], W, H) == []
assert panels_of([dict(kind="jack", plate_box=(1, 2, 3, 4)), dict(kind="jack", plate_box=(1, 2, 3, 4)), dict(kind="text", panel=(5, 6, 7, 8))]) == [(1, 2, 3, 4), (5, 6, 7, 8)]
print("panel_layout_test: PASSED")
