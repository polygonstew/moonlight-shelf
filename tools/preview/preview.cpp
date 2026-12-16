// Renders the real Shelf screen on a PC and writes PPM screenshots, so layout
// work and README images do not need a console. Run tools/preview/run.sh.
#include <cstdio>
#include <string>
#include <vector>

#include "platform/ps4/FontRasterizer.h"
#include "platform/ps4/UiCompositor.h"
#include "ui/ShelfRenderer.h"
#include "ui/HostGridRenderer.h"
#include "ui/ShelfThemes.h"
#include "ui/ShelfDraw.h"
#include <cstring>

static void shot(ui::ShelfRenderer& shelf, ps4::UiCompositor& comp,
                 const ui::ShelfRenderState& state, const std::string& path) {
    shelf.renderFull(state, comp);
    FILE* f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n1920 1080\n255\n");
    const uint8_t* px = comp.pixels();
    for (int i = 0; i < 1920 * 1080; ++i) fwrite(px + i * 4, 1, 3, f);
    fclose(f);
}

static void select(ui::ShelfRenderState& s, int index) {
    for (auto& c : s.cards) c.selected = false;
    s.selectedIndex = index;
    if (index >= 0) s.cards[index].selected = true;
}

int main(int argc, char** argv) {
    const std::string covers = argv[1], out = argv[2];
    ps4::FontRasterizer fonts;
    ps4::UiCompositor comp;
    ui::ShelfRenderer shelf;
    if (!fonts.initialize() || !comp.initialize(1920, 1080, &fonts) || !shelf.initialize(&fonts)) {
        fputs("init failed\n", stderr);
        return 1;
    }
    const char* titles[] = {"SuperTuxKart", "Xonotic", "The Battle for Wesnoth", "Mindustry",
        "Warzone 2100", "Red Eclipse 2", "SuperTux", "Hedgewars", "OpenTTD", "Neverball"};
    std::vector<ps4::CpuPngImage> art(10);
    ui::ShelfRenderState s;
    s.hostName = "Living Room PC";
    s.connectedControllersMask = 3;
    s.clock = "9:41 PM";
    auto add = [&](const char* title, const ps4::CpuPngImage* img) {
        ui::ShelfCard c;
        c.id = static_cast<ml::ApplicationId>(s.cards.size() + 1);
        c.title = title;
        c.artwork = img;
        s.cards.push_back(c);
    };
    add("Desktop", nullptr);
    for (int i = 0; i < 10; ++i) {
        char path[512];
        snprintf(path, sizeof(path), "%s/%02d.jpg", covers.c_str(), i);
        add(titles[i], ps4::decodePngToCpu(path, art[i]) ? &art[i] : nullptr);
    }
    for (int i = 0; i < 10; ++i) add(titles[i], &art[(i + 4) % 10]); // a longer shelf
    s.cards[3].favorite = true;
    s.cards[3].playCount = 14;
    s.cards[3].lastPlayed = "yesterday";
    s.cards[1].favorite = true;
    s.cards[1].playCount = 6;
    s.cards[6].running = true;
    s.cards[6].playCount = 3;
    s.cards[9].playCount = 1;
    s.library.total = static_cast<int>(s.cards.size());
    s.library.favorites = 2;
    s.library.recent = 4;
    s.library.sort = ml::LibrarySort::Name;

    select(s, 3);
    shot(shelf, comp, s, out + "/library.ppm");

    select(s, 6);
    s.sheet.open = true;
    s.sheet.items = {"Resume", "Add to Favorites", "Quit game on PC", "Close"};
    s.sheet.selected = 2;
    shot(shelf, comp, s, out + "/menu.ppm");
    s.sheet.open = false;

    select(s, 9);
    s.notice.open = true;
    s.notice.title = "Living Room PC won't let this PS4 start games";
    s.notice.lines = {"The PC said: Permission denied.",
        "On the PC, open https://192.168.0.114:47990, find this PS4 in the client list "
        "and turn on Launch apps and Quit apps. Then try again."};
    shot(shelf, comp, s, out + "/notice.ppm");
    s.notice.open = false;

    select(s, 0);
    shot(shelf, comp, s, out + "/fallback.ppm");

    // The library in every theme (montaged into themes.png by run.sh).
    select(s, 3);
    for (int t = 0; t < ui::shelf::kThemeCount; ++t) {
        s.theme = t;
        shot(shelf, comp, s, out + "/theme-" + ui::shelf::themeId(t) + ".ppm");
    }
    s.theme = 0;

    ui::HostGridRenderer hosts;
    hosts.initialize(&fonts);
    ui::HostGridRenderState h;
    h.connectedControllersMask = 3;
    h.clock = "9:41 PM";
    const char* pcs[] = {"Living Room PC", "GeekBox", "Den PC", "Office Laptop"};
    for (int i = 0; i < 4; ++i) {
        ui::HostGridCardRenderState c;
        c.name = pcs[i];
        c.paired = i < 3;
        c.availability = i < 2 ? ui::HostGridAvailability::Online : ui::HostGridAvailability::Offline;
        c.appRunning = i == 0;
        c.selected = i == 0;
        c.canWake = i == 2;
        c.waking = false;
        h.hosts.push_back(c);
    }
    h.selectedIndex = 0;
    auto save = [&](const std::string& path) {
        FILE* f = fopen(path.c_str(), "wb");
        fprintf(f, "P6\n1920 1080\n255\n");
        for (int i = 0; i < 1920 * 1080; ++i) fwrite(comp.pixels() + i * 4, 1, 3, f);
        fclose(f);
    };
    hosts.renderFull(h, comp);
    save(out + "/hosts.ppm");
    // The sleeping PC focused, waking, with its Triangle menu open.
    h.hosts[0].selected = false;
    h.hosts[2].selected = true;
    h.hosts[2].waking = true;
    h.selectedIndex = 2;
    h.sheet.open = true;
    h.sheet.items = {"Wake PC", "Remove PC", "Close"};
    h.sheetTitle = "Den PC";
    hosts.renderFull(h, comp);
    save(out + "/hosts-menu.ppm");
    h = ui::HostGridRenderState();
    hosts.renderFull(ui::HostGridRenderState(), comp);
    save(out + "/hosts-empty.ppm");

    // The in-stream quick menu, blended over a "game frame" the way the GPU
    // does it (straight alpha), so the see-through dim can be checked.
    {
        ps4::UiCompositor overlay;
        overlay.initialize(1920, 1080, &fonts);
        memset(overlay.pixelsWritable(), 0, static_cast<size_t>(overlay.pitch()) * 1080);
        ui::shelf::useTheme(0);
        ui::shelf::dimOverlay(overlay, 140);
        ui::shelf::drawMenuSheet(overlay, fonts, "SuperTuxKart",
                                 {"Back to game", "Mouse mode: Off", "Stream stats: Off",
                                  "Leave stream", "Quit game on PC"},
                                 0, "On Living Room PC  \xC2\xB7  hold L3 + R3 for this menu", false);
        const ps4::CpuPngImage& game = art[0];
        uint8_t* dst = comp.pixelsWritable();
        for (int y = 0; y < 1080; ++y) {
            for (int x = 0; x < 1920; ++x) {
                // Fill the frame from the cover's middle band (stand-in for video).
                const int sx = x * static_cast<int>(game.width) / 1920;
                const int sy = static_cast<int>(game.height) / 4 + y * static_cast<int>(game.height) / 2 / 1080;
                const uint8_t* g = game.rgba + static_cast<size_t>(sy) * game.pitch + sx * 4;
                const uint8_t* o = overlay.pixels() + static_cast<size_t>(y) * overlay.pitch() + x * 4;
                uint8_t* d = dst + static_cast<size_t>(y) * comp.pitch() + x * 4;
                for (int c = 0; c < 3; ++c) d[c] = static_cast<uint8_t>((o[c] * o[3] + g[c] * (255 - o[3])) / 255);
                d[3] = 255;
            }
        }
        save(out + "/quick-menu.ppm");
    }
    return 0;
}
