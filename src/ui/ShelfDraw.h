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

#include <cstdint>
#include <string>
#include <vector>

namespace ui {
namespace shelf {

using Face = ps4::FontRasterizer::FontFace;

constexpr int kMargin = 96;     ///< TV safe area at the sides.
constexpr int kLegendTop = 958; ///< Where the button legend band starts.

struct Rgb { uint8_t r, g, b; };
constexpr Rgb kCream{251, 244, 234};
constexpr Rgb kMuted{196, 184, 210};
constexpr Rgb kCoral{243, 166, 145};
constexpr Rgb kMint{143, 227, 192};
constexpr Rgb kInk{20, 15, 42};
constexpr Rgb kPanel{30, 22, 54};

struct Clip {
    int x0, y0, x1, y1;
};
constexpr Clip kScreen{0, 0, 1920, 1080};

/// Decode a PNG from the package into `out` (left empty on failure).
void loadPng(const char* path, ps4::CpuImage& out);
/// Copy the 1920x1080 backdrop (or clear to ink), then shade the top bar and legend.
void drawBackdrop(ps4::UiCompositor& comp, const ps4::CpuImage& bg);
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
/// Small controller-button label drawn as a rounded chip, e.g. "L1". Returns its width.
float chip(ps4::UiCompositor& comp, ps4::FontRasterizer& fonts, const char* label, float x,
           float centerY, Rgb c);

} // namespace shelf
} // namespace ui

#endif // UI_SHELF_DRAW_H
