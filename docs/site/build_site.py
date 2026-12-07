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
FAMILY_COLOUR = {"SYS-M100": "#d62828", "SYS-55": "#ec6028", "BASICS": "#a0a0a6"}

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
figure{margin:18px 0}figure img{display:block;max-width:100%%;border:1px solid var(--line);border-radius:10px;background:#000}figcaption{color:var(--muted);font-size:14px;margin-top:6px}
pre{background:#141314;border:1px solid var(--line);border-radius:10px;padding:14px 16px;overflow-x:auto;font:13px/1.5 ui-monospace,Menlo,Consolas,monospace;color:#d6d6da}table.t{border-collapse:collapse;width:100%%;margin:14px 0}table.t td{border-top:1px solid var(--line);padding:10px 12px;vertical-align:top}table.t td:first-child{white-space:nowrap;width:1%%;padding-right:22px}code{font:14px ui-monospace,Menlo,Consolas,monospace;background:#141314;padding:1px 6px;border-radius:5px}
.shot{border:1px dashed var(--line);border-radius:10px;color:var(--muted);padding:60px 20px;text-align:center;margin:14px 0}
footer{border-top:1px solid var(--line);color:var(--muted);padding:24px;text-align:center;font-size:14px}
"""

def esc(s):
    return html.escape(str(s), quote=True)

def page(title, body, root, nav=""):
    links = [("Modules", "modules/"), ("Features", "features.html"), ("Manual", "manual/"), ("Build", "sdk.html")]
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

def card_image(t, dest):
    from PIL import Image
    name = "card_%s.png" % t.lower().replace("-", "").replace(" ", "")
    src = os.path.join(SKINS, name)
    if not os.path.exists(src):
        return False
    im = Image.open(src).convert("RGBA")
    k = min(1.0, 520 / max(im.width, im.height))
    im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS).save(dest, optimize=True)
    return True

def units(u):
    return ("%g unit" % u) + ("" if u == 1 else "s")

def listing(mods, root):
    fams = list(dict.fromkeys(m["family"] for m in mods))
    chips = '<button class="chip on" data-f="family" data-v="">All families</button>' + "".join(
        '<button class="chip" data-f="family" data-v="%s"><span class="sq" style="background:%s"></span>%s</button>' % (esc(f), FAMILY_COLOUR.get(f, "#999"), esc(f)) for f in fams)
    tchips = '<button class="chip on" data-f="type" data-v="">All types</button>' + "".join(
        '<button class="chip" data-f="type" data-v="%s"><span class="sq" style="background:%s"></span>%s</button>' % (t, TYPE_COLOUR[t], t.capitalize()) for t in TYPES)
    cards = []
    for m in mods:
        cats = m["categories"]
        cards.append('<a class="card mod" href="%s.html" data-family="%s" data-types="%s" data-text="%s"><img src="%simg/cards/%s.png" alt="" loading="lazy">'
                     '<div class="t">%s - %s</div><div class="s">%s / %s</div></a>' % (
                         esc(m["slug"]), esc(m["family"]), " ".join(cats), esc((m["type"] + " " + m["name"] + " " + m["sentence"]).lower()), root, esc(m["slug"]),
                         esc(m["type"]), esc(m["name"]), esc(m["family"]), esc(cats[0].capitalize() if cats else "")))
    body = ('<h1>Modules</h1><p class="lead">%d modules in %d families. Every one is a circuit model: what it does, what it is modelled on, and what is'
            ' not.</p><div class="filters"><input id="q" placeholder="Search modules">%s<br>%s</div><div class="grid" id="grid">%s</div>'
            '<script>(function(){var s={family:"",type:"",q:""};function go(){document.querySelectorAll("#grid .mod").forEach(function(e){'
            'var ok=(!s.family||e.dataset.family==s.family)&&(!s.type||(" "+e.dataset.types+" ").indexOf(" "+s.type+" ")>=0)&&(!s.q||e.dataset.text.indexOf(s.q)>=0);'
            'e.style.display=ok?"":"none"})}document.querySelectorAll(".chip").forEach(function(b){b.onclick=function(){'
            'document.querySelectorAll(".chip[data-f="+b.dataset.f+"]").forEach(function(x){x.classList.remove("on")});b.classList.add("on");s[b.dataset.f]=b.dataset.v;go()}});'
            'document.getElementById("q").oninput=function(){s.q=this.value.toLowerCase();go()}})();</script>') % (len(mods), len(fams), chips, tchips, "".join(cards))
    return page("Modules - " + NAME, body, root, "Modules")

def detail(m, root):
    def items(v):
        return "<dd>%s</dd>" % (", ".join(esc(x.lower()) for x in v) if v else "none")
    body = ('<p><a href="./">&larr; All modules</a></p><div class="two"><img src="%simg/cards/%s.png" alt="%s card"><div><h1>%s - %s</h1><p class="lead">%s</p>'
            '<dl><dt>Family</dt><dd>%s</dd><dt>Type</dt><dd>%s</dd><dt>Width</dt><dd>%s</dd><dt>Controls (%d)</dt>%s<dt>Inputs (%d)</dt>%s<dt>Outputs (%d)</dt>%s</dl></div></div>'
            % (root, esc(m["slug"]), esc(m["type"]), esc(m["type"]), esc(m["name"]), esc(m["sentence"]), esc(m["family"]), esc(", ".join(c.capitalize() for c in m["categories"])),
               units(m["units"]), len(m["controls"]), items(m["controls"]), len(m["inputs"]), items(m["inputs"]), len(m["outputs"]), items(m["outputs"])))
    return page("%s - %s" % (m["type"], m["name"]), body, root, "Modules")

def home(mods):
    fams = list(dict.fromkeys(m["family"] for m in mods))
    body = ('<h1>A modular synthesizer for the MPC</h1><p class="lead">One rack, circuit-modelled modules from several systems, patched with cables on the touchscreen.'
            ' Add the modules you want from the Modules page, up to 64 types at a time.</p>'
            '<div class="grid" style="margin-top:28px"><div class="card"><h3>%d modules</h3><p class="muted">In %d families: %s.</p><a href="modules/">Browse the modules</a></div>'
            '<div class="card"><h3>Patch like hardware</h3><p class="muted">Drag a plug or tap two jacks. Numbered cables, coloured rings on the jacks a cable can go to, undo and redo.</p><a href="features.html">Features</a></div>'
            '<div class="card"><h3>Read the manual</h3><p class="muted">What each module models, how the rack works, and the levels between systems.</p><a href="manual/">Manual</a></div>'
            '<div class="card"><h3>Build your own modules</h3><p class="muted">A kit with a template, a contract and a checker, so contributed modules behave like every other module in the rack.</p><a href="sdk.html">The module kit</a></div></div>'
            % (len(mods), len(fams), ", ".join(fams)))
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
        if not card_image(m["type"], os.path.join(OUT, "img", "cards", m["slug"] + ".png")):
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
