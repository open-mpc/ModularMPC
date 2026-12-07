#!/usr/bin/env python3
"""ModularMPC's website: static HTML from the data the plugins are built from, so the site and the Modules page list the same modules.
    python3 docs/site/build_site.py [out dir]        (default docs/site/out, not committed)
Reads modular/store/store.json (names, sentences, widths, jacks, controls, families, types) and the card pictures the skin build writes
(modular/skins/card_*.png: run modular/build.sh first). Plain HTML and one small script (the listing's filter); fonts are the plugins' (SIL OFL).
Pages: index, modules/ (the listing and a page per module), features, manual, sdk (the module kit). The manual and features texts are in pages/*.html."""
import html, json, os, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(HERE, "out")
STORE = os.path.join(ROOT, "modular", "store", "store.json")
SKINS = os.path.join(ROOT, "modular", "skins")
FONTS = os.path.join(ROOT, "core", "tools", "fonts")
NAME = "ModularMPC"
TYPES = ("oscillators", "filters", "amplifiers", "envelopes", "modulators", "utilities", "sequencers", "effects")
TYPE_COLOUR = {"oscillators": "#f2c230", "filters": "#4fc36b", "amplifiers": "#4a9be8", "envelopes": "#f08a34", "modulators": "#a878e0",
               "utilities": "#9aa0a8", "sequencers": "#e86ea8", "effects": "#35c6d0"}
FAMILY_COLOUR = {"SYS-100M": "#d62828", "SYS-55": "#ec6028", "BASICS": "#a0a0a6"}

