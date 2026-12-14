"""Draw made-up box art for screenshots (no real games)."""
import math, random, sys
from PIL import Image, ImageDraw, ImageFont

out = sys.argv[1]
font = sys.argv[2]
titles = ["DESKTOP", "BIG PICTURE", "HARBOR LIGHTS", "IRON ORCHARD", "COMET COURIER",
          "SALT & CINDER", "PAPER KINGDOM", "NIGHT FERRY", "GLASS SUMMIT",
          "RUST VALLEY RALLY", "TIDEWATER", "THE LONG STAIR"]
skies = [(70,92,120),(52,66,92),(188,128,96),(112,128,92),(74,74,116),(142,88,74),
         (196,168,124),(48,72,98),(130,160,170),(170,118,80),(80,128,128),(104,92,112)]

for i, (title, sky) in enumerate(zip(titles, skies)):
    rng = random.Random(i)
    img = Image.new("RGBA", (420, 560))
    d = ImageDraw.Draw(img)
    for y in range(560):
        k = y / 560
        d.line([(0, y), (420, y)], fill=tuple(int(c * (1.15 - 0.5 * k)) for c in sky) + (255,))
    cx, cy, r = rng.randint(100, 320), rng.randint(150, 250), rng.randint(45, 90)
    d.ellipse([cx-r, cy-r, cx+r, cy+r], fill=(236, 214, 170, 255))
    for layer in range(3):
        base = 310 + layer * 70
        pts = [(0, 560)] + [(x, base + math.sin(x / (40 + 20*layer) + i) * 30 + rng.randint(-25, 25))
                            for x in range(0, 441, 40)] + [(420, 560)]
        d.polygon(pts, fill=tuple(int(c * (0.7 - 0.18 * layer)) for c in sky) + (255,))
    words = title.split()
    size = 58
    f = ImageFont.truetype(font, size)
    while max(d.textlength(w, font=f) for w in words) > 370:
        size -= 2
        f = ImageFont.truetype(font, size)
    for n, w in enumerate(words):
        d.text((210 - d.textlength(w, font=f) / 2, 30 + n * size * 1.05), w, font=f, fill=(245, 238, 224, 255))
    img.save(f"{out}/{i}.png")
