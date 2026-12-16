// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

// Theme names and ids, shared by the menus (Settings "Look" row) and the
// drawing code. Colours and backdrops live in ShelfDraw.cpp.
#ifndef UI_SHELF_THEMES_H
#define UI_SHELF_THEMES_H

#include <cstring>

namespace ui {
namespace shelf {

constexpr int kThemeCount = 6;

struct ThemeName {
    const char* id;   ///< Stored in settings.ini as theme=<id>.
    const char* name; ///< Shown in Settings.
};

constexpr ThemeName kThemeNames[kThemeCount] = {
    {"moonset", "Moonset"}, {"midnight", "Midnight"}, {"synthwave", "Synthwave"},
    {"aurora", "Aurora"},   {"ember", "Ember"},       {"mono", "Mono"},
};

/// Theme index for a settings.ini id; 0 (Moonset) when unknown.
inline int themeIndexForId(const char* id) {
    for (int i = 0; id && i < kThemeCount; ++i) {
        if (strcmp(id, kThemeNames[i].id) == 0) {
            return i;
        }
    }
    return 0;
}

inline const char* themeId(int index) {
    return kThemeNames[(index >= 0 && index < kThemeCount) ? index : 0].id;
}

inline const char* themeName(int index) {
    return kThemeNames[(index >= 0 && index < kThemeCount) ? index : 0].name;
}

} // namespace shelf
} // namespace ui

#endif // UI_SHELF_THEMES_H
