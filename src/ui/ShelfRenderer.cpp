// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ShelfRenderer.h"

#include "ShelfDraw.h"

#include "platform/ps4/FontRasterizer.h"
#include "UiAtlas.h"
#include "UiRenderPrimitives.h"
#include "UiTheme.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ui {

namespace {

using namespace shelf;

// Layout (1920x1080).
constexpr int kHeroX = kMargin, kHeroY = 168, kHeroW = 384, kHeroH = 512;
constexpr int kGridX = 660, kGridY = 168;
constexpr int kTileW = 172, kTileH = 229, kGapX = 22, kRowPitch = 255;

} // namespace

ShelfRenderer::ShelfRenderer() = default;

ShelfRenderer::~ShelfRenderer() {
    if (m_initialized) {
        shutdown();
    }
}

bool ShelfRenderer::initialize(ps4::FontRasterizer* fonts) {
    if (m_initialized) {
        return true;
    }
    if (!fonts) {
        return false;
    }
    m_fonts = fonts;
    loadPng("/app0/assets/images/moonlight_bg.png", m_bgImg);
    loadPng("/app0/assets/images/ui_atlas.png", m_atlasImg);
    loadPng("/app0/assets/images/controller.png", m_controllerImg);
    m_initialized = true;
    return true;
}

void ShelfRenderer::shutdown() {
    for (ps4::CpuImage* img : {&m_bgImg, &m_atlasImg, &m_controllerImg}) {
        free(img->rgba);
        *img = ps4::CpuImage();
    }
    m_artCache.clear();
    m_fonts = nullptr;
    m_initialized = false;
}

bool ShelfRenderer::isInitialized() const {
    return m_initialized;
}

void ShelfRenderer::clearArtCache() {
    m_artCache.clear();
}

int ShelfRenderer::firstVisibleRow(int selectedIndex, int cardCount) {
    const int rows = (cardCount + kColumns - 1) / kColumns;
    const int selRow = selectedIndex < 0 ? 0 : selectedIndex / kColumns;
    const int maxFirst = std::max(0, rows - kVisibleRows);
    return std::min(std::max(0, selRow - 1), maxFirst);
}

// ---------------------------------------------------------------------------
// Box art scaling: area-averaged cover crop with rounded corners, cached
// ---------------------------------------------------------------------------

