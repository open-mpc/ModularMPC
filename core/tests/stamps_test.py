#!/usr/bin/env python3
"""core/tools/stamps.py: the screen stamp is the format number and the parameter table, nothing else; the tools' hash only has to match the recorded one."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import stamps
stamps.check_tools()                                            # the recorded digest is the tools' digest now
a = stamps.screen([("x", "knob")])
assert a == stamps.screen([("x", "knob")]), "stable"
assert a != stamps.screen([("x", "knob"), ("y", "knob")]), "the parameter table is part of it"
assert len(a) == 12
print("stamps_test: PASSED")
