// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ShelfDraw.h"

#include "UiRenderPrimitives.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ui {
namespace shelf {

namespace {

// Six themes. Each backdrop is drawn by tools/art/make_art.py from the same
// moonset scene with its own colours.
const ThemeInfo kThemes[kThemeCount] = {
    {"/app0/assets/images/theme_moonset.png",
     {{251, 244, 234}, {196, 184, 210}, {243, 166, 145}, {143, 227, 192},
      {20, 15, 42}, {30, 22, 54}, {38, 26, 70}, {120, 52, 92}}},
    {"/app0/assets/images/theme_midnight.png",
     {{240, 244, 250}, {170, 186, 210}, {156, 196, 236}, {140, 224, 200},
      {10, 16, 34}, {18, 28, 52}, {16, 28, 60}, {48, 78, 128}}},
    {"/app0/assets/images/theme_synthwave.png",
     {{250, 240, 250}, {200, 176, 214}, {120, 222, 214}, {150, 236, 200},
      {22, 10, 38}, {34, 16, 56}, {44, 18, 76}, {150, 46, 120}}},
    {"/app0/assets/images/theme_aurora.png",
     {{236, 248, 244}, {166, 204, 196}, {152, 232, 196}, {196, 236, 150},
      {6, 20, 26}, {12, 34, 40}, {10, 40, 48}, {36, 104, 96}}},
    {"/app0/assets/images/theme_ember.png",
     {{252, 242, 230}, {214, 186, 168}, {246, 184, 112}, {170, 226, 160},
      {24, 12, 10}, {40, 20, 16}, {56, 22, 18}, {150, 66, 34}}},
    {"/app0/assets/images/theme_mono.png",
     {{244, 244, 246}, {176, 176, 184}, {226, 226, 232}, {176, 226, 196},
      {14, 14, 16}, {28, 28, 32}, {36, 36, 42}, {96, 96, 106}}},
};

int g_theme = -1;
ps4::CpuImage g_themeBg;

} // namespace

Palette P = kThemes[0].pal;

const ThemeInfo& themeInfo(int index) {
    return kThemes[(index >= 0 && index < kThemeCount) ? index : 0];
}

void useTheme(int index) {
    if (index < 0 || index >= kThemeCount) {
        index = 0;
    }
    P = kThemes[index].pal;
    if (index == g_theme) {
        return;
    }
    free(g_themeBg.rgba);
    g_themeBg = ps4::CpuImage();
    loadPng(kThemes[index].bgPath, g_themeBg);
    g_theme = index;
}

const ps4::CpuImage& themeBackground() {
    if (g_theme < 0) {
        useTheme(0);
    }
    return g_themeBg;
}

static void adoptPng(ps4::CpuPngImage& png, ps4::CpuImage& img) {
    img.width = png.width;
    img.height = png.height;
    img.pitch = png.pitch;
    img.rgba = png.rgba;
    img.rgbaSize = png.rgbaSize;
    png.rgba = nullptr;
    png.rgbaSize = 0;
}

void loadPng(const char* path, ps4::CpuImage& out) {
    ps4::CpuPngImage png;
    if (ps4::decodePngToCpu(path, png)) {
        adoptPng(png, out);
    } else {
        printf("[shelf] %s decode failed\n", path);
    }
}

void blend(uint8_t* d, uint8_t r, uint8_t g, uint8_t b, int a) {
    if (a <= 0) {
        return;
    }
    if (a >= 255) {
        d[0] = r;
        d[1] = g;
        d[2] = b;
        d[3] = 255;
        return;
    }
    d[0] = static_cast<uint8_t>((r * a + d[0] * (255 - a)) / 255);
    d[1] = static_cast<uint8_t>((g * a + d[1] * (255 - a)) / 255);
    d[2] = static_cast<uint8_t>((b * a + d[2] * (255 - a)) / 255);
    d[3] = 255;
}

/// Coverage (0..1) of pixel (px, py) inside a rounded rect at the origin.
float roundCoverage(float px, float py, float w, float h, float radius) {
    const float cx = std::min(std::max(px, radius), w - radius);
    const float cy = std::min(std::max(py, radius), h - radius);
    const float dx = px - cx, dy = py - cy;
    const float dist = std::sqrt(dx * dx + dy * dy);
    return std::min(1.0f, std::max(0.0f, radius - dist + 0.5f));
}

/// Anti-aliased rounded rectangle, alpha-blended, clipped to `clip`.
void fillRound(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w,
               int h, int radius, Rgb c, int alpha) {
    uint8_t* px = comp.pixelsWritable();
    if (!px || w <= 0 || h <= 0) {
        return;
    }
    const int pitch = static_cast<int>(comp.pitch());
    const int y0 = std::max(y, clip.y0), y1 = std::min(y + h, clip.y1);
    const int x0 = std::max(x, clip.x0), x1 = std::min(x + w, clip.x1);
    for (int yy = y0; yy < y1; ++yy) {
        uint8_t* row = px + static_cast<size_t>(yy) * pitch;
        const float ly = yy - y + 0.5f;
        const bool cornerRow = ly < radius || ly > h - radius;
        for (int xx = x0; xx < x1; ++xx) {
            int a = alpha;
            const float lx = xx - x + 0.5f;
            if (cornerRow && (lx < radius || lx > w - radius)) {
                a = static_cast<int>(alpha * roundCoverage(lx, ly, w, h, radius));
            }
            blend(row + xx * 4, c.r, c.g, c.b, a);
        }
    }
}

/// Opaque rounded rectangle with a vertical gradient from `top` to `bottom`.
void fillGradientRound(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w,
                       int h, int radius, Rgb top, Rgb bottom) {
    uint8_t* px = comp.pixelsWritable();
    const int pitch = static_cast<int>(comp.pitch());
    const int y0 = std::max(y, clip.y0), y1 = std::min(y + h, clip.y1);
    const int x0 = std::max(x, clip.x0), x1 = std::min(x + w, clip.x1);
    for (int yy = y0; yy < y1; ++yy) {
        const int i = yy - y;
        const uint8_t r = static_cast<uint8_t>(top.r + (bottom.r - top.r) * i / h);
        const uint8_t g = static_cast<uint8_t>(top.g + (bottom.g - top.g) * i / h);
        const uint8_t b = static_cast<uint8_t>(top.b + (bottom.b - top.b) * i / h);
        uint8_t* row = px + static_cast<size_t>(yy) * pitch;
        for (int xx = x0; xx < x1; ++xx) {
            const float cov = roundCoverage(xx - x + 0.5f, i + 0.5f, static_cast<float>(w),
                                            static_cast<float>(h), static_cast<float>(radius));
            blend(row + xx * 4, r, g, b, static_cast<int>(255 * cov));
        }
    }
}

/// Vertical fade from alpha a0 at y to a1 at y + h.
void fillFade(ps4::UiCompositor& comp, int y, int h, Rgb c, int a0, int a1) {
    for (int i = 0; i < h; ++i) {
        const int a = a0 + (a1 - a0) * i / std::max(1, h - 1);
        comp.fillRect(0, y + i, 1920, 1, c.r, c.g, c.b, static_cast<uint8_t>(a));
    }
}

/// Blit straight-alpha RGBA (tightly packed) at (x, y), clipped.
void blit(ps4::UiCompositor& comp, const Clip& clip, const uint8_t* src, int w,
          int h, int x, int y) {
    uint8_t* px = comp.pixelsWritable();
    if (!px || !src) {
        return;
    }
    const int pitch = static_cast<int>(comp.pitch());
    const int y0 = std::max(y, clip.y0), y1 = std::min(y + h, clip.y1);
    const int x0 = std::max(x, clip.x0), x1 = std::min(x + w, clip.x1);
    for (int yy = y0; yy < y1; ++yy) {
        const uint8_t* s = src + (static_cast<size_t>(yy - y) * w + (x0 - x)) * 4;
        uint8_t* d = px + static_cast<size_t>(yy) * pitch + x0 * 4;
        for (int xx = x0; xx < x1; ++xx, s += 4, d += 4) {
            blend(d, s[0], s[1], s[2], s[3]);
        }
    }
}

float faceHeight(ps4::FontRasterizer& fonts, Face face, float& baseline) {
    float lineH = 0.0f;
    fonts.getHorizontalLayout(face, baseline, lineH);
    return lineH;
}

/// Word-wrap into at most maxLines lines; the last line is ellipsized.
std::vector<std::string> wrap(ps4::FontRasterizer& fonts, Face face,
                              const std::string& text, float maxW, int maxLines) {
    std::vector<std::string> lines;
    std::string line;
    size_t i = 0;
    while (i < text.size()) {
        size_t j = text.find(' ', i);
        if (j == std::string::npos) {
            j = text.size();
        }
        const std::string word = text.substr(i, j - i);
        const std::string trial = line.empty() ? word : line + " " + word;
        if (!line.empty() && fonts.measureTextWidth(face, trial.c_str()) > maxW) {
            lines.push_back(line);
            line = word;
            if (static_cast<int>(lines.size()) == maxLines - 1) {
                line = text.substr(i);
                break;
            }
        } else {
            line = trial;
        }
        i = j + 1;
    }
    if (!line.empty()) {
        lines.push_back(truncateTextWithEllipsis(fonts, face, line.c_str(), maxW));
    }
    return lines;
}

void text(ps4::UiCompositor& comp, Face face, const std::string& s, float x,
          float baseline, Rgb c) {
    comp.drawText(face, s.c_str(), x, baseline, c.r, c.g, c.b);
}

/// Small controller-button label drawn as a rounded chip, e.g. "L1".
float chip(ps4::UiCompositor& comp, ps4::FontRasterizer& fonts, const char* label,
           float x, float centerY, Rgb c) {
    float base = 0.0f;
    const float lineH = faceHeight(fonts, Face::BoldSmall, base);
    const float tw = fonts.measureTextWidth(Face::BoldSmall, label);
    const int w = static_cast<int>(tw + 20), h = 32;
    const int top = static_cast<int>(centerY - h / 2);
    fillRound(comp, kScreen, static_cast<int>(x), top, w, h, 8, c, 255);
    fillRound(comp, kScreen, static_cast<int>(x) + 2, top + 2, w - 4, h - 4, 6, P.ink, 235);
    text(comp, Face::BoldSmall, label, x + 10, top + (h - lineH) / 2 + base, c);
    return static_cast<float>(w);
}


void drawBackdrop(ps4::UiCompositor& comp, const ps4::CpuImage& bg) {
    if (bg.rgba && bg.width == 1920 && bg.height == 1080) {
        uint8_t* px = comp.pixelsWritable();
        for (int y = 0; y < 1080; ++y) {
            memcpy(px + static_cast<size_t>(y) * comp.pitch(),
                   bg.rgba + static_cast<size_t>(y) * bg.pitch, 1920 * 4);
        }
    } else {
        comp.clear(P.ink.r, P.ink.g, P.ink.b, 255);
    }
    shadeBands(comp);
}

void shadeBands(ps4::UiCompositor& comp) {
    // Darken under the top bar and the legend so text always reads.
    fillFade(comp, 0, 150, P.ink, 170, 0);
    fillFade(comp, kLegendTop - 60, 1080 - kLegendTop + 60, P.ink, 0, 215);
}

void focusRing(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w, int h,
               int radius) {
    fillRound(comp, clip, x - 8, y - 8, w + 16, h + 16, radius + 8, P.text, 255);
    fillRound(comp, clip, x - 4, y - 4, w + 8, h + 8, radius + 4, P.ink, 255);
}

void drawNoticeCard(ps4::UiCompositor& comp, ps4::FontRasterizer& f, const ps4::CpuImage& atlas,
                    const std::string& title, const std::vector<std::string>& lines,
                    bool crossIsAccept) {
    comp.fillRect(0, 0, 1920, 1080, P.ink.r, P.ink.g, P.ink.b, 170);
    const int w = 1040;
    float tb = 0.0f, rb = 0.0f;
    const float titleH = faceHeight(f, Face::Title, tb);
    const float lineH = faceHeight(f, Face::Regular, rb);
    const std::vector<std::string> titleLines = wrap(f, Face::Title, title, w - 120.0f, 2);
    std::vector<std::string> body;
    for (const std::string& para : lines) {
        for (const std::string& l : wrap(f, Face::Regular, para, w - 120.0f, 4)) {
            body.push_back(l);
        }
        body.push_back(""); // paragraph gap
    }
    if (!body.empty()) {
        body.pop_back();
    }
    const int h = static_cast<int>(70 + titleLines.size() * titleH + 30 +
                                   body.size() * lineH * 1.15f + 120);
    const int x = (1920 - w) / 2, y = (1080 - h) / 2;
    fillRound(comp, kScreen, x - 2, y - 2, w + 4, h + 4, 30, mix(P.muted, P.panel, 0.4f), 160);
    fillRound(comp, kScreen, x, y, w, h, 28, P.panel, 250);
    fillRound(comp, kScreen, x + 60, y + 44, 64, 6, 3, P.accent, 255);

    float ty = y + 70 + tb;
    for (const std::string& l : titleLines) {
        text(comp, Face::Title, l, x + 60, ty, P.text);
        ty += titleH;
    }
    ty += 24;
    for (const std::string& l : body) {
        if (!l.empty()) {
            text(comp, Face::Regular, l, x + 60, ty, P.muted);
        }
        ty += l.empty() ? lineH * 0.6f : lineH * 1.15f;
    }
    const int iconY = y + h - 76;
    drawAtlasIcon(comp, atlas, acceptIcon(crossIsAccept), ps4::Rect{x + 60, iconY, 40, 40});
    text(comp, Face::Regular, "OK", x + 112, iconY + 20 - lineH / 2 + rb, P.text);
}

float drawCorner(ps4::UiCompositor& comp, ps4::FontRasterizer& f, const ps4::CpuImage& controllerImg,
                 uint8_t controllerMask, const std::string& clock) {
    float x = 1920.0f - kMargin;
    const float centerY = 82.0f;
    if (!clock.empty()) {
        float base = 0.0f;
        const float h = faceHeight(f, Face::Regular, base);
        x -= f.measureTextWidth(Face::Regular, clock.c_str());
        text(comp, Face::Regular, clock, x, centerY - h / 2 + base, P.text);
        x -= 36.0f;
    }
    if (controllerImg.rgba) {
        for (int i = 3; i >= 0; --i) {
            if (controllerMask & (1u << i)) {
                x -= 48.0f;
                comp.drawImageSubRect(controllerImg, 0, 0, 48, 32, static_cast<int>(x),
                                      static_cast<int>(centerY - 16), 48, 32);
                x -= 12.0f;
            }
        }
    }
    return x;
}

void drawMenuSheet(ps4::UiCompositor& comp, ps4::FontRasterizer& f, const std::string& title,
                   const std::vector<std::string>& items, int selected, const std::string& footer,
                   bool dim) {
    if (dim) {
        comp.fillRect(0, 0, 1920, 1080, P.ink.r, P.ink.g, P.ink.b, 150);
    }
    const int w = 620, rowH = 66;
    const int h = 120 + static_cast<int>(items.size()) * rowH + 40 + (footer.empty() ? 0 : 44);
    const int x = (1920 - w) / 2, y = (1080 - h) / 2;
    fillRound(comp, kScreen, x - 2, y - 2, w + 4, h + 4, 26, mix(P.muted, P.panel, 0.4f), 160);
    fillRound(comp, kScreen, x, y, w, h, 24, P.panel, 250);
    const std::string t = truncateTextWithEllipsis(f, Face::Bold, title.c_str(), w - 80.0f);
    float base = 0.0f;
    const float lineH = faceHeight(f, Face::Regular, base);
    text(comp, Face::Bold, t, x + 40, y + 70, P.text);
    fillRound(comp, kScreen, x + 40, y + 92, 56, 5, 2, P.accent, 255);
    for (size_t i = 0; i < items.size(); ++i) {
        const int ry = y + 120 + static_cast<int>(i) * rowH;
        const bool sel = static_cast<int>(i) == selected;
        if (sel) {
            fillRound(comp, kScreen, x + 24, ry, w - 48, rowH - 10, 16, P.text, 240);
        }
        text(comp, Face::Regular, items[i], x + 48, ry + (rowH - 10 - lineH) / 2 + base,
             sel ? P.ink : P.text);
    }
    if (!footer.empty()) {
        const int fy = y + 120 + static_cast<int>(items.size()) * rowH + 30;
        text(comp, Face::RegularSmall, footer, x + 48, static_cast<float>(fy), P.muted);
    }
}

void dimOverlay(ps4::UiCompositor& comp, int alpha) {
    // Straight-alpha "over" so the game shows through (the stream overlay is
    // blended by the GPU with straight alpha).
    uint8_t* px = comp.pixelsWritable();
    const size_t pitch = comp.pitch();
    const uint32_t a = static_cast<uint32_t>(alpha);
    for (uint32_t y = 0; y < comp.height(); ++y) {
        uint8_t* row = px + y * pitch;
        for (uint32_t x = 0; x < comp.width(); ++x) {
            uint8_t* d = row + x * 4;
            const uint32_t da = d[3] * (255u - a) / 255u;
            const uint32_t oa = a + da;
            if (oa == 0) {
                continue;
            }
            d[0] = static_cast<uint8_t>((P.ink.r * a + d[0] * da) / oa);
            d[1] = static_cast<uint8_t>((P.ink.g * a + d[1] * da) / oa);
            d[2] = static_cast<uint8_t>((P.ink.b * a + d[2] * da) / oa);
            d[3] = static_cast<uint8_t>(oa);
        }
    }
}

} // namespace shelf
} // namespace ui