CSS = """
@font-face{font-family:'Titillium Web';font-weight:400;src:url(%(r)sfonts/TitilliumWeb-Regular.ttf)}
@font-face{font-family:'Titillium Web';font-weight:600;src:url(%(r)sfonts/TitilliumWeb-SemiBold.ttf)}
@font-face{font-family:'Titillium Web';font-weight:700;src:url(%(r)sfonts/TitilliumWeb-Bold.ttf)}
:root{--bg:#1e1d1e;--panel:#262527;--raised:#373639;--line:#4a494e;--text:#f5f5f7;--muted:#8c8b93;--accent:#d31145}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:400 17px/1.55 'Titillium Web',system-ui,sans-serif}
a{color:var(--text)}a:hover{color:var(--accent)}
header.site{border-bottom:1px solid var(--line);padding:0 24px}header.site div{max-width:1120px;margin:0 auto;display:flex;align-items:center;gap:28px;height:64px}
header.site .brand{font-weight:700;font-size:22px;text-decoration:none;display:flex;align-items:center;gap:12px}
header.site .brand:before{content:'';width:4px;height:24px;border-radius:2px;background:var(--accent)}
header.site nav a{text-decoration:none;color:var(--muted);margin-right:22px;font-weight:600}header.site nav a:hover,header.site nav a.on{color:var(--text)}
main{max-width:1120px;margin:0 auto;padding:36px 24px 80px}h1{font-size:40px;line-height:1.15;margin:0 0 12px;font-weight:700}h2{font-size:26px;margin:40px 0 12px;font-weight:600}h3{font-size:18px;margin:24px 0 6px}
.lead{font-size:21px;color:#d6d6da;max-width:760px}.muted{color:var(--muted)}
.card{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:20px}
.grid{display:grid;gap:16px;grid-template-columns:repeat(auto-fill,minmax(240px,1fr))}
.mod{display:block;text-decoration:none;color:inherit}.mod:hover{border-color:var(--accent)}.mod img{display:block;width:100%%;height:170px;object-fit:contain;background:#141314;border-radius:8px;margin-bottom:12px}
.mod .t{font-weight:600}.mod .s{color:var(--muted);font-size:14px}
.chip{display:inline-block;border:1px solid var(--line);border-radius:999px;padding:3px 12px;margin:0 6px 6px 0;font-size:14px;color:#d6d6da;background:none;cursor:pointer;font-family:inherit}
.chip.on{background:#3c1022;border-color:var(--accent);color:var(--text)}.sq{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:7px}
.filters{margin:18px 0 22px}.filters input{background:#141314;border:1px solid var(--line);border-radius:9px;color:var(--text);padding:9px 14px;font:inherit;width:320px;max-width:100%%;margin-bottom:12px}
.two{display:grid;gap:32px;grid-template-columns:minmax(0,340px) 1fr}@media(max-width:760px){.two{grid-template-columns:1fr}}
.two img{width:100%%;background:#141314;border-radius:10px;border:1px solid var(--line)}
dl{margin:0}dt{color:var(--muted);font-weight:600;font-size:14px;margin-top:14px;text-transform:uppercase;letter-spacing:.04em}dd{margin:2px 0 0}
figure{margin:18px 0}figure img{display:block;max-width:100%%;border:1px solid var(--line);border-radius:10px;background:#000}figcaption{color:#d2d2d8;font-size:15.5px;line-height:1.45;margin-top:8px}
.hero{display:grid;grid-template-columns:1fr 1.3fr;gap:46px;align-items:center;padding:28px 0 6px}.hero h1{font-size:50px;line-height:1.07;margin:0 0 16px}.hero .lead{margin:0}.hero .cta{margin-top:28px;display:flex;gap:14px;flex-wrap:wrap}.btn{display:inline-block;padding:11px 22px;border-radius:10px;border:1px solid var(--line);text-decoration:none;font-weight:600;color:var(--text)}.btn:hover{border-color:var(--text);color:var(--text)}.btn.primary{background:var(--accent);border-color:var(--accent)}.hero img{display:block;width:100%%;border-radius:12px;border:1px solid var(--line)}
.feat{display:grid;grid-template-columns:1fr 1.3fr;gap:46px;align-items:center;margin:64px 0}.feat.flip .txt{order:2}.feat h2{margin:0 0 10px}.feat p{margin:0 0 12px;color:#dcdce0}.feat img{display:block;width:100%%;border-radius:10px;border:1px solid var(--line);background:#000}
ul.cols{columns:2;column-gap:40px;margin:8px 0 0;padding-left:18px}ul.cols li{break-inside:avoid;margin:0 0 4px}.meta{display:flex;gap:34px;flex-wrap:wrap;margin:18px 0 8px}.meta dt{margin-top:0}
@media(max-width:860px){.hero,.feat{grid-template-columns:1fr}.feat.flip .txt{order:0}.hero h1{font-size:38px}ul.cols{columns:1}}
pre{background:#141314;border:1px solid var(--line);border-radius:10px;padding:14px 16px;overflow-x:auto;font:13px/1.5 ui-monospace,Menlo,Consolas,monospace;color:#d6d6da}table.t{border-collapse:collapse;width:100%%;margin:14px 0}table.t td{border-top:1px solid var(--line);padding:10px 12px;vertical-align:top}table.t td:first-child{white-space:nowrap;width:1%%;padding-right:22px}code{font:14px ui-monospace,Menlo,Consolas,monospace;background:#141314;padding:1px 6px;border-radius:5px}
.shot{border:1px dashed var(--line);border-radius:10px;color:var(--muted);padding:60px 20px;text-align:center;margin:14px 0}
footer{border-top:1px solid var(--line);color:var(--muted);padding:24px;text-align:center;font-size:14px}
"""

def esc(s):
    return html.escape(str(s), quote=True)

def page(title, body, root, nav=""):
    links = [("Features", "features.html"), ("Modules", "modules/"), ("Manual", "manual/"), ("Build", "sdk.html")]
    body = body.replace("{{r}}", root)    # (pages say {{r}} for the way back to the top of the site)
    nav_html = "".join('<a href="%s%s"%s>%s</a>' % (root, u, ' class="on"' if n == nav else "", n) for n, u in links)
    return ('<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
            '<title>%s</title><link rel="stylesheet" href="%sstyle.css"></head><body><header class="site"><div><a class="brand" href="%s">%s</a><nav>%s</nav></div></header>'
            '<main>%s</main><footer>%s: a modular synthesizer for MPC. A community project under OpenMPC.</footer></body></html>'
            % (esc(title), root, root or "./", NAME, nav_html, body, NAME))

