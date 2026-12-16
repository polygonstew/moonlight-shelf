// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

// The PC picker ("Your PCs"): one card per Sunshine/Apollo host, drawn in the
// same style as the game shelf. Pure CPU drawing from a plain state struct.
#ifndef UI_HOST_GRID_RENDERER_H
#define UI_HOST_GRID_RENDERER_H

#include <cstdint>
#include <string>
#include <vector>

#include "platform/ps4/UiCompositor.h" // ps4::UiCompositor, ps4::CpuImage
#include "ShelfRenderer.h"              // ui::ShelfSheet

namespace ps4 {
class FontRasterizer;
}

namespace ui {

enum class HostGridAvailability : uint8_t {
    Online,
    Stale,
    Offline,
    ManuallyAdded
};

struct HostGridCardRenderState {
    std::string name;
    bool paired = false;
    HostGridAvailability availability = HostGridAvailability::Offline;
    bool appRunning = false;
    bool selected = false;
    bool canWake = false; ///< The PC's MAC is known, so Wake-on-LAN can be sent.
    bool waking = false;  ///< A wake packet was sent recently.

    bool operator==(const HostGridCardRenderState& o) const {
        return name == o.name && paired == o.paired && availability == o.availability &&
               appRunning == o.appRunning && selected == o.selected &&
               canWake == o.canWake && waking == o.waking;
    }
};

struct HostGridRenderState {
    std::vector<HostGridCardRenderState> hosts;
    int selectedIndex = -1;               ///< Index into `hosts` (-1 = none).
    bool crossIsAccept = true;            ///< System Enter Button Assignment.
    uint8_t connectedControllersMask = 1; ///< Bit 0 = P1, etc.
    int theme = 0;                        ///< shelf::themeInfo index.
    std::string clock;                    ///< "9:41 PM"; empty hides the clock.
    ShelfSheet sheet;                     ///< The Triangle PC menu.
    ShelfNotice notice;                   ///< A problem notice (e.g. can't wake).
    std::string sheetTitle;               ///< The PC's name, over its menu.

    bool operator==(const HostGridRenderState& o) const {
        return hosts == o.hosts && selectedIndex == o.selectedIndex && theme == o.theme &&
               clock == o.clock && sheet == o.sheet && notice == o.notice &&
               sheetTitle == o.sheetTitle &&
               crossIsAccept == o.crossIsAccept &&
               connectedControllersMask == o.connectedControllersMask;
    }
};

class HostGridRenderer {
public:
    static constexpr int kColumns = 4;
    static constexpr int kVisibleRows = 2;

    HostGridRenderer();
    ~HostGridRenderer();
    HostGridRenderer(const HostGridRenderer&) = delete;
    HostGridRenderer& operator=(const HostGridRenderer&) = delete;

    bool initialize(ps4::FontRasterizer* fonts);
    void shutdown();
    bool isInitialized() const;

    int columns() const { return kColumns; }

    /// First card row on screen: the focused row always stays in view.
    static int firstVisibleRow(int selectedIndex, int cardCount);

    void renderFull(const HostGridRenderState& state, ps4::UiCompositor& comp);

private:
    void drawCard(const HostGridCardRenderState& card, int x, int y, ps4::UiCompositor& comp);
    void drawEmpty(ps4::UiCompositor& comp);
    void drawLegend(const HostGridRenderState& state, ps4::UiCompositor& comp);

    ps4::FontRasterizer* m_fonts = nullptr;
    ps4::CpuImage m_atlasImg;
    ps4::CpuImage m_controllerImg;
    bool m_initialized = false;
};

} // namespace ui

#endif // UI_HOST_GRID_RENDERER_H
