#!/usr/bin/env python3
"""Cuts the website's demo GIFs from screen recordings of the plugin on the device (vids/, not committed: 75 MB).
    FFMPEG=/path/to/ffmpeg python3 docs/site/make_gifs.py [name ...]
Each GIF is a list of (recording, start s, end s) pieces joined end to end (the long still stretches left out), cropped to the plugin page
(the recording is the device's 1280x800 screen: the page is y 110-738), scaled to WIDTH, and palette-optimised. Output: docs/site/shots/<name>.gif"""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
VIDS = os.path.join(HERE, "..", "..", "vids")
OUT = os.path.join(HERE, "shots")
FFMPEG = os.environ.get("FFMPEG", "ffmpeg")
WIDTH, FPS = 800, 8
WIDTHS = {"build-voice": 720, "controls": 720}      # the sharp full-screen source needs less to look the same

R6 = "Video Project 8.mp4"         # an edited full-screen capture (1920x1080, pillarboxed): a 900 Series voice built and patched; no sound on it
CROP = {R6: "1728:848:96:149"}     # the plugin page inside it (the others are the device's 1280x800 screen: 1280:628:0:110)
R5 = "Remote Screen 2026-12-07 21.32.22.mov"       # a rack built from SYS-100M and 900 Series modules, then patched across them
R1, R2, R3, R4 = ("Remote Screen 2026-12-07 21.13.26.mov", "Remote Screen 2026-12-07 21.14.18.mov",
                  "Remote Screen 2026-12-07 21.14.43.mov", "Remote Screen 2026-12-07 21.15.22.mov")
GIFS = {
    "drag-cable":  [(R5, 36.4, 42.6)],                                        # two cables dragged between SYS-100M and 900 Series modules
    "patch-mode":  [(R5, 44.8, 47.2), (R5, 48.8, 51.2), (R5, 52.4, 56.8)],    # Actions > Patch mode, a blue cable, a long green one across three modules
    "probe":       [(R1, 22.8, 29.9)],                                        # the probe panel reading each picked jack
    "scroll":      [(R2, 0.2, 5.8)],                                          # to the end of the rack and back
    "add-module":  [(R5, 28.6, 35.4)],                                        # the picker, SYS-100M then 900 Series chips, a 900 Series envelope added
    "scroll-swipe": [(R5, 55.7, 58.6)],                                       # a swipe across bare panel slides the rack
    "scroll-edge": [(R5, 63.2, 66.2)],                                        # a cable dragged to the screen edge: the rack runs under it
    "scroll-wide": [(R4, 21.0, 28.5)],                                        # across a wide card
    "build-voice": [(R6, 1.0, 2.8), (R6, 8.6, 10.2), (R6, 15.8, 17.6), (R6, 22.0, 23.4), (R6, 33.2, 37.2)],   # picker, oscillators and mixer in, two cables, filter, amplifier, envelope in
    "controls":    [(R6, 110.2, 116.0), (R6, 118.0, 124.6)],                  # touching the mixer's knobs; the MPC's Q-Link value overlay
}

def make(name):
    pieces = GIFS[name]
    inputs, chains, tags = [], [], []
    for i, (f, a, b) in enumerate(pieces):
        inputs += ["-i", os.path.join(VIDS, f)]
        chains.append("[%d:v]trim=%g:%g,setpts=PTS-STARTPTS[v%d]" % (i, a, b, i))
        tags.append("[v%d]" % i)
    graph = ";".join(chains) + ";" + "".join(tags) + "concat=n=%d:v=1[c];" % len(pieces)
    crop = CROP.get(pieces[0][0], "1280:628:0:110")
    graph += ("[c]fps=%d,crop=%s,scale=%d:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];"
              "[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle") % (FPS, crop, WIDTHS.get(name, WIDTH))
    out = os.path.join(OUT, name + ".gif")
    subprocess.run([FFMPEG, "-hide_banner", "-loglevel", "error", "-y", *inputs, "-filter_complex", graph, "-loop", "0", out], check=True)
    print("%-12s %5.1f s  %4d KB" % (name, sum(b - a for _, a, b in pieces), os.path.getsize(out) // 1024))

if __name__ == "__main__":
    for n in (sys.argv[1:] or GIFS):
        make(n)
