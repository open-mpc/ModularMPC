#!/usr/bin/env python3
"""Find the mini-jacks in a straight-on 100M case photo: a dark hole inside a bright nut.
    find_jacks.py photo.jpg out.json [overlay.jpg]
Score = mean(ring) - mean(hole) by FFT correlation; local maxima above a threshold, 12 px apart."""
import json, sys
import numpy as np
from PIL import Image, ImageDraw

src, out = sys.argv[1], sys.argv[2]
im = Image.open(src).convert("L")
g = np.asarray(im, dtype=np.float32) / 255.0
H, W = g.shape

def kernel(r_hole, r_in, r_out, size=21):
    c = size // 2
    y, x = np.mgrid[-c:c + 1, -c:c + 1]
    d = np.hypot(x, y)
    k = np.zeros((size, size), np.float32)
    hole = d <= r_hole
    ring = (d >= r_in) & (d <= r_out)
    k[hole] = -1.0 / hole.sum()
    k[ring] = 1.0 / ring.sum()
    return k

def corr(img, k):
    kh, kw = k.shape
    P = np.zeros_like(img); P[:kh, :kw] = k[::-1, ::-1]
    r = np.real(np.fft.ifft2(np.fft.fft2(img) * np.fft.fft2(P)))
    return np.roll(np.roll(r, -(kh // 2), 0), -(kw // 2), 1)

best = None
for rh, ri, ro in [(3.0, 5.0, 7.0), (3.5, 5.5, 7.5), (4.0, 6.0, 8.5), (5.0, 7.0, 10.0)]:
    s = corr(g, kernel(rh, ri, ro, 25))
    best = s if best is None else np.maximum(best, s)
thr = float(sys.argv[4]) if len(sys.argv) > 4 else 0.30
pts = []
order = np.argsort(best, axis=None)[::-1]
taken = np.zeros_like(best, bool)
for idx in order[:20000]:
    y, x = divmod(int(idx), W)
    v = best[y, x]
    if v < thr:
        break
    if taken[max(0, y - 9):y + 10, max(0, x - 9):x + 10].any():
        continue
    taken[y, x] = True
    pts.append((x, y, round(float(v), 3)))
json.dump({"image": src, "size": [W, H], "jacks": pts}, open(out, "w"), indent=0)
print(len(pts), "jacks")
if len(sys.argv) > 3:
    ov = Image.open(src).convert("RGB"); d = ImageDraw.Draw(ov)
    for x, y, v in pts:
        d.ellipse((x - 9, y - 9, x + 9, y + 9), outline=(0, 255, 0), width=2)
    ov.save(sys.argv[3], quality=85)
