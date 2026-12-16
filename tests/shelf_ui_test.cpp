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

    // L2/R2 jump a screen of covers, clamped to the ends.
    PRESS(l2Pressed);
    assert(state().selectedIndex == 0);
    PRESS(r2Pressed);
    assert(state().selectedIndex == 4);

    // The clock and the "last played" words.
    const int64_t t = 1765000000; // 2025-12-06 05:46 UTC
    assert(formatClock(t, -5 * 3600, false) == "12:46 AM");
    assert(formatClock(t, -5 * 3600, true) == "00:46");
    assert(formatClock(t, 8 * 3600, false) == "1:46 PM");
    assert(formatClock(0, 0, false).empty());
    assert(lastPlayedText(t, t, 0) == "today");
    assert(lastPlayedText(t - 86400, t, 0) == "yesterday");
    assert(lastPlayedText(t - 3 * 86400, t, 0) == "3 days ago");
    assert(lastPlayedText(t - 20 * 86400, t, 0) == "2 weeks ago");
    assert(lastPlayedText(0, t, 0).empty());
    ui_.setClock(t, -5 * 3600, false);
    assert(state().clock == "12:46 AM");

    // Settings "Look" (row 6) walks the six themes, then Classic CrossBar,
    // then back round to the first theme, all live.
    PRESS(optionsPressed);
    assert(ui_.isSettingsOpen());
    {
        UiIntent open;
        assert(ui_.pollIntent(open) && open.type == UiIntentType::OpenSettings);
        SettingsViewState view; // what the app fills in from settings.ini
        view.presentationStyleIndex = 1;
        view.themeIndex = 0;
        ui_.setSettingsView(view);
    }
    for (int i = 0; i < 6; ++i) PRESS(downPressed);
    PRESS(rightPressed);
    assert(state().theme == 1);
    for (int i = 0; i < 4; ++i) PRESS(rightPressed);
    assert(state().theme == 5 && ui_.presentationStyle() == ml::PresentationStyle::Grid);
    PRESS(rightPressed);
    assert(ui_.presentationStyle() == ml::PresentationStyle::PlayStation);
    PRESS(rightPressed);
    assert(state().theme == 0 && ui_.presentationStyle() == ml::PresentationStyle::Grid);
    PRESS(leftPressed);
    assert(ui_.presentationStyle() == ml::PresentationStyle::PlayStation);
    PRESS(rightPressed);
    PRESS(backPressed);
    assert(!ui_.isSettingsOpen());
    UiIntent closed;
    while (ui_.pollIntent(closed)) {
    }

    // Empty Favorites after unfavoriting: Square in the Favorites tab.
    PRESS(r1Pressed);
    s = state();
    assert(s.cards.size() == 1);
    PRESS(squarePressed);
    s = state();
    assert(s.cards.empty() && s.selectedIndex == -1 && s.library.favorites == 0);
    PRESS(trianglePressed); // nothing to open a menu for
    assert(!state().sheet.open);

    // ---- The PC screen: X wakes a sleeping PC, Triangle opens the PC menu.
    ApplicationListView idle;
    idle.state = ml::ApplicationCatalogState::Idle;
    ui_.setApplicationListView(idle);
    assert(ui_.currentScreen() == UiScreen::HostList);
    std::vector<ml::Host> pcs(2, ml::Host());
    pcs[0].id = 1;
    pcs[0].displayName = "Living Room PC";
    pcs[0].availability = ml::HostAvailability::Online;
    pcs[0].pairingState = ml::HostPairingState::Paired;
    pcs[1].id = 2;
    pcs[1].displayName = "GeekBox";
    pcs[1].availability = ml::HostAvailability::Offline;
    pcs[1].pairingState = ml::HostPairingState::Paired;
    pcs[1].macAddress = "aa:bb:cc:dd:ee:ff";
    ui_.setHosts(pcs);
    auto hosts = [] {
        HostGridRenderState h;
        assert(ui_.buildHostGridRenderState(h));
        return h;
    };
    HostGridRenderState h = hosts();
    assert(h.hosts.size() == 2 && !h.hosts[0].canWake && h.hosts[1].canWake);
    PRESS(rightPressed);
    assert(hosts().selectedIndex == 1);
    PRESS(acceptPressed);
    UiIntent wake;
    assert(ui_.pollIntent(wake) && wake.type == UiIntentType::WakeHost && wake.hostId == 2);
    ui_.setWakingHosts({2});
    assert(hosts().hosts[1].waking);

    PRESS(trianglePressed);
    h = hosts();
    assert(h.sheet.open && h.sheetTitle == "GeekBox");
    assert(h.sheet.items.size() == 3 && h.sheet.items[0] == "Wake PC" &&
           h.sheet.items[1] == "Remove PC" && h.sheet.items[2] == "Close");
    PRESS(downPressed);
    PRESS(acceptPressed); // Remove PC -> the usual "are you sure" box
    assert(!hosts().sheet.open && ui_.isDeleteConfirmOpen());
    PRESS(backPressed);
    assert(!ui_.isDeleteConfirmOpen());
    while (ui_.pollIntent(wake)) {
    }

    PRESS(leftPressed);
    PRESS(trianglePressed);
    h = hosts();
    assert(h.sheet.items.size() == 3 && h.sheet.items[0] == "Connect" &&
           h.sheet.items[1] == "Remove PC");
    PRESS(acceptPressed);
    assert(ui_.pollIntent(wake) && wake.type == UiIntentType::ActivateHost && wake.hostId == 1);

    // A notice shows (and is dismissed) on the PC screen too.
    ui_.showNotice("Can't wake this PC yet", {"Turn it on by hand once."});
    assert(hosts().notice.open);
    PRESS(rightPressed); // swallowed
    assert(hosts().selectedIndex == 0);
    PRESS(acceptPressed);
    assert(!hosts().notice.open);
    puts("shelf ui: ok");
}
