"""Laying a card out on one grid of gaps, and checking that it is one.

A card with panels (plates behind a group of jacks, a section's plate) looks even when every panel is the same distance from its neighbours and from
the card's edge. Placing each panel by hand gives gaps that drift by a millimetre or two, and the eye finds them at once. So:

  Box     docks panels: cut a strip off one side of a box, the gap is taken for you.
              f = Box(W, H, margin=4.0, gap=2.5)         # the area inside the margin
              left = f.left(19.4)                        # a column; f is now what remains, after one gap
              top = f.top(12.0); bottom = f.bottom(12.0) # bands; the rest is f.box
  check_panels(panels, W, H)   what modcheck runs: panels that touch or overlap, gaps that differ, uneven insets and margins.

A panel is a box (x0, y0, x1, y1) in mm from the card's top left. A pack tells modcheck which boxes its cards draw by defining
`panels(items, width_mm)` in its tools/cards.py; without it the boxes are the jacks' `plate_box` and any item's `panel` key."""

class Box:
    def __init__(self, W, H, margin=4.0, gap=2.5):
        self.gap = gap
        self.x0, self.y0, self.x1, self.y1 = margin, margin, W - margin, H - margin
    @property
    def box(self):
        return (self.x0, self.y0, self.x1, self.y1)
    def left(self, w):
        b = (self.x0, self.y0, self.x0 + w, self.y1); self.x0 += w + self.gap; return b
    def right(self, w):
        b = (self.x1 - w, self.y0, self.x1, self.y1); self.x1 -= w + self.gap; return b
    def top(self, h):
        b = (self.x0, self.y0, self.x1, self.y0 + h); self.y0 += h + self.gap; return b
    def bottom(self, h):
        b = (self.x0, self.y1 - h, self.x1, self.y1); self.y1 -= h + self.gap; return b
    def copy(self):
        c = Box(0, 0, 0, self.gap); c.x0, c.y0, c.x1, c.y1 = self.x0, self.y0, self.x1, self.y1; return c

def inset(box, d):
    return (box[0] + d, box[1] + d, box[2] - d, box[3] - d)

def panels_of(items, width=None):
    """The default: every distinct plate_box on a jack and every item's own `panel` box."""
    out = []
    for i in items:
        for k in ("plate_box", "panel"):
            b = i.get(k)
            if b and tuple(b) not in out:
                out.append(tuple(b))
    return out

def _inside(a, b, e=0.01):          # a lies inside b
    return a[0] >= b[0] - e and a[1] >= b[1] - e and a[2] <= b[2] + e and a[3] <= b[3] + e

def check_panels(panels, W, H, near=8.0, touch=1.0, tol=0.3):
    """Findings as (message) strings. Panels inside one another (a plate on a section) are checked for an even inset; side by side, for gaps;
    the outermost ones, for margins. `near` is how far apart two panels may be and still be neighbours."""
    out, gaps = [], []
    P = [tuple(p) for p in panels]
    depth = {p: sum(1 for q in P if q != p and _inside(p, q)) for p in P}       # how many panels hold it: only panels of one level are neighbours
    for a in range(len(P)):
        for b in range(a + 1, len(P)):
            A, B = P[a], P[b]
            if _inside(A, B) or _inside(B, A) or depth[A] != depth[B]:
                continue
            ox, oy = min(A[2], B[2]) - max(A[0], B[0]), min(A[3], B[3]) - max(A[1], B[1])
            if ox > 0 and oy > 0:
                out.append("panels %s and %s overlap" % (_n(A), _n(B)))
            elif ox > tol and -near < oy <= 0:
                gaps.append((-oy, A, B))
            elif oy > tol and -near < ox <= 0:
                gaps.append((-ox, A, B))
    for g, A, B in gaps:
        if g < touch:
            out.append("panels %s and %s %s (%.1f mm apart)" % (_n(A), _n(B), "touch" if g < 0.05 else "almost touch", g))
    real = [g for g, _, _ in gaps if g >= touch]
    if real:
        mode = max(set(round(g, 1) for g in real), key=lambda v: sum(1 for g in real if abs(g - v) < 0.05))
        for g, A, B in gaps:
            if g >= touch and abs(g - mode) > tol:
                out.append("gap %.1f mm between panels %s and %s, the others are %.1f mm" % (g, _n(A), _n(B), mode))
    for A in P:                       # nested: the inset on the sides that are close should be the same
        for B in P:
            if A is not B and A != B and _inside(A, B):
                ins = [A[0] - B[0], A[1] - B[1], B[2] - A[2], B[3] - A[3]]
                close = [v for v in ins if v <= near]
                if len(close) > 1 and max(close) - min(close) > tol:
                    out.append("panel %s sits unevenly in %s (insets %s mm)" % (_n(A), _n(B), "/".join("%.1f" % v for v in ins)))
    outer = [p for p in P if not any(q != p and _inside(p, q) for q in P)]
    if outer:
        m = [min(p[0] for p in outer), min(p[1] for p in outer), W - max(p[2] for p in outer), H - max(p[3] for p in outer)]
        close = [v for v in m if v <= near]
        if len(close) > 1 and max(close) - min(close) > tol:
            out.append("margins to the card's edge differ (left/top/right/bottom %s mm)" % "/".join("%.1f" % v for v in m))
    return out

def _n(b):
    return "(%.0f,%.0f)-(%.0f,%.0f)" % b
