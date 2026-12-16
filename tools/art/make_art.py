"""Draw Moonlight Shelf's art as plain SVG, then render it with rsvg-convert.

Everything is geometry: gradients, the Moonlight disc, a grid and a ridge line.
No generated images. Run:  python3 tools/art/make_art.py
"""
import math
import os
import random
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(ROOT, "art")
PKG = os.path.join(ROOT, "pkg_template")
FONT = "Fira Sans"

# Theme palettes, each kept a little dusty so it never shouts. "moonset" is
# the brand look (icon, boot, home screen); the others are menu backdrops.
THEMES = {
    "moonset": dict(sky=["#120f2e", "#231a4a", "#4a2558", "#8c3a62", "#d0626a", "#f0a27c"],
                    moon=("#fbf4ea", "#f3b6a0"), glow="#ffd9c0", horizon="#ffcfae",
                    floor=("#1c1233", "#0b0918"), grid="#e8749a", ridge=("#2c1c45", "#1d1433")),
    "midnight": dict(sky=["#060a18", "#0c1630", "#16264a", "#24406a", "#3a6290", "#6c94bc"],
                     moon=("#f4f8ff", "#b8cce6"), glow="#cfe0ff", horizon="#d6e6ff",
                     floor=("#0c1630", "#04070f"), grid="#6f95cc", ridge=("#122242", "#0a1630")),
    "synthwave": dict(sky=["#10061f", "#22093a", "#431058", "#701a6c", "#a8346e", "#d8645e"],
                      moon=("#f8e6ae", "#ec8aa6"), glow="#ffc8d8", horizon="#ffd0c0",
                      floor=("#1a0830", "#07020f"), grid="#4fcfc8", ridge=("#2a0d45", "#1a0830")),
    "aurora": dict(sky=["#03100f", "#062026", "#0a3336", "#11504a", "#2a7a62", "#76b496"],
                   moon=("#f2fff6", "#b9e8cf"), glow="#c8ffe4", horizon="#d8ffe8",
                   floor=("#061c1e", "#020a0a"), grid="#5fd3a8", ridge=("#0b2a2c", "#061c1e"),
                   bands=True),
    "ember": dict(sky=["#120607", "#2a0c0c", "#4a1612", "#7a2a18", "#b44a22", "#e88a3c"],
                  moon=("#fff0d6", "#f6b46e"), glow="#ffd2a0", horizon="#ffd8b0",
                  floor=("#1c0a08", "#080302"), grid="#e08a4a", ridge=("#2c100c", "#1c0a08")),
    "mono": dict(sky=["#08080a", "#141418", "#222228", "#3a3a42", "#5e5e68", "#9a9aa4"],
                 moon=("#ffffff", "#c8c8d0"), glow="#e8e8f0", horizon="#e6e6ee",
                 floor=("#121216", "#050506"), grid="#a0a0aa", ridge=("#1c1c22", "#121216")),
}
SKY = MOON_TOP = MOON_BOTTOM = FLOOR_TOP = FLOOR_BOTTOM = GRID = RIDGE_FAR = RIDGE_NEAR = None
GLOW = HORIZON = None
BANDS = False


def use_theme(name):
    global SKY, MOON_TOP, MOON_BOTTOM, FLOOR_TOP, FLOOR_BOTTOM, GRID, RIDGE_FAR, RIDGE_NEAR
    global GLOW, HORIZON, BANDS
    t = THEMES[name]
    SKY = t["sky"]
    MOON_TOP, MOON_BOTTOM = t["moon"]
    FLOOR_TOP, FLOOR_BOTTOM = t["floor"]
    GRID = t["grid"]
    RIDGE_FAR, RIDGE_NEAR = t["ridge"]
    GLOW, HORIZON = t["glow"], t["horizon"]
    BANDS = t.get("bands", False)


use_theme("moonset")


def sky_gradient(gid, stops):
    out = [f'<linearGradient id="{gid}" x1="0" y1="0" x2="0" y2="1">']
    for i, c in enumerate(stops):
        out.append(f'<stop offset="{i / (len(stops) - 1):.3f}" stop-color="{c}"/>')
    out.append("</linearGradient>")
    return "".join(out)