const ShelfRenderer::Scaled& ShelfRenderer::scaledArt(const ps4::CpuPngImage& img,
                                                     int w, int h, int radius) {
    // A few sampled pixels guard against a freed buffer's address being reused.
    uint32_t sample = 2166136261u;
    for (uint32_t k = 0; k < 16; ++k) {
        const uint32_t px = (img.width * (2 * k + 1)) / 32, py = (img.height * (k * 7 % 16 + 1)) / 17;
        const uint8_t* p = img.rgba + static_cast<size_t>(py) * img.pitch + px * 4;
        sample = (sample ^ (p[0] | p[1] << 8 | p[2] << 16)) * 16777619u;
    }
    Scaled& out = m_artCache[{img.rgba, w}];
    if (out.source == img.rgba && out.sourceW == img.width && out.sample == sample &&
        out.sourceH == img.height && out.w == w && out.h == h) {
        return out;
    }
    if (m_artCache.size() > 160) { // a very large library: start over
        m_artCache.clear();
        return scaledArt(img, w, h, radius);
    }
    out.source = img.rgba;
    out.sourceW = img.width;
    out.sourceH = img.height;
    out.sample = sample;
    out.w = w;
    out.h = h;
    out.rgba.assign(static_cast<size_t>(w) * h * 4, 0);

    // Crop the source to the destination aspect, centered.
    float cropW = static_cast<float>(img.width), cropH = static_cast<float>(img.height);
    if (cropW * h > cropH * w) {
        cropW = cropH * w / h;
    } else {
        cropH = cropW * h / w;
    }
    const float cropX = (img.width - cropW) * 0.5f, cropY = (img.height - cropH) * 0.5f;
    const float sx = cropW / w, sy = cropH / h;

    for (int y = 0; y < h; ++y) {
        int y0 = static_cast<int>(cropY + y * sy);
        int y1 = std::max(y0 + 1, static_cast<int>(cropY + (y + 1) * sy));
        y1 = std::min<int>(y1, img.height);
        for (int x = 0; x < w; ++x) {
            int x0 = static_cast<int>(cropX + x * sx);
            int x1 = std::max(x0 + 1, static_cast<int>(cropX + (x + 1) * sx));
            x1 = std::min<int>(x1, img.width);
            uint32_t acc[4] = {0, 0, 0, 0};
            uint32_t n = 0;
            for (int yy = y0; yy < y1; ++yy) {
                const uint8_t* p = img.rgba + static_cast<size_t>(yy) * img.pitch + x0 * 4;
                for (int xx = x0; xx < x1; ++xx, p += 4, ++n) {
                    acc[0] += p[0];
                    acc[1] += p[1];
                    acc[2] += p[2];
                    acc[3] += p[3];
                }
            }
            uint8_t* d = &out.rgba[(static_cast<size_t>(y) * w + x) * 4];
            n = std::max<uint32_t>(n, 1);
            d[0] = static_cast<uint8_t>(acc[0] / n);
            d[1] = static_cast<uint8_t>(acc[1] / n);
            d[2] = static_cast<uint8_t>(acc[2] / n);
            const float cover = roundCoverage(x + 0.5f, y + 0.5f, static_cast<float>(w),
                                              static_cast<float>(h), static_cast<float>(radius));
            d[3] = static_cast<uint8_t>((acc[3] / n) * cover);
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

void ShelfRenderer::renderFull(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    if (!m_fonts) {
        return;
    }
    drawBackdrop(comp, m_bgImg);

    drawTopBar(s, comp);
    drawHero(s, comp);
    drawGrid(s, comp);
    drawLegend(s, comp);
    if (s.sheet.open) {
        drawSheet(s, comp);
    }
    if (s.notice.open) {
        drawNotice(s, comp);
    }
}

void ShelfRenderer::drawTopBar(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    const std::string host = truncateTextWithEllipsis(
        f, Face::Title, s.hostName.empty() ? "Library" : s.hostName.c_str(), 560.0f);
    text(comp, Face::Title, host, kMargin, 100.0f, kCream);

    // Tabs: All / Favorites / Recent, right-aligned before the controller icons.
    const char* names[3] = {"All", "Favorites", "Recent"};
    const int counts[3] = {s.library.total, s.library.favorites, s.library.recent};
    char labels[3][40];
    float widths[3], total = 0.0f;
    for (int i = 0; i < 3; ++i) {
        snprintf(labels[i], sizeof(labels[i]), "%s  %d", names[i], counts[i]);
        widths[i] = f.measureTextWidth(Face::Regular, labels[i]) + 44.0f;
        total += widths[i];
    }
    const float centerY = 82.0f;
    const float chipW = 48.0f, gap = 14.0f;
    float x = 1540.0f - (chipW + gap) * 2 - total;
    x += chip(comp, f, "L1", x, centerY, kMuted) + gap;
    float base = 0.0f;
    const float lineH = faceHeight(f, Face::Regular, base);
    for (int i = 0; i < 3; ++i) {
        const bool active = static_cast<int>(s.library.tab) == i;
        if (active) {
            fillRound(comp, kScreen, static_cast<int>(x), static_cast<int>(centerY - 26),
                      static_cast<int>(widths[i]), 52, 26, kCream, 240);
        }
        text(comp, Face::Regular, labels[i], x + 22, centerY - lineH / 2 + base,
             active ? kInk : kMuted);
        x += widths[i];
    }
    chip(comp, f, "R1", x + gap, centerY, kMuted);

    drawControllerIndicators(comp, m_controllerImg, s.connectedControllersMask);
}

void ShelfRenderer::drawHero(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    if (s.selectedIndex < 0 || s.selectedIndex >= static_cast<int>(s.cards.size())) {
        return;
    }
    const ShelfCard& card = s.cards[s.selectedIndex];

    // Soft drop shadow, then the art.
    fillRound(comp, kScreen, kHeroX - 6, kHeroY + 4, kHeroW + 12, kHeroH + 18, 24, {0, 0, 0}, 50);
    fillRound(comp, kScreen, kHeroX - 2, kHeroY + 6, kHeroW + 4, kHeroH + 8, 18, {0, 0, 0}, 90);
    if (card.artwork && card.artwork->rgba) {
        const Scaled& art = scaledArt(*card.artwork, kHeroW, kHeroH, 16);
        blit(comp, kScreen, art.rgba.data(), art.w, art.h, kHeroX, kHeroY);
    } else {
        drawFallbackArt(card.title, kHeroX, kHeroY, kHeroW, kHeroH, true, comp);
    }

    float base = 0.0f;
    const float titleH = faceHeight(f, Face::Title, base);
    float y = kHeroY + kHeroH + 30 + base;
    for (const std::string& line : wrap(f, Face::Title, card.title, 470.0f, 2)) {
        text(comp, Face::Title, line, kHeroX, y, kCream);
        y += titleH * 0.95f;
    }

    char played[48];
    if (card.playCount == 0) {
        snprintf(played, sizeof(played), "Not played yet");
    } else {
        snprintf(played, sizeof(played), "Played %u %s", static_cast<unsigned>(card.playCount),
                 card.playCount == 1 ? "time" : "times");
    }
    y += 4;
    text(comp, Face::Regular, played, kHeroX, y, kMuted);

    float cx = kHeroX;
    y += 46;
    if (card.running) {
        fillRound(comp, kScreen, static_cast<int>(cx), static_cast<int>(y - 15), 12, 12, 6, kMint, 255);
        text(comp, Face::Regular, "Running on your PC", cx + 22, y, kMint);
        cx += 22 + f.measureTextWidth(Face::Regular, "Running on your PC") + 30;
    }
    if (card.favorite) {
        drawFavoriteStar(comp, cx + 11, y - 10, 12.0f);
        text(comp, Face::Regular, "Favorite", cx + 30, y, kCoral);
    }
}

void ShelfRenderer::drawGrid(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    const int count = static_cast<int>(s.cards.size());
    if (count == 0) {
        const char* msg = "Loading your games...";
        const char* sub = "";
        if (!s.loading) {
            if (s.library.tab == ml::LibraryTab::Favorites) {
                msg = "No favorites yet";
                sub = "Press Square on a game to keep it here.";
            } else if (s.library.tab == ml::LibraryTab::Recent) {
                msg = "Nothing played yet";
                sub = "Games you play from here show up in this tab.";
            } else {
                msg = "This PC has no games listed";
                sub = "Add apps in Sunshine or Apollo on the PC, then come back.";
            }
        }
        text(comp, Face::Title, msg, kGridX, kGridY + 80, kCream);
        text(comp, Face::Regular, sub, kGridX, kGridY + 130, kMuted);
        return;
    }

    const int first = firstVisibleRow(s.selectedIndex, count);
    const Clip clip{kGridX - 12, kGridY - 12, 1920,
                    kGridY + kVisibleRows * kRowPitch - (kRowPitch - kTileH) + 12};
    const ps4::Rect r{clip.x0, clip.y0, clip.x1 - clip.x0, clip.y1 - clip.y0};
    comp.pushClip(r);
    m_clip = r;
    for (int i = first * kColumns; i < count && i < (first + kVisibleRows + 1) * kColumns; ++i) {
        const int col = i % kColumns, row = i / kColumns - first;
        drawTile(s.cards[i], kGridX + col * (kTileW + kGapX), kGridY + row * kRowPitch, comp);
    }
    comp.popClip();
    m_clip = ps4::Rect{0, 0, 1920, 1080};

    // Scroll bar when there are more rows than fit.
    const int rows = (count + kColumns - 1) / kColumns;
    if (rows > kVisibleRows) {
        const int trackX = kGridX + kColumns * (kTileW + kGapX) + 6;
        const int trackH = kVisibleRows * kRowPitch - (kRowPitch - kTileH);
        fillRound(comp, kScreen, trackX, kGridY, 4, trackH, 2, kMuted, 60);
        const int thumbH = std::max(40, trackH * kVisibleRows / rows);
        const int thumbY = kGridY + (trackH - thumbH) * first / std::max(1, rows - kVisibleRows);
        fillRound(comp, kScreen, trackX, thumbY, 4, thumbH, 2, kCream, 220);
    }
    (void)f;
}

void ShelfRenderer::drawTile(const ShelfCard& card, int x, int y, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    const Clip clip{m_clip.x, m_clip.y, m_clip.x + m_clip.w, m_clip.y + m_clip.h};

    if (card.selected) {
        focusRing(comp, clip, x, y, kTileW, kTileH, 10);
    } else {
        fillRound(comp, clip, x, y + 4, kTileW, kTileH, 12, {0, 0, 0}, 80);
    }
    if (card.artwork && card.artwork->rgba) {
        const Scaled& art = scaledArt(*card.artwork, kTileW, kTileH, 10);
        blit(comp, clip, art.rgba.data(), art.w, art.h, x, y);
    } else {
        drawFallbackArt(card.title, x, y, kTileW, kTileH, false, comp);
    }

    if (card.favorite) {
        fillRound(comp, clip, x + kTileW - 42, y + 8, 34, 34, 17, kInk, 200);
        drawFavoriteStar(comp, x + kTileW - 25.0f, y + 25.5f, 11.0f);
    }

    // Status chip at the bottom: progress text wins over "Running".
    const char* status = nullptr;
    if (!card.quitStatusText.empty()) {
        status = card.quitStatusText.c_str();
    } else if (card.waitingToLaunch) {
        status = "Waiting...";
    } else if (card.connecting) {
        status = "Connecting...";
    } else if (card.running) {
        status = "Running";
    }
    if (status) {
        const std::string label = truncateTextWithEllipsis(f, Face::BoldSmall, status, kTileW - 44.0f);
        const float tw = f.measureTextWidth(Face::BoldSmall, label.c_str());
        const bool live = card.running && card.quitStatusText.empty() && !card.connecting;
        const int w = static_cast<int>(tw + (live ? 40 : 24));
        fillRound(comp, clip, x + 8, y + 8, w, 34, 17, kInk, 225);
        float tx = x + 20.0f;
        if (live) {
            fillRound(comp, clip, x + 20, y + 20, 10, 10, 5, kMint, 255);
            tx += 18.0f;
        }
        text(comp, Face::BoldSmall, label, tx, y + 32.0f, live ? kMint : kCream);
    }
}

/// Art for apps the PC has no picture for: dusk gradient, a low moon, the name.
void ShelfRenderer::drawFallbackArt(const std::string& title, int x, int y, int w, int h,
                                    bool large, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    const Clip clip{m_clip.x, m_clip.y, m_clip.x + m_clip.w, m_clip.y + m_clip.h};
    const int radius = large ? 16 : 10;
    fillGradientRound(comp, clip, x, y, w, h, radius, {38, 26, 70}, {120, 52, 92});
    // A low, half-set moon.
    const int moonR = w / 4;
    const int moonCx = x + w / 2, horizon = y + h * 58 / 100;
    Clip sky = clip;
    sky.y1 = std::min(clip.y1, horizon);
    fillRound(comp, sky, moonCx - moonR, horizon - moonR, 2 * moonR, 2 * moonR, moonR, kCoral, 200);
    fillRound(comp, clip, x + 6, horizon, w - 12, 2, 1, kCream, 160);

    const Face face = large ? Face::Title : Face::Bold;
    float base = 0.0f;
    const float lineH = faceHeight(f, face, base);
    const std::vector<std::string> lines = wrap(f, face, title, w - 28.0f, large ? 3 : 2);
    float ty = horizon + 24 + base;
    for (const std::string& line : lines) {
        const float tw = f.measureTextWidth(face, line.c_str());
        text(comp, face, line, x + (w - tw) / 2, ty, kCream);
        ty += lineH * 0.95f;
    }
}

void ShelfRenderer::drawLegend(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    const bool hasGame =
        s.selectedIndex >= 0 && s.selectedIndex < static_cast<int>(s.cards.size());
    const ShelfCard* card = hasGame ? &s.cards[s.selectedIndex] : nullptr;
    LegendEntry entries[6];
    size_t n = 0;
    if (card) {
        entries[n++] = {acceptIcon(s.crossIsAccept), card->running ? "Resume" : "Play"};
        entries[n++] = {UiAtlasIcon::Triangle, "Options"};
        entries[n++] = {UiAtlasIcon::Square, card->favorite ? "Unfavorite" : "Favorite"};
    }
    entries[n++] = {UiAtlasIcon::L3, sortLabel(s.library.sort)};
    entries[n++] = {backIcon(s.crossIsAccept), "PCs"};
    entries[n++] = {UiAtlasIcon::Options, "Settings"};
    const ps4::Rect bounds{0, kLegendTop + 22, 1920, 1080 - kLegendTop - 22};
    drawBottomLegend(comp, *m_fonts, m_atlasImg, bounds, entries, n);
    drawBottomLegendRightAligned(comp, *m_fonts, m_atlasImg, bounds, UiAtlasIcon::Touchpad, "Help");
}

void ShelfRenderer::drawSheet(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    comp.fillRect(0, 0, 1920, 1080, kInk.r, kInk.g, kInk.b, 150);
    const int w = 620, rowH = 66;
    const int h = 120 + static_cast<int>(s.sheet.items.size()) * rowH + 40;
    const int x = (1920 - w) / 2, y = (1080 - h) / 2;
    fillRound(comp, kScreen, x - 2, y - 2, w + 4, h + 4, 26, {110, 88, 140}, 160);
    fillRound(comp, kScreen, x, y, w, h, 24, kPanel, 250);

    std::string title;
    if (s.selectedIndex >= 0 && s.selectedIndex < static_cast<int>(s.cards.size())) {
        title = s.cards[s.selectedIndex].title;
    }
    title = truncateTextWithEllipsis(f, Face::Bold, title.c_str(), w - 80.0f);
    float base = 0.0f;
    const float lineH = faceHeight(f, Face::Regular, base);
    text(comp, Face::Bold, title, x + 40, y + 70, kCream);
    fillRound(comp, kScreen, x + 40, y + 92, 56, 5, 2, kCoral, 255);

    for (size_t i = 0; i < s.sheet.items.size(); ++i) {
        const int ry = y + 120 + static_cast<int>(i) * rowH;
        const bool sel = static_cast<int>(i) == s.sheet.selected;
        if (sel) {
            fillRound(comp, kScreen, x + 24, ry, w - 48, rowH - 10, 16, kCream, 240);
        }
        text(comp, Face::Regular, s.sheet.items[i], x + 48, ry + (rowH - 10 - lineH) / 2 + base,
             sel ? kInk : kCream);
    }
}

void ShelfRenderer::drawNotice(const ShelfRenderState& s, ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    comp.fillRect(0, 0, 1920, 1080, kInk.r, kInk.g, kInk.b, 170);
    const int w = 1040;
    float tb = 0.0f, rb = 0.0f;
    const float titleH = faceHeight(f, Face::Title, tb);
    const float lineH = faceHeight(f, Face::Regular, rb);
    const std::vector<std::string> titleLines = wrap(f, Face::Title, s.notice.title, w - 120.0f, 2);
    std::vector<std::string> body;
    for (const std::string& para : s.notice.lines) {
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
    fillRound(comp, kScreen, x - 2, y - 2, w + 4, h + 4, 30, {110, 88, 140}, 160);
    fillRound(comp, kScreen, x, y, w, h, 28, kPanel, 250);
    fillRound(comp, kScreen, x + 60, y + 44, 64, 6, 3, kCoral, 255);

    float ty = y + 70 + tb;
    for (const std::string& l : titleLines) {
        text(comp, Face::Title, l, x + 60, ty, kCream);
        ty += titleH;
    }
    ty += 24;
    for (const std::string& l : body) {
        if (!l.empty()) {
            text(comp, Face::Regular, l, x + 60, ty, kMuted);
        }
        ty += l.empty() ? lineH * 0.6f : lineH * 1.15f;
    }
    const int iconY = y + h - 76;
    drawAtlasIcon(comp, m_atlasImg, acceptIcon(s.crossIsAccept), ps4::Rect{x + 60, iconY, 40, 40});
    text(comp, Face::Regular, "OK", x + 112, iconY + 20 - lineH / 2 + rb, kCream);
}

} // namespace ui
