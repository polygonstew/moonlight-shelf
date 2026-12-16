// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

// Drawing helpers and palette shared by the Shelf screens (games and PCs):
// anti-aliased rounded shapes, straight-alpha blits, wrapped text, chips.
#ifndef UI_SHELF_DRAW_H
#define UI_SHELF_DRAW_H

#include "platform/ps4/FontRasterizer.h"
#include "platform/ps4/PngCpuDecode.h"
#include "platform/ps4/UiCompositor.h"
#include "ShelfThemes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace ui {
namespace shelf {

using Face = ps4::FontRasterizer::FontFace;

constexpr int kMargin = 96;     ///< TV safe area at the sides.
constexpr int kLegendTop = 958; ///< Where the button legend band starts.

struct Rgb { uint8_t r, g, b; };

/// The colours of one theme. The Shelf screens read the current one, P.
struct Palette {
    Rgb text;      ///< Titles and focused text.
    Rgb muted;     ///< Secondary text.
    Rgb accent;    ///< Rules, the moon, warnings.
    Rgb live;      ///< "Running" / "Ready" status.
    Rgb ink;       ///< Darkest tone: chips, shading, focus-ring gap.
    Rgb panel;     ///< Cards and dialogs.
    Rgb artTop;    ///< Drawn-cover gradient, top.
    Rgb artBottom; ///< Drawn-cover gradient, bottom.
};

struct ThemeInfo {
    const char* bgPath; ///< 1920x1080 backdrop in the package.
    Palette pal;
};

/// Colours and backdrop of theme `index` (see ShelfThemes.h for the names).
const ThemeInfo& themeInfo(int index);

/// The current theme's colours. Set by useTheme().
extern Palette P;
/// Switch to a theme: sets P and (re)loads its backdrop when it changed.
void useTheme(int index);
/// The current theme's 1920x1080 backdrop (empty if it failed to load).
const ps4::CpuImage& themeBackground();

struct Clip {
    int x0, y0, x1, y1;
};
constexpr Clip kScreen{0, 0, 1920, 1080};

/// Blend two colours: t = 0 gives a, t = 1 gives b.
inline Rgb mix(Rgb a, Rgb b, float t) {
    return {static_cast<uint8_t>(a.r + (b.r - a.r) * t), static_cast<uint8_t>(a.g + (b.g - a.g) * t),
            static_cast<uint8_t>(a.b + (b.b - a.b) * t)};
}

/// Decode a PNG from the package into `out` (left empty on failure).
void loadPng(const char* path, ps4::CpuImage& out);
/// Copy the 1920x1080 backdrop (or clear to ink), then shade the top bar and legend.
void drawBackdrop(ps4::UiCompositor& comp, const ps4::CpuImage& bg);
/// Shade the top bar and legend bands so text over any backdrop reads.
void shadeBands(ps4::UiCompositor& comp);
void blend(uint8_t* d, uint8_t r, uint8_t g, uint8_t b, int a);
float roundCoverage(float px, float py, float w, float h, float radius);
void fillRound(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w, int h,
               int radius, Rgb c, int alpha);
void fillGradientRound(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w,
                       int h, int radius, Rgb top, Rgb bottom);
void fillFade(ps4::UiCompositor& comp, int y, int h, Rgb c, int a0, int a1);
void blit(ps4::UiCompositor& comp, const Clip& clip, const uint8_t* src, int w, int h,
          int x, int y);
/// Focus ring: cream outline with an ink gap, around a w x h box at (x, y).
void focusRing(ps4::UiCompositor& comp, const Clip& clip, int x, int y, int w, int h,
               int radius);
float faceHeight(ps4::FontRasterizer& fonts, Face face, float& baseline);
std::vector<std::string> wrap(ps4::FontRasterizer& fonts, Face face, const std::string& text,
                              float maxW, int maxLines);
void text(ps4::UiCompositor& comp, Face face, const std::string& s, float x, float baseline,
          Rgb c);
/// A problem notice: dimmed screen, a card with a title, paragraphs and "OK".
void drawNoticeCard(ps4::UiCompositor& comp, ps4::FontRasterizer& f, const ps4::CpuImage& atlas,
                    const std::string& title, const std::vector<std::string>& lines,
                    bool crossIsAccept);
/// Top-right corner: the clock at the right margin, the connected
/// controllers before it. Returns the x where the corner begins.
float drawCorner(ps4::UiCompositor& comp, ps4::FontRasterizer& f, const ps4::CpuImage& controllerImg,
                 uint8_t controllerMask, const std::string& clock);
/// See-through dim for the in-stream overlay (keeps straight alpha).
void dimOverlay(ps4::UiCompositor& comp, int alpha);
/// A centred menu panel over a dimmed screen: a title and a list of items.
void drawMenuSheet(ps4::UiCompositor& comp, ps4::FontRasterizer& fonts, const std::string& title,
                   const std::vector<std::string>& items, int selected,
                   const std::string& footer = std::string(), bool dim = true);

/// Small controller-button label drawn as a rounded chip, e.g. "L1". Returns its width.
float chip(ps4::UiCompositor& comp, ps4::FontRasterizer& fonts, const char* label, float x,
           float centerY, Rgb c);

} // namespace shelf
} // namespace ui

#endif // UI_SHELF_DRAW_H
