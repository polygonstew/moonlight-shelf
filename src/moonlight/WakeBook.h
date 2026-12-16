// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

// Wake-on-LAN: remembers each PC's network card address (from serverinfo)
// so a sleeping PC can be woken, and builds the "magic packet".
// Platform-free; the PS4 send lives in platform/ps4/WakeSender.
#ifndef ML_WAKE_BOOK_H
#define ML_WAKE_BOOK_H

#include <cstdint>
#include <map>
#include <string>

namespace ml {

/// Parse "aa:bb:cc:dd:ee:ff" (or with '-'). An all-zero address (what a
/// server reports when it does not know) is rejected.
bool parseMacAddress(const std::string& text, uint8_t out[6]);

/// Lower-case "aa:bb:cc:dd:ee:ff", or empty when `text` is not a usable MAC.
std::string normalizeMacAddress(const std::string& text);

/// 6 x 0xFF then the MAC 16 times: 102 bytes.
void buildMagicPacket(const uint8_t mac[6], uint8_t out[102]);

/// The broadcast address of the /24 a PC was last seen on ("192.168.0.255"
/// for "192.168.0.114"); empty when `ipv4` is not a dotted quad.
std::string subnetBroadcastFor(const std::string& ipv4);

struct WakeEntry {
    std::string mac;    ///< Normalized.
    std::string lastIp; ///< Last address the PC answered on (may be empty).
};

/// serverId -> MAC, kept in a small text file: "serverId mac [lastIp]".
class WakeBook {
public:
    void load(const std::string& path);
    bool save(const std::string& path) const;
    /// Returns true when this changed what is stored (so it is worth saving).
    bool remember(const std::string& serverId, const std::string& mac, const std::string& lastIp);
    /// Normalized MAC for a server, or empty.
    std::string macFor(const std::string& serverId) const;
    const WakeEntry* find(const std::string& serverId) const;

private:
    std::map<std::string, WakeEntry> m_entries;
};

} // namespace ml

#endif // ML_WAKE_BOOK_H
