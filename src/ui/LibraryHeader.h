// SPDX-License-Identifier: GPL-3.0-or-later
// Library tab strip shared by both App List presentations.

#ifndef UI_LIBRARY_HEADER_H
#define UI_LIBRARY_HEADER_H

#include <cstdio>

#include "UiRenderPrimitives.h"
#include "UiTheme.h"
#include "moonlight/GameLibrary.h"

namespace ui {

struct LibraryHeaderState {
    ml::LibraryTab tab = ml::LibraryTab::All;
    ml::LibrarySort sort = ml::LibrarySort::HostOrder;
    int total = 0;
    int favorites = 0;
    int recent = 0;

    bool operator==(const LibraryHeaderState& o) const {
        return tab == o.tab && sort == o.sort && total == o.total &&
               favorites == o.favorites && recent == o.recent;
    }
};

inline const char* sortLabel(ml::LibrarySort sort) {
    switch (sort) {
    case ml::LibrarySort::Name: return "Sort: A-Z";
    case ml::LibrarySort::MostPlayed: return "Sort: Most played";
    default: return "Sort: PC order";
    }
}

/// Tabs "All / Favorites / Recent" between the title and controller icons.
inline void drawLibraryTabs(ps4::UiCompositor& comp, ps4::FontRasterizer& fonts,
                            const LibraryHeaderState& state) {
    const char* names[3] = {"All", "Favorites", "Recent"};
    const int counts[3] = {state.total, state.favorites, state.recent};
    const float left = 850.0f, width = 200.0f, baseline = 100.0f;
    const auto face = ps4::FontRasterizer::FontFace::Regular;
    drawRightAlignedText(comp, fonts, face, "L1", left - 16.0f, baseline, 180, 200, 230);
    comp.drawText(face, "R1", left + width * 3 + 16.0f, baseline, 180, 200, 230);
    for (int i = 0; i < 3; ++i) {
        const bool active = static_cast<int>(state.tab) == i;
        const float x = left + width * i;
        char label[32];
        snprintf(label, sizeof(label), "%s  %d", names[i], counts[i]);
        const uint8_t shade = active ? 255 : 165;
        drawCenteredText(comp, fonts, face, label, x, width, baseline, shade, shade, shade);
        if (active) {
            comp.fillRect(static_cast<int>(x) + 24, 116, static_cast<int>(width) - 48, 5,
                          255, 255, 255, 255);
        }
    }
}

/// Gold five-point star drawn with scanlines (no font glyph needed).
inline void drawFavoriteStar(ps4::UiCompositor& comp, float cx, float cy, float r) {
    const float px[10] = {0.0f, 0.225f, 0.951f, 0.364f, 0.588f, 0.0f, -0.588f, -0.364f, -0.951f, -0.225f};
    const float py[10] = {-1.0f, -0.309f, -0.309f, 0.118f, 0.809f, 0.382f, 0.809f, 0.118f, -0.309f, -0.309f};
    for (int y = static_cast<int>(cy - r); y <= static_cast<int>(cy + r); ++y) {
        const float sy = (y + 0.5f - cy) / r;
        float xs[10];
        int n = 0;
        for (int i = 0; i < 10; ++i) {
            const int j = (i + 1) % 10;
            if ((py[i] <= sy) != (py[j] <= sy)) {
                xs[n++] = px[i] + (sy - py[i]) * (px[j] - px[i]) / (py[j] - py[i]);
            }
        }
        for (int a = 1; a < n; ++a) {
            for (int b = a; b > 0 && xs[b] < xs[b - 1]; --b) {
                const float t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t;
            }
        }
        for (int i = 0; i + 1 < n; i += 2) {
            const int x0 = static_cast<int>(cx + xs[i] * r + 0.5f);
            const int x1 = static_cast<int>(cx + xs[i + 1] * r + 0.5f);
            if (x1 > x0) {
                comp.fillRect(x0, y, x1 - x0, 1, 255, 204, 64, 255);
            }
        }
    }
}

} // namespace ui

#endif // UI_LIBRARY_HEADER_H
