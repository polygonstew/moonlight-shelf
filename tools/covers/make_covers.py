"""Build 600x800 covers for the README screenshots from free-licensed screenshots.

Sources are Wikimedia Commons files of open-source games; each cover keeps its
source's license (see docs/screenshots/CREDITS.md). Usage:
    python3 -I tools/covers/make_covers.py <download dir>
"""
import html, json, os, re, sys, time, urllib.error, urllib.parse, urllib.request
from PIL import Image, ImageDraw, ImageFont

UA = {"User-Agent": "cover-art-script/1.0 (personal use)"}
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "tools", "preview", "covers")
BOLD = "/usr/share/fonts/TTF/FiraSans-ExtraBold.ttf"

# (title, Commons file, horizontal focus 0..1)
GAMES = [
    ("SuperTuxKart", "SuperTuxKart in-race (2018).png", 0.5),
    ("Xonotic", "Xonotic gameplay - Newtonian Nightmare.jpg", 0.5),
    ("The Battle for Wesnoth", "The Battle for Wesnoth 1.16.8 title screen fi.png", 0.0),
    ("Mindustry", "Erekir, the Second Planet - Mindustry.jpg", 0.5),
    ("Warzone 2100", "WZ2100BASEANDUNITS.jpg", 0.45),
    ("Red Eclipse 2", "Red Eclipse 2 Screenshot - Edge.png", 0.5),
    ("SuperTux", "SuperTux v0.7.0 promotion picture.png", 0.5),
    ("Hedgewars", "Hedgewars screenshot-2021.png", 0.5),
    ("OpenTTD", "OpenTTD-15.3-en.png", 0.05),
    ("Neverball", "Neverball screenshoot 20260427.png", 0.5),
]


def get(url):
    for wait in (2, 10, 30, 60):
        time.sleep(wait)
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=60) as r:
                return r.read()
        except urllib.error.HTTPError as e:
            if e.code != 429:
                raise
    raise SystemExit("rate limited: " + url)


def info(name):
    q = urllib.parse.urlencode(dict(action="query", format="json", titles="File:" + name,
                                    prop="imageinfo", iiprop="url|extmetadata", iiurlwidth=1600,
                                    iiextmetadatafilter="LicenseShortName|Artist"))
    page = next(iter(json.loads(get("https://commons.wikimedia.org/w/api.php?" + q))["query"]["pages"].values()))
    ii = page["imageinfo"][0]
    md = ii["extmetadata"]
    artist = html.unescape(re.sub(r"<[^>]+>", "", md.get("Artist", {}).get("value", "unknown"))).strip()
    return ii.get("thumburl", ii["url"]), ii["descriptionurl"], md["LicenseShortName"]["value"], artist


def cover(src, title, focus):
    w, h = 600, 800
    img = Image.open(src).convert("RGB")
    scale = max(w / img.width, h / img.height)
    img = img.resize((round(img.width * scale), round(img.height * scale)), Image.LANCZOS)
    left = round((img.width - w) * focus)
    img = img.crop((left, (img.height - h) // 2, left + w, (img.height - h) // 2 + h)).convert("RGBA")
    shade = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(shade)
    for y in range(h // 2, h):
        a = int(225 * ((y - h / 2) / (h / 2)) ** 1.6)
        d.line([(0, y), (w, y)], fill=(12, 9, 26, a))
    img.alpha_composite(shade)
    d = ImageDraw.Draw(img)
    words, lines = title.upper().split(), []
    size = 76
    font = ImageFont.truetype(BOLD, size)
    while True:
        lines, line = [], ""
        for word in words:
            trial = (line + " " + word).strip()
            if d.textlength(trial, font=font) > w - 80 and line:
                lines.append(line)
                line = word
            else:
                line = trial
        lines.append(line)
        if len(lines) <= 2 and max(d.textlength(l, font=font) for l in lines) <= w - 80:
            break
        size -= 4
        font = ImageFont.truetype(BOLD, size)
    y = h - 48 - len(lines) * size * 1.02
    d.rectangle([40, y - 22, 96, y - 16], fill=(243, 166, 145))
    for line in lines:
        d.text((40, y), line, font=font, fill=(251, 244, 234))
        y += size * 1.02
    return img.convert("RGB")


def main():
    raw = sys.argv[1]
    os.makedirs(OUT, exist_ok=True)
    credits = ["# Screenshot credits", "",
               "The covers in the README screenshots are built by `tools/covers/make_covers.py`",
               "from these Wikimedia Commons files. Each cover is under its source's license.", "",
               "| Cover | Source | Author | License |", "|---|---|---|---|"]
    for i, (title, name, focus) in enumerate(GAMES):
        url, page, lic, artist = info(name)
        path = os.path.join(raw, re.sub(r"[^A-Za-z0-9.]+", "_", name))
        if not os.path.exists(path):
            with open(path, "wb") as f:
                f.write(get(url))
        cover(path, title, focus).save(os.path.join(OUT, f"{i:02d}.jpg"), quality=90)
        credits.append(f"| {title} | [{name}]({page}) | {artist} | {lic} |")
        print(f"{title}: {lic}, {artist}")
    with open(os.path.join(ROOT, "docs", "screenshots", "CREDITS.md"), "w") as f:
        f.write("\n".join(credits) + "\n")


if __name__ == "__main__":
    main()
