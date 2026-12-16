#include "moonlight/WakeBook.h"

#include <cassert>
#include <cstdio>
#include <cstring>

using namespace ml;

int main() {
    uint8_t mac[6];
    assert(parseMacAddress("AA:bb:0c:DD:ee:01", mac) && mac[0] == 0xAA && mac[5] == 0x01);
    assert(parseMacAddress("aa-bb-cc-dd-ee-ff", mac));
    assert(!parseMacAddress("00:00:00:00:00:00", mac)); // server didn't know
    assert(!parseMacAddress("aa:bb:cc:dd:ee", mac));
    assert(!parseMacAddress("aa:bb:cc:dd:ee:fg", mac));
    assert(!parseMacAddress("", mac));
    assert(normalizeMacAddress(" AA-BB-CC-DD-EE-FF\n") == "aa:bb:cc:dd:ee:ff");

    uint8_t packet[102];
    parseMacAddress("01:02:03:04:05:06", mac);
    buildMagicPacket(mac, packet);
    for (int i = 0; i < 6; ++i) assert(packet[i] == 0xFF);
    for (int r = 0; r < 16; ++r) assert(memcmp(packet + 6 + r * 6, mac, 6) == 0);

    assert(subnetBroadcastFor("192.168.0.114") == "192.168.0.255");
    assert(subnetBroadcastFor("192.168.0") .empty());
    assert(subnetBroadcastFor("300.1.1.1").empty());
    assert(subnetBroadcastFor("").empty());

    WakeBook book;
    assert(book.remember("SERVER-1", "AA:BB:CC:DD:EE:FF", "192.168.0.114"));
    assert(!book.remember("SERVER-1", "aa:bb:cc:dd:ee:ff", "192.168.0.114")); // nothing new
    assert(!book.remember("SERVER-2", "00:00:00:00:00:00", "")); // unusable
    assert(!book.remember("", "aa:bb:cc:dd:ee:ff", ""));
    assert(book.remember("SERVER-3", "11:22:33:44:55:66", ""));
    assert(book.save("wake_test.txt"));
    WakeBook again;
    again.load("wake_test.txt");
    assert(again.macFor("SERVER-1") == "aa:bb:cc:dd:ee:ff");
    assert(again.find("SERVER-1")->lastIp == "192.168.0.114");
    assert(again.macFor("SERVER-3") == "11:22:33:44:55:66");
    assert(again.macFor("SERVER-2").empty());
    // A later answer without an address keeps the old one.
    assert(!again.remember("SERVER-1", "aa:bb:cc:dd:ee:ff", ""));
    remove("wake_test.txt");
    again.load("does-not-exist");
    assert(again.macFor("SERVER-1").empty());
    puts("wake: ok");
}
