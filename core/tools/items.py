"""What a card is made of: each function returns one item, placed in mm from the card's top left."""

def J(name, x, y, label=None, big=False, lpos="above"):
    return dict(kind="jack", name=name, x=x, y=y, label=label, big=big, lpos=lpos)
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
