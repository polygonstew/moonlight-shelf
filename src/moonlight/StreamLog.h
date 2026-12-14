// SPDX-License-Identifier: GPL-3.0-or-later
// Keeps launch and stream messages on the console so a failed connection can be
// read back over FTP.

#ifndef MOONLIGHT_STREAM_LOG_H
#define MOONLIGHT_STREAM_LOG_H

#include <cstdio>

namespace ml {

inline void appendStreamLog(const char* msg) {
    const char* path = "/data/moonlight-shelf/stream.log";
    FILE* f = fopen(path, "a");
    if (f && ftell(f) > 256 * 1024) { // start over rather than grow forever
        fclose(f);
        f = fopen(path, "w");
    }
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
}

} // namespace ml

#endif // MOONLIGHT_STREAM_LOG_H