def slug(t):
    return "".join(c if c.isalnum() else "-" for c in t.lower()).strip("-")

def load():
    S = json.load(open(STORE))
    mods = []
    for t in S["order"]:
        m = dict(S["picker"]["modules"][t])
        m["type"] = t
        m["slug"] = m["id"].replace(".", "-")
        mods.append(m)
    return mods

def card_image(slug, t, dest):
    """The card as the plugin shows it, with its knobs and faders (docs/site/cards/<slug>.jpg from tools/make_cards.py), else the bare panel."""
    from PIL import Image
    src = os.path.join(HERE, "cards", slug + ".jpg")
    if os.path.exists(src):
        shutil.copy(src, dest)
        return True
    name = "card_%s.png" % t.lower().replace("-", "").replace(" ", "")
    src = os.path.join(SKINS, name)
    if not os.path.exists(src):
        return False
    im = Image.open(src).convert("RGB")
    k = min(1.0, 720 / max(im.width, im.height))
    im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS).save(dest, quality=88)
    return True

def units(u):
    return ("%g unit" % u) + ("" if u == 1 else "s")

def listing(mods, root):
    fams = list(dict.fromkeys(m["family"] for m in mods))
    chips = '<button class="chip on" data-f="family" data-v="">All series</button>' + "".join(
        '<button class="chip" data-f="family" data-v="%s"><span class="sq" style="background:%s"></span>%s</button>' % (esc(f), FAMILY_COLOUR.get(f, "#999"), esc(f)) for f in fams)
    tchips = '<button class="chip on" data-f="type" data-v="">All types</button>' + "".join(
        '<button class="chip" data-f="type" data-v="%s"><span class="sq" style="background:%s"></span>%s</button>' % (t, TYPE_COLOUR[t], t.capitalize()) for t in TYPES)
    cards = []
    for m in mods:
        cats = m["categories"]
        cards.append('<a class="card mod" href="%s.html" data-family="%s" data-types="%s" data-text="%s"><img src="%simg/cards/%s.jpg" alt="" loading="lazy">'
                     '<div class="t">%s - %s</div><div class="s">%s / %s</div></a>' % (
                         esc(m["slug"]), esc(m["family"]), " ".join(cats), esc((m["type"] + " " + m["name"] + " " + m["sentence"]).lower()), root, esc(m["slug"]),
                         esc(m["type"]), esc(sentence_case(m["name"])), esc(m["family"]), esc(cats[0].capitalize() if cats else "")))
    body = ('<h1>Modules</h1><p class="lead">%d modules in %d series: circuit models of the System-100M and of the SYS-55 series, and a set of open-source modules.'
            ' Anyone can add more with the <a href="../sdk.html">SDK</a>.</p><div class="filters"><input id="q" placeholder="Search modules">%s<br>%s</div><div class="grid" id="grid">%s</div>'
            '<script>(function(){var s={family:"",type:"",q:""};function go(){document.querySelectorAll("#grid .mod").forEach(function(e){'
            'var ok=(!s.family||e.dataset.family==s.family)&&(!s.type||(" "+e.dataset.types+" ").indexOf(" "+s.type+" ")>=0)&&(!s.q||e.dataset.text.indexOf(s.q)>=0);'
            'e.style.display=ok?"":"none"})}document.querySelectorAll(".chip").forEach(function(b){b.onclick=function(){'
            'document.querySelectorAll(".chip[data-f="+b.dataset.f+"]").forEach(function(x){x.classList.remove("on")});b.classList.add("on");s[b.dataset.f]=b.dataset.v;go()}});'
            'document.getElementById("q").oninput=function(){s.q=this.value.toLowerCase();go()}})();</script>') % (len(mods), len(fams), chips, tchips, "".join(cards))
    return page("Modules - " + NAME, body, root, "Modules")