def stars(w, h, count, seed, max_r):
    rng = random.Random(seed)
    dots = []
    for _ in range(count):
        x, y = rng.uniform(0, w), rng.uniform(0, h) ** 1.4 / h ** 0.4
        r = rng.uniform(0.35, 1.0) * max_r
        dots.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.2f}" fill="#fff4e6" '
                    f'opacity="{rng.uniform(0.25, 0.8):.2f}"/>')
    return "".join(dots)


def moon(cx, cy, r, horizon, gid):
    """The Moonlight disc (eight spokes), sliced like an 80s sun, setting at the horizon."""
    spoke = r * 0.075
    lines = []
    for k in range(4):
        a = math.pi * k / 4
        dx, dy = math.cos(a) * r * 1.1, math.sin(a) * r * 1.1
        lines.append(f'<line x1="{cx - dx:.1f}" y1="{cy - dy:.1f}" x2="{cx + dx:.1f}" '
                     f'y2="{cy + dy:.1f}" stroke="#000" stroke-width="{spoke:.1f}"/>')
    # Horizontal cuts in the lower visible part: thicker and closer near the horizon.
    cuts = []
    top = cy - r * 0.42
    span = horizon - top
    for i in range(6):
        t = i / 6
        y = top + span * (1 - (1 - t) ** 1.35)
        hgt = r * (0.014 + 0.06 * t)
        cuts.append(f'<rect x="{cx - r - 2:.1f}" y="{y:.1f}" width="{2 * r + 4:.1f}" '
                    f'height="{hgt:.1f}" fill="#000"/>')
    mid = f"m{gid}"
    return (
        f'<defs><linearGradient id="{gid}" x1="0" y1="0" x2="0" y2="1">'
        f'<stop offset="0" stop-color="{MOON_TOP}"/><stop offset="1" stop-color="{MOON_BOTTOM}"/>'
        f'</linearGradient>'
        f'<mask id="{mid}"><rect x="0" y="0" width="100%" height="{horizon}" fill="#fff"/>'
        + "".join(lines) + "".join(cuts) +
        f'</mask>'
        f'<radialGradient id="{gid}glow"><stop offset="0" stop-color="{GLOW}" stop-opacity="0.45"/>'
        f'<stop offset="1" stop-color="{GLOW}" stop-opacity="0"/></radialGradient></defs>'
        f'<circle cx="{cx}" cy="{cy}" r="{r * 1.55:.1f}" fill="url(#{gid}glow)"/>'
        f'<g mask="url(#{mid})"><circle cx="{cx}" cy="{cy}" r="{r}" fill="url(#{gid})"/></g>'
    )


def aurora_bands(w, horizon, seed):
    """A few wide, translucent ribbons of light across the upper sky."""
    rng = random.Random(seed + 40)
    out = ['<defs><linearGradient id="band" x1="0" y1="0" x2="0" y2="1">'
           '<stop offset="0" stop-color="#9dffd2" stop-opacity="0"/>'
           '<stop offset="0.55" stop-color="#9dffd2" stop-opacity="0.16"/>'
           '<stop offset="1" stop-color="#9dffd2" stop-opacity="0"/></linearGradient></defs>']
    for k in range(3):
        top = horizon * (0.10 + 0.12 * k)
        hgt = horizon * (0.22 + 0.05 * k)
        pts = []
        p1, p2 = rng.uniform(0, 6.28), rng.uniform(0, 6.28)
        for i in range(49):
            t = i / 48
            wave = math.sin(t * 5.2 + p1) * 0.6 + math.sin(t * 11.0 + p2) * 0.4
            pts.append((w * t, top + wave * hgt * 0.22))
        d = f"M {pts[0][0]:.1f},{pts[0][1]:.1f} " + " ".join(f"L {x:.1f},{y:.1f}" for x, y in pts[1:])
        d += " " + " ".join(f"L {x:.1f},{y + hgt:.1f}" for x, y in reversed(pts)) + " Z"
        out.append(f'<path d="{d}" fill="url(#band)" opacity="{0.9 - 0.2 * k:.2f}"/>')
    return "".join(out)


