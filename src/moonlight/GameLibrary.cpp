// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "GameLibrary.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace ml {

namespace {

bool nameLess(const ApplicationInfo& a, const ApplicationInfo& b) {
    return std::lexicographical_compare(
        a.name.begin(), a.name.end(), b.name.begin(), b.name.end(),
        [](unsigned char x, unsigned char y) {
            return std::tolower(x) < std::tolower(y);
        });
}

} // namespace

void GameLibrary::load(const std::string& path) {
    m_stats.clear();
    m_sequence = 0;
    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        return;
    }
    // One game per line: hostKey appId favorite playCount lastPlayed [lastTime]
    // (lastTime arrived in 2.10; older files simply lack it).
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char host[128];
        unsigned long id = 0, fav = 0, count = 0;
        unsigned long long last = 0;
        long long when = 0;
        if (sscanf(line, "%127s %lu %lu %lu %llu %lld", host, &id, &fav, &count,
                   &last, &when) < 5) {
            continue;
        }
        GameStats& s = m_stats[{host, static_cast<ApplicationId>(id)}];
        s.favorite = fav != 0;
        s.playCount = static_cast<uint32_t>(count);
        s.lastPlayed = last;
        s.lastTime = when > 0 ? when : 0;
        m_sequence = std::max<uint64_t>(m_sequence, last);
    }
    fclose(f);
}

bool GameLibrary::save(const std::string& path) const {
    const std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) {
        return false;
    }
    bool ok = true;
    for (const auto& entry : m_stats) {
        const GameStats& s = entry.second;
        ok = fprintf(f, "%s %lu %d %lu %llu %lld\n", entry.first.first.c_str(),
                     static_cast<unsigned long>(entry.first.second),
                     s.favorite ? 1 : 0,
                     static_cast<unsigned long>(s.playCount),
                     static_cast<unsigned long long>(s.lastPlayed),
                     static_cast<long long>(s.lastTime)) > 0 && ok;
    }
    ok = fclose(f) == 0 && ok;
    return ok && rename(tmp.c_str(), path.c_str()) == 0;
}

GameStats GameLibrary::stats(const std::string& hostKey, ApplicationId id) const {
    auto it = m_stats.find({hostKey, id});
    return it == m_stats.end() ? GameStats() : it->second;
}

void GameLibrary::toggleFavorite(const std::string& hostKey, ApplicationId id) {
    if (hostKey.empty()) {
        return;
    }
    GameStats& s = m_stats[{hostKey, id}];
    s.favorite = !s.favorite;
}

void GameLibrary::recordLaunch(const std::string& hostKey, ApplicationId id, int64_t nowUtc) {
    if (hostKey.empty()) {
        return;
    }
    GameStats& s = m_stats[{hostKey, id}];
    ++s.playCount;
    s.lastPlayed = ++m_sequence;
    if (nowUtc > 0) {
        s.lastTime = nowUtc;
    }
}

std::vector<ApplicationInfo> GameLibrary::view(
    const std::string& hostKey, const std::vector<ApplicationInfo>& apps,
    LibraryTab tab, LibrarySort sort) const {
    std::vector<ApplicationInfo> out;
    for (const ApplicationInfo& app : apps) {
        const GameStats s = stats(hostKey, app.id);
        if ((tab == LibraryTab::Favorites && !s.favorite) ||
            (tab == LibraryTab::Recent && s.lastPlayed == 0)) {
            continue;
        }
        out.push_back(app);
    }
    if (tab == LibraryTab::Recent) {
        std::stable_sort(out.begin(), out.end(),
            [&](const ApplicationInfo& a, const ApplicationInfo& b) {
                return stats(hostKey, a.id).lastPlayed >
                       stats(hostKey, b.id).lastPlayed;
            });
    } else if (sort == LibrarySort::Name) {
        std::stable_sort(out.begin(), out.end(), nameLess);
    } else if (sort == LibrarySort::MostPlayed) {
        std::stable_sort(out.begin(), out.end(),
            [&](const ApplicationInfo& a, const ApplicationInfo& b) {
                return stats(hostKey, a.id).playCount >
                       stats(hostKey, b.id).playCount;
            });
    }
    return out;
}

} // namespace ml
