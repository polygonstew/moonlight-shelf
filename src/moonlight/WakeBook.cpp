// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "WakeBook.h"

#include <cstdio>
#include <cstring>

namespace ml {

namespace {

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

} // namespace

bool parseMacAddress(const std::string& text, uint8_t out[6]) {
    std::string t = text;
    while (!t.empty() && (t.back() == ' ' || t.back() == '\r' || t.back() == '\n')) t.pop_back();
    while (!t.empty() && t.front() == ' ') t.erase(0, 1);
    if (t.size() != 17) {
        return false;
    }
    bool nonZero = false;
    for (int i = 0; i < 6; ++i) {
        const int hi = hexValue(t[i * 3]), lo = hexValue(t[i * 3 + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        if (i < 5 && t[i * 3 + 2] != ':' && t[i * 3 + 2] != '-') {
            return false;
        }
        out[i] = static_cast<uint8_t>(hi * 16 + lo);
        nonZero = nonZero || out[i] != 0;
    }
    return nonZero;
}

std::string normalizeMacAddress(const std::string& text) {
    uint8_t mac[6];
    if (!parseMacAddress(text, mac)) {
        return std::string();
    }
    char buf[18];
    snprintf(buf, sizeof(buf), "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3],
             mac[4], mac[5]);
    return buf;
}

void buildMagicPacket(const uint8_t mac[6], uint8_t out[102]) {
    memset(out, 0xFF, 6);
    for (int i = 0; i < 16; ++i) {
        memcpy(out + 6 + i * 6, mac, 6);
    }
}

std::string subnetBroadcastFor(const std::string& ipv4) {
    unsigned a = 0, b = 0, c = 0, d = 0;
    char tail = 0;
    if (sscanf(ipv4.c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &tail) != 4 || a > 255 || b > 255 ||
        c > 255 || d > 255) {
        return std::string();
    }
    char buf[20];
    snprintf(buf, sizeof(buf), "%u.%u.%u.255", a, b, c);
    return buf;
}

void WakeBook::load(const std::string& path) {
    m_entries.clear();
    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char id[128] = {0}, mac[32] = {0}, ip[32] = {0};
        if (sscanf(line, "%127s %31s %31s", id, mac, ip) < 2) {
            continue;
        }
        const std::string norm = normalizeMacAddress(mac);
        if (!norm.empty()) {
            m_entries[id] = {norm, ip};
        }
    }
    fclose(f);
}

bool WakeBook::save(const std::string& path) const {
    const std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) {
        return false;
    }
    bool ok = true;
    for (const auto& e : m_entries) {
        ok = fprintf(f, "%s %s %s\n", e.first.c_str(), e.second.mac.c_str(),
                     e.second.lastIp.empty() ? "-" : e.second.lastIp.c_str()) > 0 && ok;
    }
    ok = fclose(f) == 0 && ok;
    return ok && rename(tmp.c_str(), path.c_str()) == 0;
}

bool WakeBook::remember(const std::string& serverId, const std::string& mac,
                        const std::string& lastIp) {
    const std::string norm = normalizeMacAddress(mac);
    if (serverId.empty() || serverId.find(' ') != std::string::npos || norm.empty()) {
        return false;
    }
    WakeEntry& e = m_entries[serverId];
    const std::string ip = lastIp.empty() ? e.lastIp : lastIp;
    if (e.mac == norm && e.lastIp == ip) {
        return false;
    }
    e.mac = norm;
    e.lastIp = ip;
    return true;
}

std::string WakeBook::macFor(const std::string& serverId) const {
    const WakeEntry* e = find(serverId);
    return e ? e->mac : std::string();
}

const WakeEntry* WakeBook::find(const std::string& serverId) const {
    auto it = m_entries.find(serverId);
    return it == m_entries.end() ? nullptr : &it->second;
}

} // namespace ml