def ridge(w, horizon, height, seed, color, steps):
    rng = random.Random(seed)
    pts = [(0, horizon)]
    for i in range(steps + 1):
        x = w * i / steps
        y = horizon - height * (0.35 + 0.65 * rng.random())
        pts.append((x, y))
    pts.append((w, horizon))
    d = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    return f'<polygon points="{d}" fill="{color}"/>'


def floor(w, h, horizon, cx, gid, line_w, vlines, hlines, fade=1.0):
    out = [f'<defs><linearGradient id="{gid}" x1="0" y1="0" x2="0" y2="1">'
           f'<stop offset="0" stop-color="{FLOOR_TOP}"/><stop offset="1" stop-color="{FLOOR_BOTTOM}"/>'
           f'</linearGradient>'
           f'<linearGradient id="{gid}g" gradientUnits="userSpaceOnUse" x1="0" y1="{horizon}" x2="0" y2="{h}">'
           f'<stop offset="0" stop-color="{GRID}" stop-opacity="{0.15 * fade:.2f}"/>'
           f'<stop offset="1" stop-color="{GRID}" stop-opacity="{0.6 * fade:.2f}"/></linearGradient>'
           f'<clipPath id="{gid}c"><rect x="0" y="{horizon}" width="{w}" height="{h - horizon}"/></clipPath></defs>',
           f'<rect x="0" y="{horizon}" width="{w}" height="{h - horizon}" fill="url(#{gid})"/>',
           f'<g clip-path="url(#{gid}c)" stroke="url(#{gid}g)" stroke-width="{line_w}" fill="none">']
    spread = w * 2.6 / vlines
    for k in range(-vlines, vlines + 1):
        out.append(f'<line x1="{cx}" y1="{horizon}" x2="{cx + k * spread:.1f}" y2="{h + 2}"/>')
    for i in range(1, hlines + 1):
        y = horizon + (h - horizon) * (i / hlines) ** 2.1
        out.append(f'<line x1="0" y1="{y:.1f}" x2="{w}" y2="{y:.1f}"/>')
    out.append("</g>")
    # Thin warm horizon line.
    out.append(f'<rect x="0" y="{horizon - line_w * 0.5:.1f}" width="{w}" height="{line_w * 1.2:.1f}" '
               f'fill="{HORIZON}" opacity="0.85"/>')
    return "".join(out)


def scene(w, h, horizon, moon_cx, moon_cy, moon_r, line_w, seed, ridges=True, dim=0.0,
          vlines=12, hlines=10, sky_dim=0.0):
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">',
             f'<defs>{sky_gradient("sky", SKY)}</defs>',
             f'<rect width="{w}" height="{horizon}" fill="url(#sky)"/>',
             stars(w, horizon * 0.62, int(w * h / 9000), seed, max(1.0, w / 900))]
    if BANDS:  # soft aurora curtains, drawn before the dim so they stay quiet
        parts.append(aurora_bands(w, horizon, seed))
    if sky_dim:  # quiet the sky only, so the moon keeps its colour
        parts.append(f'<rect width="{w}" height="{horizon}" fill="#0b0918" opacity="{sky_dim}"/>')
    parts.append(moon(moon_cx, moon_cy, moon_r, horizon, "moon"))
    if ridges:
        parts.append(ridge(w, horizon + 1, h * 0.06, seed + 1, RIDGE_FAR, 22))
        parts.append(ridge(w, horizon + 1, h * 0.032, seed + 2, RIDGE_NEAR, 34))
    parts.append(floor(w, h, horizon, moon_cx, "floor", line_w, vlines, hlines))
    if dim:
        parts.append(f'<rect width="{w}" height="{h}" fill="#0b0918" opacity="{dim}"/>')
    return parts


def text_width(word, size, weight, spacing):
    from PIL import ImageFont
    name = {600: "FiraSans-SemiBold.ttf", 400: "FiraSans-Regular.ttf"}[weight]
    font = ImageFont.truetype("/usr/share/fonts/TTF/" + name, round(size))
    return font.getlength(word) + spacing * (len(word) - 1)


