"""What a card is made of: each function returns one item, placed in mm from the card's top left."""

NORMAL_DY = 5.7                  # mm below a jack: where the pill naming its normal sits

def J(name, x, y, label=None, big=False, lpos="above", normal=None):
    """normal: the source this input hears when no cable is in it (the name of the jack it is normalled to); the card prints it in a small pill under the jack."""
    j = dict(kind="jack", name=name, x=x, y=y, label=label, big=big, lpos=lpos)
    if normal:                   # (only when given: a card's picture is stamped from its items, so those that have none stay as they were)
        j["normal"] = normal
    return j
def S(name, x, y0, y1, label=None, scale="10"):
    return dict(kind="slider", name=name, x=x, y0=y0, y1=y1, label=label, scale=scale)
def K(name, x, y, d=14.0, label=None, marks=None, steps=None):
    return dict(kind="knob", name=name, x=x, y=y, d=d, label=label, marks=marks, steps=steps)
def W_(name, x, y, values, labels, orient="v", label=None):
    return dict(kind="switch", name=name, x=x, y=y, values=values, labels=labels, orient=orient, label=label)
def B(name, x, y, label=None, colour=(200, 30, 30)):
    return dict(kind="button", name=name, x=x, y=y, label=label, colour=colour)
def L(name, x, y, colour=(220, 30, 30)):
    return dict(kind="led", name=name, x=x, y=y, colour=colour)
def T(text, x, y, size=2.6, pill=False, align="c"):
    return dict(kind="text", text=text, x=x, y=y, size=size, pill=pill, align=align)
def R(x0, y0, x1, y1):     # a printed line (dividers, boxes are drawn as four)
    return dict(kind="line", x0=x0, y0=y0, x1=x1, y1=y1)
def A(*pts, head=True):   # a printed signal path
    return dict(kind="route", pts=pts, head=head)
def G(text, x, y, size=1.7):   # a boxed legend
    return dict(kind="tag", text=text, x=x, y=y, size=size)
def F(x0, y0, x1, y1):     # a printed box
    return dict(kind="frame", x0=x0, y0=y0, x1=x1, y1=y1)

# Parts the look draws on request (core/tools/cardparts.py; a pack may draw its own in the same flags' place):
def KL(name, x, y, d, marks, label=None):          # a knob with every option's name round it, the chosen one lit
    return dict(K(name, x, y, d, label, marks=marks, steps=len(marks)), lit=True)
def KEY(name, x, y, label=None, r=3.6):            # a push key: tap to switch on, tap to release (a tap-key, not a drag)
    return dict(W_(name, x, y, [0, 1], ["OFF", "ON"], label=label or name), btn=True, tap=True, r=r)
def CAP(name, x, y, within):                       # a gate cap set in the centre of the knob called `within`: tap to flip
    return dict(W_(name, x, y, [0, 1], ["OFF", "ON"]), within=within, tap=True)
def RING(name, x, y, colour=(220, 30, 30)):        # a lamp drawn as a ring round the knob it sits on
    return dict(L(name, x, y, colour), art="ring")
