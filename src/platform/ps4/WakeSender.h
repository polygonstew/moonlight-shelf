// Copyright (C) 2026 polygonstew
// This file is part of Moonlight Shelf for PlayStation 4.
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PS4_WAKE_SENDER_H
#define PS4_WAKE_SENDER_H

#include <string>

namespace ps4 {

/// Send Wake-on-LAN magic packets for `mac` to the whole network
/// (255.255.255.255) and to the PC's last /24 (when `lastIp` is known), on
/// UDP ports 9 and 7, a few times over. Returns how many packets went out.
int sendWakeOnLan(const std::string& mac, const std::string& lastIp);

} // namespace ps4

#endif // PS4_WAKE_SENDER_H