def wordmark(x, y, size):
    """MOONLIGHT over a wide-set SHELF, both ending on the same right edge."""
    top_spacing = size * 0.12
    width = text_width("MOONLIGHT", size, 600, top_spacing)
    small = size * 0.64
    shelf_spacing = (width - text_width("SHELF", small, 400, 0)) / 4
    return (f'<text x="{x}" y="{y}" font-family="{FONT}" font-weight="600" font-size="{size}" '
            f'letter-spacing="{top_spacing:.1f}" fill="#fbf4ea">MOONLIGHT</text>'
            f'<text x="{x}" y="{y + size * 0.86:.1f}" font-family="{FONT}" font-weight="400" '
            f'font-size="{small:.1f}" letter-spacing="{shelf_spacing:.1f}" fill="#f3a691">SHELF</text>')


def write(name, parts):
    path = os.path.join(ART, name)
    with open(path, "w") as f:
        f.write("".join(parts) + "</svg>\n")
    return path


def render(svg, png, w=None, h=None):
    cmd = ["rsvg-convert", svg, "-o", png]
    if w:
        cmd += ["-w", str(w)]
    if h:
        cmd += ["-h", str(h)]
    subprocess.run(cmd, check=True)


def main():
    os.makedirs(ART, exist_ok=True)
    img = os.path.join(PKG, "assets", "images")

    # App icon (PS4 tile, 512x512).
    icon = scene(512, 512, 352, 256, 294, 152, 2.2, 7, vlines=8, hlines=7)
    render(write("icon.svg", icon), os.path.join(PKG, "sce_sys", "icon0.png"), 512, 512)

    # PS4 home screen backdrop when the tile is focused (1920x1080).
    pic = scene(1920, 1080, 700, 1340, 590, 290, 3, 11)
    pic.append(wordmark(150, 520, 92))
    render(write("pic1.svg", pic), os.path.join(PKG, "sce_sys", "pic1.png"), 1920, 1080)

    # Menu backdrops, one per theme: same world, lower and quieter so text reads.
    # Flat names: the package tool cannot make a folder two levels down.
    for name in THEMES:
        use_theme(name)
        bg = scene(1920, 1080, 840, 1500, 770, 230, 2.5, 13, dim=0.12, sky_dim=0.42)
        render(write(f"theme-{name}.svg", bg), os.path.join(img, f"theme_{name}.png"), 1920, 1080)
    use_theme("moonset")
    # The classic CrossBar screens keep the brand backdrop.
    bg = scene(1920, 1080, 840, 1500, 770, 230, 2.5, 13, dim=0.12, sky_dim=0.42)
    render(write("background.svg", bg), os.path.join(img, "moonlight_bg.png"), 1920, 1080)

    # Boot splash: a full-screen title card (the boot screen shows it at its own size).
    size = 112
    word_w = text_width("MOONLIGHT", size, 600, size * 0.12)
    boot = scene(1920, 1080, 780, 960, 720, 250, 3, 17)
    boot.append(wordmark(round(960 - word_w / 2), 300, size))
    render(write("boot.svg", boot), os.path.join(img, "moonlight_boot.png"), 1920, 1080)

    # Wide banner for the top of the README.
    banner = scene(1920, 640, 470, 1390, 400, 240, 3, 11)
    banner.append(wordmark(150, 215, 100))
    render(write("banner.svg", banner), os.path.join(ROOT, "docs", "banner.png"), 1280, 427)

    # Square emblem for docs and the README header.
    emblem = scene(512, 512, 352, 256, 294, 152, 2.2, 7, vlines=8, hlines=7)
    emblem[1:1] = ['<defs><clipPath id="round"><rect width="512" height="512" rx="104"/></clipPath></defs>'
                   '<g clip-path="url(#round)">']
    emblem.append("</g>")
    render(write("emblem.svg", emblem), os.path.join(ROOT, "docs", "emblem.png"), 256, 256)


if __name__ == "__main__":
    main()