# Names of controls and jacks, in the engine's capitals, as plain sentence case for the module pages.
ACRONYMS = {"VCO", "VCF", "VCA", "LFO", "CV", "EQ", "HPF", "LPF", "FM", "MIDI", "ADSR", "PWM", "PW", "MPC", "S&H", "DC", "AC"}
WORDS = {"SIG": "signal", "FREQ": "frequency", "RES": "resonance", "DEC": "decay", "ATT": "attack", "REL": "release", "SUS": "sustain", "OSC": "oscillator",
         "TRIG": "trigger", "KYBD": "keyboard", "EXT": "external", "MULT": "multiple", "SIN": "sine", "TRI": "triangle", "SQR": "square", "INV": "inverted",
         "ENV": "envelope", "HZ": "Hz", "V/OCT": "V/oct", "MPX": "multiplex", "RETRIG": "retrigger", "REGEN": "regeneration"}

def sentence_case(name):
    toks = name.replace("NON INV", "NON-INVERTED").split(" ")
    out = []
    for i, t in enumerate(toks):
        base = t
        if "-" in t and t.split("-")[0] in ("CH", "ENV") and t.split("-")[1].isdigit():
            w = {"CH": "channel", "ENV": "envelope"}[t.split("-")[0]] + " " + t.split("-")[1]
        elif t in ACRONYMS:
            w = t
        elif t in WORDS:
            w = WORDS[t]
        elif len(t) == 1 and t.isalpha():
            w = t                                   # a letter that names a half (A, B) or a row
        elif any(ch.isdigit() for ch in t) and any(ch.isalpha() for ch in t) and t[0].isalpha():
            w = t                                   # T1, CP3A: a name, not a word
        elif t[:1] in "+-" and any(ch.isdigit() for ch in t):
            w = t
        else:
            w = t.lower()
        out.append(w)
    s = " ".join(out)
    return s[:1].upper() + s[1:]

def detail(m, root):
    def items(title, v):
        lis = "".join("<li>%s</li>" % esc(sentence_case(x)) for x in v) if v else "<li>None</li>"
        return '<h3>%s <span class="muted">(%d)</span></h3><ul class="cols">%s</ul>' % (title, len(v), lis)
    body = ('<p><a href="./">&larr; All modules</a></p><div class="two"><img src="%simg/cards/%s.jpg" alt="%s card"><div><h1>%s - %s</h1><p class="lead">%s</p>'
            '<dl class="meta"><div><dt>Series</dt><dd>%s</dd></div><div><dt>Type</dt><dd>%s</dd></div><div><dt>Width</dt><dd>%s</dd></div></dl></div></div>%s%s%s'
            % (root, esc(m["slug"]), esc(m["type"]), esc(m["type"]), esc(sentence_case(m["name"])), esc(m["sentence"]), esc(m["family"]),
               esc(", ".join(c.capitalize() for c in m["categories"])), units(m["units"]),
               items("Controls", m["controls"]), items("Inputs", m["inputs"]), items("Outputs", m["outputs"])))
    return page("%s - %s" % (m["type"], sentence_case(m["name"])), body, root, "Modules")

