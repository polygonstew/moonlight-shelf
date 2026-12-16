#include "moonlight/GameLibrary.h"

#include <cassert>
#include <cstdio>

using namespace ml;

static std::string ids(const std::vector<ApplicationInfo>& v) {
    std::string s;
    for (const auto& a : v) s += std::to_string(a.id);
    return s;
}

int main() {
    const std::vector<ApplicationInfo> apps = {
        {1, "charlie", false}, {2, "Alpha", false}, {3, "bravo", false}};
    GameLibrary lib;
    assert(ids(lib.view("pc", apps, LibraryTab::All, LibrarySort::HostOrder)) == "123");
    assert(ids(lib.view("pc", apps, LibraryTab::All, LibrarySort::Name)) == "231");
    assert(lib.view("pc", apps, LibraryTab::Favorites, LibrarySort::Name).empty());

    lib.toggleFavorite("pc", 3);
    lib.recordLaunch("pc", 1);
    lib.recordLaunch("pc", 3);
    lib.recordLaunch("pc", 3);
    lib.recordLaunch("pc", 1);
    lib.recordLaunch("pc", 1);
    lib.recordLaunch("pc", 3);
    lib.recordLaunch("pc", 3);
    assert(ids(lib.view("pc", apps, LibraryTab::Favorites, LibrarySort::HostOrder)) == "3");
    assert(ids(lib.view("pc", apps, LibraryTab::Recent, LibrarySort::Name)) == "31");
    assert(ids(lib.view("pc", apps, LibraryTab::All, LibrarySort::MostPlayed)) == "312");
    assert(lib.view("other", apps, LibraryTab::Recent, LibrarySort::Name).empty());

    assert(lib.save("library_test.txt"));
    GameLibrary again;
    again.load("library_test.txt");
    assert(again.stats("pc", 3).favorite && again.stats("pc", 3).playCount == 4);
    again.recordLaunch("pc", 2);
    assert(ids(again.view("pc", apps, LibraryTab::Recent, LibrarySort::Name)) == "231");
    again.toggleFavorite("pc", 3);
    assert(!again.stats("pc", 3).favorite);
    remove("library_test.txt");

    // Play times survive a save, and a 2.0x file without them still loads.
    GameLibrary timed;
    timed.recordLaunch("pc", 7, 1765000000);
    assert(timed.save("library_test.txt"));
    GameLibrary timedAgain;
    timedAgain.load("library_test.txt");
    assert(timedAgain.stats("pc", 7).lastTime == 1765000000);
    FILE* old = fopen("library_test.txt", "w");
    fputs("pc 9 1 3 12\n", old);
    fclose(old);
    timedAgain.load("library_test.txt");
    assert(timedAgain.stats("pc", 9).playCount == 3 && timedAgain.stats("pc", 9).lastTime == 0);
    remove("library_test.txt");

    again.load("does-not-exist");
    assert(again.stats("pc", 1).playCount == 0);
    puts("library: ok");
}
