// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// === ShelfRenderer.h ========================================================
//
// The game library screen: the focused game's box art and details on the
// left, a 3:4 cover grid on the right, tabs in the top bar, and the game menu
// and problem notices drawn over it. Pure drawing into the CPU UiCompositor;
// UiManager owns the state and builds a ShelfRenderState each frame.
// =============================================================================

#ifndef UI_SHELF_RENDERER_H
#define UI_SHELF_RENDERER_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "platform/ps4/UiCompositor.h"
#include "platform/ps4/PngCpuDecode.h"
#include "moonlight/ApplicationCatalog.h"
#include "LibraryHeader.h"

namespace ps4 {
class FontRasterizer;
}

namespace ui {

struct ShelfCard {
    ml::ApplicationId id = 0;
    std::string title;
    bool running = false;
    bool connecting = false;
    bool quitting = false;
    bool waitingToLaunch = false;
    bool selected = false;
    bool favorite = false;
    uint32_t playCount = 0;
    std::string lastPlayed;     ///< "2 days ago"; empty when never played.
    std::string quitStatusText; ///< Launch or quit progress shown on the card.
    /// Box art owned by MoonlightApp's runtime artwork map; null = no art yet.
    const ps4::CpuPngImage* artwork = nullptr;

    bool operator==(const ShelfCard& o) const {
        return id == o.id && title == o.title && running == o.running &&
               connecting == o.connecting && quitting == o.quitting &&
               waitingToLaunch == o.waitingToLaunch && selected == o.selected &&
               favorite == o.favorite && playCount == o.playCount &&
               lastPlayed == o.lastPlayed && quitStatusText == o.quitStatusText &&
               artwork == o.artwork;
    }
};

/// The Triangle game menu.
struct ShelfSheet {
    bool open = false;
    int selected = 0;
    std::vector<std::string> items;
    bool operator==(const ShelfSheet& o) const {
        return open == o.open && selected == o.selected && items == o.items;
    }
};

/// A problem explained in plain words, with what to do about it.
struct ShelfNotice {
    bool open = false;
    std::string title;
    std::vector<std::string> lines;
    bool operator==(const ShelfNotice& o) const {
        return open == o.open && title == o.title && lines == o.lines;
    }
};

struct ShelfRenderState {
    std::vector<ShelfCard> cards;
    int selectedIndex = -1;
    std::string hostName;
    bool loading = false;
    bool crossIsAccept = true;
    uint8_t connectedControllersMask = 1;
    LibraryHeaderState library;
    ShelfSheet sheet;
    ShelfNotice notice;
    int theme = 0;      ///< shelf::themeInfo index.
    std::string clock;  ///< "9:41 PM"; empty hides the clock.

    bool operator==(const ShelfRenderState& o) const {
        return cards == o.cards && selectedIndex == o.selectedIndex &&
               hostName == o.hostName && loading == o.loading &&
               crossIsAccept == o.crossIsAccept &&
               connectedControllersMask == o.connectedControllersMask &&
               library == o.library && sheet == o.sheet && notice == o.notice &&
               theme == o.theme && clock == o.clock;
    }
};

class ShelfRenderer {
public:
    static constexpr int kColumns = 6;
    static constexpr int kVisibleRows = 3;

    ShelfRenderer();
    ~ShelfRenderer();
    ShelfRenderer(const ShelfRenderer&) = delete;
    ShelfRenderer& operator=(const ShelfRenderer&) = delete;

    bool initialize(ps4::FontRasterizer* fonts);
    void shutdown();
    bool isInitialized() const;

    int columns() const { return kColumns; }
    /// First grid row on screen; keeps the focused row in the middle.
    static int firstVisibleRow(int selectedIndex, int cardCount);

    void renderFull(const ShelfRenderState& state, ps4::UiCompositor& comp);

    /// Drop scaled art copies (call when the catalog's artwork is cleared).
    void clearArtCache();

private:
    struct Scaled {
        const uint8_t* source = nullptr;
        uint32_t sourceW = 0, sourceH = 0, sample = 0;
        int w = 0, h = 0;
        std::vector<uint8_t> rgba; ///< Straight alpha, rounded corners baked in.
    };

    const Scaled& scaledArt(const ps4::CpuPngImage& img, int w, int h, int radius);
    void drawTopBar(const ShelfRenderState& s, ps4::UiCompositor& comp);
    void drawHero(const ShelfRenderState& s, ps4::UiCompositor& comp);
    void drawGrid(const ShelfRenderState& s, ps4::UiCompositor& comp);
    void drawTile(const ShelfCard& card, int x, int y, ps4::UiCompositor& comp);
    void drawFallbackArt(const std::string& title, int x, int y, int w, int h,
                         bool large, ps4::UiCompositor& comp);
    void drawLegend(const ShelfRenderState& s, ps4::UiCompositor& comp);
    void drawSheet(const ShelfRenderState& s, ps4::UiCompositor& comp);
    void drawNotice(const ShelfRenderState& s, ps4::UiCompositor& comp);

    ps4::FontRasterizer* m_fonts = nullptr;
    ps4::CpuImage m_atlasImg;
    ps4::CpuImage m_controllerImg;
    std::map<std::pair<const uint8_t*, int>, Scaled> m_artCache;

    /// Theme backdrop with the focused game's cover glowing behind the hero.
    /// Rebuilt only when the theme or the focused cover changes.
    void composeBackdrop(const ShelfRenderState& s, ps4::UiCompositor& comp);
    std::vector<uint8_t> m_backdrop;
    const uint8_t* m_backdropArt = nullptr;
    uint32_t m_backdropSample = 0;
    int m_backdropTheme = -1;
    ps4::Rect m_clip{0, 0, 1920, 1080}; ///< Clip for tile drawing.
    bool m_initialized = false;
};

} // namespace ui

#endif // UI_SHELF_RENDERER_H
