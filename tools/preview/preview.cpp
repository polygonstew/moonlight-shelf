// Renders the real Shelf UI on a PC and writes PPM screenshots, so layout work
// does not need a console. Run through tools/preview/run.sh.
#include <cstdio>
#include <string>
#include <vector>

#include "platform/ps4/FontRasterizer.h"
#include "platform/ps4/UiCompositor.h"
#include "ui/AppGridRenderer.h"

static void shot(ui::AppGridRenderer& grid, ps4::UiCompositor& comp,
                 const ui::AppGridRenderState& state, const std::string& path) {
    grid.renderFull(state, comp);
    FILE* f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n1920 1080\n255\n");
    const uint8_t* px = comp.pixels();
    for (int i = 0; i < 1920 * 1080; ++i) fwrite(px + i * 4, 1, 3, f);
    fclose(f);
}

int main(int argc, char** argv) {
    const std::string art = argv[1], out = argv[2];
    ps4::FontRasterizer fonts;
    ps4::UiCompositor comp;
    ui::AppGridRenderer grid;
    if (!fonts.initialize() || !comp.initialize(1920, 1080, &fonts) || !grid.initialize(&fonts)) {
        fputs("init failed\n", stderr);
        return 1;
    }
    const char* titles[] = {"Desktop", "Steam Big Picture", "Harbor Lights",
        "Iron Orchard", "Comet Courier", "Salt and Cinder", "Paper Kingdom",
        "Night Ferry", "Glass Summit", "Rust Valley Rally", "Tidewater",
        "The Long Stair"};
    std::vector<ps4::CpuPngImage> images(12);
    ui::AppGridRenderState state;
    state.hostName = "Living Room PC";
    state.connectedControllersMask = 3;
    for (int i = 0; i < 12; ++i) {
        ui::AppGridCardRenderState c;
        c.id = i + 1;
        c.title = titles[i];
        c.favorite = i == 2 || i == 4;
        c.playCount = i == 2 ? 14 : i % 3;
        c.running = i == 5;
        if (ps4::decodePngToCpu((art + "/" + std::to_string(i) + ".png").c_str(), images[i]))
            c.artwork = &images[i];
        state.cards.push_back(std::move(c));
    }
    state.library.total = 12;
    state.library.favorites = 2;
    state.library.recent = 9;
    state.selectedIndex = 2;
    state.cards[2].selected = true;
    shot(grid, comp, state, out + "/library.ppm");

    state.cards[2].selected = false;
    state.cards.clear();
    state.selectedIndex = -1;
    state.library.tab = ml::LibraryTab::Favorites;
    state.library.favorites = 0;
    shot(grid, comp, state, out + "/empty.ppm");
    return 0;
}
