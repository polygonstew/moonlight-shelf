// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "WakeSender.h"

#include "moonlight/WakeBook.h"

#include <orbis/Net.h>

#include <cstdio>
#include <cstring>
#include <vector>

namespace ps4 {

namespace {
// BSD values, which the PS4 network stack shares.
constexpr int32_t kSolSocket = 0xffff;
constexpr int32_t kSoBroadcast = 0x0020;

/// IPv4 socket address in the native layout (as DiscoveryManager uses).
struct WakeSockaddrIn {
    uint8_t  sin_len;
    uint8_t  sin_family;
    uint16_t sin_port;
    uint32_t sin_addr;
    uint8_t  sin_zero[8];
};
} // namespace

int sendWakeOnLan(const std::string& mac, const std::string& lastIp) {
    uint8_t addr[6];
    if (!ml::parseMacAddress(mac, addr)) {
        printf("[wake] not a usable MAC: '%s'\n", mac.c_str());
        return 0;
    }
    uint8_t packet[102];
    ml::buildMagicPacket(addr, packet);

    OrbisNetId sock = sceNetSocket("moonlight-wake", ORBIS_NET_AF_INET, ORBIS_NET_SOCK_DGRAM, 0);
    if (sock < 0) {
        printf("[wake] socket failed (native %d)\n", sock);
        return 0;
    }
    const int32_t on = 1;
    const int rcOpt = sceNetSetsockopt(sock, kSolSocket, kSoBroadcast, &on, sizeof(on));
    if (rcOpt < 0) {
        printf("[wake] broadcast option failed (native %d)\n", rcOpt);
    }

    std::vector<std::string> targets = {"255.255.255.255"};
    const std::string subnet = ml::subnetBroadcastFor(lastIp);
    if (!subnet.empty()) {
        targets.push_back(subnet);
    }
    int sent = 0;
    for (int round = 0; round < 3; ++round) {
        for (const std::string& target : targets) {
            OrbisNetInAddr in;
            if (sceNetInetPton(ORBIS_NET_AF_INET, target.c_str(), &in) != 1) {
                continue;
            }
            for (uint16_t port : {static_cast<uint16_t>(9), static_cast<uint16_t>(7)}) {
                WakeSockaddrIn dest;
                memset(&dest, 0, sizeof(dest));
                dest.sin_len = sizeof(dest);
                dest.sin_family = ORBIS_NET_AF_INET;
                dest.sin_port = sceNetHtons(port);
                dest.sin_addr = in.s_addr;
                const int rc = sceNetSendto(sock, packet, sizeof(packet), 0,
                                            reinterpret_cast<OrbisNetSockaddr*>(&dest), sizeof(dest));
                if (rc >= 0) {
                    ++sent;
                } else if (round == 0) {
                    printf("[wake] send to %s:%u failed (native %d)\n", target.c_str(), port, rc);
                }
            }
        }
    }
    sceNetSocketClose(sock);
    printf("[wake] %d magic packet(s) sent for %s\n", sent, mac.c_str());
    return sent;
}

} // namespace ps4
