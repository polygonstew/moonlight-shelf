// Drives UiManager like a controller would and checks the Shelf screen state:
// tabs, favorites, the Triangle game menu and problem notices.
#include "ui/UiManager.h"

#include <cassert>
#include <cstdio>

using namespace ui;

static UiManager ui_;

static void press(void (*set)(UiInput&)) {
    UiInput in;
    set(in);
    ui_.processInput(in);
}
#define PRESS(field) press([](UiInput& i) { i.field = true; })

static ShelfRenderState state() {
    ShelfRenderState s;
    assert(ui_.buildShelfRenderState(s));
    return s;
}

int main() {
    assert(ui_.initialize().category == UiResultCategory::Success);
    ui_.setPresentationStyle(ml::PresentationStyle::Grid);
    ui_.setGridColumns(4, ShelfRenderer::kColumns);

    ApplicationListView view;
    view.hostId = 7;
    view.hostName = "Living Room PC";
    view.hostKey = "SERVER-1";
    view.state = ml::ApplicationCatalogState::Ready;
    const char* names[] = {"Desktop", "Xonotic", "SuperTux", "Hedgewars", "OpenTTD"};
    for (unsigned i = 0; i < 5; ++i) {
        view.applications.push_back({100 + i, names[i], i == 1});
    }
    ui_.setApplicationListView(view);
    assert(ui_.currentScreen() == UiScreen::AppList);

    ShelfRenderState s = state();
    assert(s.cards.size() == 5 && s.selectedIndex == 0 && !s.loading);
    assert(s.library.total == 5 && s.library.favorites == 0);

    // Triangle opens the game menu: Play, Add to Favorites, Close.
    PRESS(trianglePressed);
    s = state();
    assert(s.sheet.open && s.sheet.items.size() == 3);
    assert(s.sheet.items[0] == "Play" && s.sheet.items[1] == "Add to Favorites");
    PRESS(downPressed);
    PRESS(acceptPressed);
    s = state();
    assert(!s.sheet.open && s.cards[0].favorite && s.library.favorites == 1);

    // R1 to Favorites shows just that game; L1 goes back to All.
    PRESS(r1Pressed);
    s = state();
    assert(s.library.tab == ml::LibraryTab::Favorites && s.cards.size() == 1);
    PRESS(l1Pressed);
    s = state();
    assert(s.library.tab == ml::LibraryTab::All && s.cards.size() == 5);

    // The running game's menu offers Resume and Quit; Quit asks to confirm.
    PRESS(rightPressed);
    s = state();
    assert(s.selectedIndex == 1 && s.cards[1].running);
    PRESS(trianglePressed);
    s = state();
    assert(s.sheet.items.size() == 4 && s.sheet.items[0] == "Resume" &&
           s.sheet.items[2] == "Quit game on PC");
    PRESS(downPressed);
    PRESS(downPressed);
    PRESS(acceptPressed);
    assert(!state().sheet.open && ui_.isQuitAppConfirmOpen());
    PRESS(backPressed);
    assert(!ui_.isQuitAppConfirmOpen());

    // A notice swallows navigation until it is dismissed.
    ui_.showNotice("Living Room PC won't let this PS4 start games", {"The PC said: Permission denied."});
    PRESS(rightPressed);
    s = state();
    assert(s.notice.open && s.selectedIndex == 1);
    PRESS(acceptPressed);
    assert(!state().notice.open);
    UiIntent intent;
    while (ui_.pollIntent(intent)) {
    }

    // X launches the focused game.
    PRESS(acceptPressed);
    assert(ui_.pollIntent(intent));
    assert(intent.type == UiIntentType::ActivateApplication && intent.hostId == 7 &&
           intent.applicationId == 101);

    // L3 cycles the sort: A-Z puts Desktop, Hedgewars, OpenTTD, SuperTux, Xonotic.
    PRESS(l3Pressed);
    s = state();
    assert(s.library.sort == ml::LibrarySort::Name && s.cards[1].title == "Hedgewars");
    assert(s.cards[s.selectedIndex].id == 101); // focus follows the game, not the slot

    // Empty Favorites after unfavoriting: Square in the Favorites tab.
    PRESS(r1Pressed);
    s = state();
    assert(s.cards.size() == 1);
    PRESS(squarePressed);
    s = state();
    assert(s.cards.empty() && s.selectedIndex == -1 && s.library.favorites == 0);
    PRESS(trianglePressed); // nothing to open a menu for
    assert(!state().sheet.open);
    puts("shelf ui: ok");
}
