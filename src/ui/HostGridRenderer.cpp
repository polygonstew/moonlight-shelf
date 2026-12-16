// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "HostGridRenderer.h"

#include "ShelfDraw.h"
#include "UiAtlas.h"
#include "UiRenderPrimitives.h"

#include <algorithm>
#include <cstdlib>

namespace ui {

namespace {

using namespace shelf;

// Layout (1920x1080): four cards a row, two rows on screen.
constexpr int kCardW = 384, kCardH = 300, kGapX = 32, kRowPitch = 332;
constexpr int kCardsY = 196;

struct Status {
    const char* text;
    Rgb color;
};

Status statusOf(const HostGridCardRenderState& c) {
    if (c.waking) {
        return {"Waking up...", P.accent};
    }
    if (c.availability == HostGridAvailability::Offline) {
        return {c.canWake ? "Asleep" : "Offline", mix(P.muted, P.ink, 0.35f)};
    }
    if (c.availability == HostGridAvailability::Stale) {
        return {"Checking...", P.muted};
    }
    if (!c.paired) {
        return {"Not paired yet", P.accent};
    }
    if (c.appRunning) {
        return {"Playing a game", P.live};
    }
    if (c.availability == HostGridAvailability::ManuallyAdded) {
        return {"Added by address", P.muted};
    }
    return {"Ready", P.live};
}

} // namespace

HostGridRenderer::HostGridRenderer() = default;

HostGridRenderer::~HostGridRenderer() {
    if (m_initialized) {
        shutdown();
    }
}

bool HostGridRenderer::initialize(ps4::FontRasterizer* fonts) {
    if (m_initialized) {
        return true;
    }
    if (!fonts) {
        return false;
    }
    m_fonts = fonts;
    loadPng("/app0/assets/images/ui_atlas.png", m_atlasImg);
    loadPng("/app0/assets/images/controller.png", m_controllerImg);
    m_initialized = true;
    return true;
}

void HostGridRenderer::shutdown() {
    for (ps4::CpuImage* img : {&m_atlasImg, &m_controllerImg}) {
        free(img->rgba);
        *img = ps4::CpuImage();
    }
    m_fonts = nullptr;
    m_initialized = false;
}

bool HostGridRenderer::isInitialized() const {
    return m_initialized;
}

int HostGridRenderer::firstVisibleRow(int selectedIndex, int cardCount) {
    const int rows = (cardCount + kColumns - 1) / kColumns;
    if (rows <= kVisibleRows || selectedIndex < 0) {
        return 0;
    }
    const int row = selectedIndex / kColumns;
    return std::min(std::max(0, row - kVisibleRows + 1), rows - kVisibleRows);
}

void HostGridRenderer::renderFull(const HostGridRenderState& s, ps4::UiCompositor& comp) {
    if (!m_fonts) {
        return;
    }
    useTheme(s.theme);
    drawBackdrop(comp, themeBackground());
    text(comp, Face::Title, "Your PCs", kMargin, 100.0f, P.text);
    drawCorner(comp, *m_fonts, m_controllerImg, s.connectedControllersMask, s.clock);

    const int count = static_cast<int>(s.hosts.size());
    if (count == 0) {
        drawEmpty(comp);
    } else {
        const int first = firstVisibleRow(s.selectedIndex, count);
        for (int i = first * kColumns; i < count && i < (first + kVisibleRows) * kColumns; ++i) {
            const int row = i / kColumns - first, col = i % kColumns;
            drawCard(s.hosts[i], kMargin + col * (kCardW + kGapX), kCardsY + row * kRowPitch, comp);
        }
        const int rows = (count + kColumns - 1) / kColumns;
        if (rows > kVisibleRows) {
            const int trackY = kCardsY, trackH = kVisibleRows * kRowPitch - (kRowPitch - kCardH);
            fillRound(comp, kScreen, 1816, trackY, 4, trackH, 2, P.text, 40);
            const int thumbH = trackH * kVisibleRows / rows;
            const int thumbY = trackY + (trackH - thumbH) * first / (rows - kVisibleRows);
            fillRound(comp, kScreen, 1816, thumbY, 4, thumbH, 2, P.text, 200);
        }
    }
    drawLegend(s, comp);
    if (s.sheet.open) {
        drawMenuSheet(comp, *m_fonts, s.sheetTitle, s.sheet.items, s.sheet.selected);
    }
    if (s.notice.open) {
        drawNoticeCard(comp, *m_fonts, m_atlasImg, s.notice.title, s.notice.lines, s.crossIsAccept);
    }
}

void HostGridRenderer::drawCard(const HostGridCardRenderState& card, int x, int y,
                                ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    const bool awake = card.availability != HostGridAvailability::Offline;

    if (card.selected) {
        focusRing(comp, kScreen, x, y, kCardW, kCardH, 20);
    } else {
        fillRound(comp, kScreen, x, y + 5, kCardW, kCardH, 20, {0, 0, 0}, 70);
    }
    fillRound(comp, kScreen, x, y, kCardW, kCardH, 20, P.panel, card.selected ? 250 : 225);

    // A small monitor. When the PC is awake its screen shows the moonset.
    const int sw = 220, sh = 132, sx = x + (kCardW - sw) / 2, sy = y + 34;
    const Rgb bezel = awake ? mix(P.text, P.muted, 0.3f) : mix(P.muted, P.ink, 0.55f);
    fillRound(comp, kScreen, sx, sy, sw, sh, 14, bezel, 255);
    const int ix = sx + 9, iy = sy + 9, iw = sw - 18, ih = sh - 18;
    if (awake) {
        fillGradientRound(comp, kScreen, ix, iy, iw, ih, 7, P.artTop, P.artBottom);
        const int horizon = iy + ih * 64 / 100, r = 30, cx = ix + iw / 2;
        Clip sky{ix, iy, ix + iw, horizon};
        fillRound(comp, sky, cx - r, horizon - r, 2 * r, 2 * r, r, P.accent, 235);
        fillRound(comp, kScreen, ix, horizon, iw, ih - (horizon - iy), 0, mix(P.ink, P.artTop, 0.5f), 255);
        fillRound(comp, kScreen, ix + 4, horizon - 1, iw - 8, 2, 1, P.text, 170);
    } else {
        fillRound(comp, kScreen, ix, iy, iw, ih, 7, P.ink, 255);
    }
    fillRound(comp, kScreen, x + kCardW / 2 - 14, sy + sh, 28, 18, 0, bezel, 255);
    fillRound(comp, kScreen, x + kCardW / 2 - 58, sy + sh + 18, 116, 10, 5, bezel, 255);

    const std::string name = truncateTextWithEllipsis(f, Face::Bold, card.name.c_str(),
                                                      kCardW - 56.0f);
    text(comp, Face::Bold, name, x + 28.0f, y + 238.0f, awake ? P.text : P.muted);

    const Status st = statusOf(card);
    fillRound(comp, kScreen, x + 28, y + 262, 12, 12, 6, st.color, 255);
    text(comp, Face::RegularSmall, st.text, x + 50.0f, y + 275.0f, st.color);
}

void HostGridRenderer::drawEmpty(ps4::UiCompositor& comp) {
    ps4::FontRasterizer& f = *m_fonts;
    const int w = 1000, x = (1920 - w) / 2, y = 330;
    fillRound(comp, kScreen, x, y, w, 300, 24, P.panel, 225);
    fillRound(comp, kScreen, x + 60, y + 56, 64, 6, 3, P.accent, 255);
    text(comp, Face::Title, "Looking for your PCs...", x + 60.0f, y + 130.0f, P.text);
    const std::vector<std::string> lines = wrap(
        f, Face::Regular,
        "Start Sunshine or Apollo on your PC. It shows up here by itself, "
        "or press Square to add it by its address.",
        w - 120.0f, 3);
    float ty = y + 190.0f;
    for (const std::string& line : lines) {
        text(comp, Face::Regular, line, x + 60.0f, ty, P.muted);
        ty += 40.0f;
    }
}

void HostGridRenderer::drawLegend(const HostGridRenderState& s, ps4::UiCompositor& comp) {
    LegendEntry entries[4];
    size_t n = 0;
    if (s.selectedIndex >= 0 && s.selectedIndex < static_cast<int>(s.hosts.size())) {
        const HostGridCardRenderState& card = s.hosts[s.selectedIndex];
        entries[n++] = {acceptIcon(s.crossIsAccept),
                        card.canWake ? "Wake PC" : card.paired ? "Connect" : "Pair"};
        entries[n++] = {UiAtlasIcon::Triangle, "Options"};
    }
    entries[n++] = {UiAtlasIcon::Square, "Add PC"};
    entries[n++] = {UiAtlasIcon::Options, "Settings"};
    const ps4::Rect bounds{0, kLegendTop + 22, 1920, 1080 - kLegendTop - 22};
    drawBottomLegend(comp, *m_fonts, m_atlasImg, bounds, entries, n);
    drawBottomLegendRightAligned(comp, *m_fonts, m_atlasImg, bounds, UiAtlasIcon::Touchpad, "Help");
}

} // namespace ui