def home(mods):
    n, k = len(mods), len(dict.fromkeys(m["family"] for m in mods))
    def feat(title, text, img, link, href, flip=False):
        return ('<section class="feat%s"><div class="txt"><h2>%s</h2><p>%s</p><a href="%s">%s</a></div><img src="img/shots/%s" alt="%s" loading="lazy"></section>'
                % (" flip" if flip else "", title, text, href, link, img, esc(title)))
    body = ('<section class="hero"><div><h1>A modular synthesizer for your MPC</h1>'
            '<p class="lead">Build sounds by patching modules together with cables, right on the touchscreen. The modules come from a community, and anyone can write one with the SDK.</p>'
            '<div class="cta"><a class="btn primary" href="#features">See what it does</a><a class="btn" href="sdk.html">Write a module</a></div></div>'
            '<img src="img/shots/patched-rack.png" alt="A patched voice in Patch Mode"></section>'
            '<div id="features">'
            + feat("Patch it like hardware", "Drag a plug from one jack to another, or tap two jacks. Every cable is drawn in full with a number at each end, and the jacks a cable can reach light up while you hold it. Undo and redo are one tap away.",
                   "drag-cable.gif", "More on patching", "features.html#drag")
            + feat("Series from classic systems", "The System-100M and SYS-55 series sit in the same rack and patch together. Cables carry real volts, so a signal arrives at the level it would on the hardware.",
                   "rack-sys100m.png", "Browse the modules", "modules/", True)
            + feat("Add what you need", "Tap an empty place in the rack, pick a series, then pick a module. The Modules page lists all %d and keeps count of the module types you have installed." % n,
                   "add-module.gif", "More on adding modules", "features.html#add")
            + feat("Play it", "Touch a module and the MPC's Q-Links take over its main controls. Presets save the whole rack, and the factory presets are a quick way to start.",
                   "controls.gif", "More on controls", "features.html#controls", True)
            + feat("Open to everyone", "ModularMPC is a community project. The SDK has a template, a short rulebook that keeps every module consistent with the rest, and a checker you run on your own computer. Write a module, check it, send it in, and it joins the rack for everyone.",
                   "sdk-cards.png", "Open the SDK", "sdk.html")
            + '</div>')
    return page(NAME, body, "")

def static_page(name, title, root, nav):
    src = os.path.join(HERE, "pages", name)
    body = open(src).read() if os.path.exists(src) else "<h1>%s</h1><p class='muted'>To come.</p>" % esc(title)
    return page(title + " - " + NAME, body, root, nav)

def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write(text)

def main():
    mods = load()
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(os.path.join(OUT, "img", "cards"))
    os.makedirs(os.path.join(OUT, "fonts"))
    shots = os.path.join(HERE, "shots")      # the screenshots and demos from capture.py (the plugin's own page, nothing of the MPC's)
    if os.path.isdir(shots):
        shutil.copytree(shots, os.path.join(OUT, "img", "shots"))
    for w in ("Regular", "SemiBold", "Bold"):
        shutil.copy(os.path.join(FONTS, "TitilliumWeb-%s.ttf" % w), os.path.join(OUT, "fonts"))
    shutil.copy(os.path.join(FONTS, "OFL-TitilliumWeb.txt"), os.path.join(OUT, "fonts"))
    write(os.path.join(OUT, "style.css"), CSS % {"r": ""})        # one stylesheet: its fonts are relative to it
    missing = []
    for m in mods:
        if not card_image(m["slug"], m["type"], os.path.join(OUT, "img", "cards", m["slug"] + ".jpg")):
            missing.append(m["type"])
    write(os.path.join(OUT, "index.html"), home(mods))
    write(os.path.join(OUT, "modules", "index.html"), listing(mods, "../"))
    for m in mods:
        write(os.path.join(OUT, "modules", m["slug"] + ".html"), detail(m, "../"))
    write(os.path.join(OUT, "features.html"), static_page("features.html", "Features", "", "Features"))
    write(os.path.join(OUT, "sdk.html"), static_page("sdk.html", "Build modules", "", "Build"))
    chapters = []
    for f in sorted(os.listdir(os.path.join(HERE, "pages"))):
        if f.startswith("manual-"):
            h = open(os.path.join(HERE, "pages", f)).read()
            title = h[h.index("<h1>") + 4:h.index("</h1>")]
            out = f[len("manual-"):].split("-", 1)[1]
            chapters.append((title, out))
            write(os.path.join(OUT, "manual", out), page(title + " - " + NAME, '<p><a href="./">&larr; Manual</a></p>' + h, "../", "Manual"))
    toc = "<h2>Chapters</h2><ul>" + "".join('<li><a href="%s">%s</a></li>' % (o, esc(t)) for t, o in chapters) + "</ul>"
    write(os.path.join(OUT, "manual", "index.html"), page("Manual - " + NAME, open(os.path.join(HERE, "pages", "manual.html")).read() + toc, "../", "Manual"))
    print("site: %d modules -> %s%s" % (len(mods), OUT, ("; no card picture for " + ", ".join(missing)) if missing else ""))

main()
