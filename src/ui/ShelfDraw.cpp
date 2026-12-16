// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ShelfDraw.h"

#include "UiRenderPrimitives.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ui {
namespace shelf {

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
    fillRound(comp, kScreen, static_cast<int>(x) + 2, top + 2, w - 4, h - 4, 6, kInk, 235);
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
        comp.clear(kInk.r, kInk.g, kInk.b, 255);
    }
    // Darken under the top bar and the legend so text always reads.
    fillFade(comp, 0, 150, kInk, 170, 0);
    fillFade(comp, kLegendTop - 60, 1080 - kLegendTop + 60, kInk, 0, 215);
}

void focusRing(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w, int h,
               int radius) {
    fillRound(comp, clip, x - 8, y - 8, w + 16, h + 16, radius + 8, kCream, 255);
    fillRound(comp, clip, x - 4, y - 4, w + 8, h + 8, radius + 4, kInk, 255);
}

} // namespace shelf
} // namespace ui
