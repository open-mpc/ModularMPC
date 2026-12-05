# A module's source without its widget (panel) code, plus a factory function.
import re, sys
name, src, out = sys.argv[1:]
text = open(src).read()
cut = re.search(r'^struct %s(VUKnob|Widget)\b' % name, text, re.M)
open(out, 'w').write(text[:cut.start()] + '\nrack::engine::Module* make_%s() { return new %s; }\n' % (name, name))
