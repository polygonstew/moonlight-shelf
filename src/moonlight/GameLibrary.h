// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Favorites, play history and the filtered/sorted library view. Plain C++ with
// no PS4 SDK calls, so it is unit-tested on the build machine.

#ifndef MOONLIGHT_GAME_LIBRARY_H
#define MOONLIGHT_GAME_LIBRARY_H

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "moonlight/ApplicationCatalog.h"

namespace ml {

enum class LibraryTab : uint8_t { All, Favorites, Recent };
enum class LibrarySort : uint8_t { HostOrder, Name, MostPlayed };

struct GameStats {
    bool favorite = false;
    uint32_t playCount = 0;
    uint64_t lastPlayed = 0; ///< Launch sequence number; 0 = never.
    int64_t  lastTime = 0;   ///< UTC seconds of the last play; 0 = unknown.
};

class GameLibrary {
public:
    /// Replace the contents from `path`. A missing file leaves an empty library.
    void load(const std::string& path);
    /// Write atomically (temp file + rename).
    bool save(const std::string& path) const;

    GameStats stats(const std::string& hostKey, ApplicationId id) const;
    void toggleFavorite(const std::string& hostKey, ApplicationId id);
    void recordLaunch(const std::string& hostKey, ApplicationId id, int64_t nowUtc = 0);

    std::vector<ApplicationInfo> view(const std::string& hostKey,
                                      const std::vector<ApplicationInfo>& apps,
                                      LibraryTab tab, LibrarySort sort) const;

private:
    std::map<std::pair<std::string, ApplicationId>, GameStats> m_stats;
    uint64_t m_sequence = 0;
};

} // namespace ml

#endif // MOONLIGHT_GAME_LIBRARY_H
