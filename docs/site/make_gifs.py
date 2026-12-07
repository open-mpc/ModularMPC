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

R1, R2, R3, R4 = ("Remote Screen 2026-12-07 21.13.26.mov", "Remote Screen 2026-12-07 21.14.18.mov",
                  "Remote Screen 2026-12-07 21.14.43.mov", "Remote Screen 2026-12-07 21.15.22.mov")
GIFS = {
    "drag-cable":  [(R1, 1.2, 5.6)],                                          # pick up a plug, drop it on a jack
    "patch-mode":  [(R1, 7.3, 9.9), (R1, 13.3, 15.9), (R1, 18.4, 20.6)],      # Actions > Patch mode, tap two jacks, back out
    "probe":       [(R1, 22.8, 29.9)],                                        # the probe panel reading each picked jack
    "scroll":      [(R2, 0.2, 5.8)],                                          # to the end of the rack and back
    "add-module":  [(R4, 4.6, 6.4), (R4, 11.4, 17.6)],                        # the picker, its family chips, a module added
    "scroll-wide": [(R4, 21.0, 28.5)],                                        # across a wide card
}

def make(name):
    pieces = GIFS[name]
    inputs, chains, tags = [], [], []
    for i, (f, a, b) in enumerate(pieces):
        inputs += ["-i", os.path.join(VIDS, f)]
        chains.append("[%d:v]trim=%g:%g,setpts=PTS-STARTPTS[v%d]" % (i, a, b, i))
        tags.append("[v%d]" % i)
    graph = ";".join(chains) + ";" + "".join(tags) + "concat=n=%d:v=1[c];" % len(pieces)
    graph += "[c]fps=%d,crop=1280:628:0:110,scale=%d:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" % (FPS, WIDTH)
    out = os.path.join(OUT, name + ".gif")
    subprocess.run([FFMPEG, "-hide_banner", "-loglevel", "error", "-y", *inputs, "-filter_complex", graph, "-loop", "0", out], check=True)
    print("%-12s %5.1f s  %4d KB" % (name, sum(b - a for _, a, b in pieces), os.path.getsize(out) // 1024))

if __name__ == "__main__":
    for n in (sys.argv[1:] or GIFS):
        make(n)
