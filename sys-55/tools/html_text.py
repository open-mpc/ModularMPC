#!/usr/bin/env python3
"""Plain text of saved HTML pages (reference reading only): python3 -I tools/html_text.py page.html ..."""
import html.parser, re, sys

class T(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.out, self.skip = [], 0
    def handle_starttag(self, tag, a):
        if tag in ("script", "style"): self.skip += 1
        if tag in ("p", "br", "tr", "li", "h1", "h2", "h3", "div"): self.out.append("\n")
    def handle_endtag(self, tag):
        if tag in ("script", "style"): self.skip -= 1
    def handle_data(self, d):
        if not self.skip: self.out.append(d)

for f in sys.argv[1:]:
    t = T()
    t.feed(open(f, encoding="latin-1").read())
    print("=====", f)
    print(re.sub(r"\n\s*\n+", "\n", "".join(t.out)).strip())
