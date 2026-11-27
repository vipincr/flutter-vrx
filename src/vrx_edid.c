// SPDX-License-Identifier: MIT
#include "vrx_edid.h"

enum { BLOCK = 128, CEA_EXT = 0x02, BASIC_AUDIO = 0x40, TAG_AUDIO = 1 };

bool vrx_edid_has_audio(const uint8_t *edid, size_t len) {
    if (!edid || len < BLOCK) return false;
    size_t blocks = (size_t) edid[126] + 1;  // the base block plus its extension count
    if (blocks * BLOCK > len) blocks = len / BLOCK;
    for (size_t i = 1; i < blocks; i++) {
        const uint8_t *e = edid + i * BLOCK;
        if (e[0] != CEA_EXT) continue;
        if (e[3] & BASIC_AUDIO) return true;
        // the data block collection runs from byte 4 to the first detailed timing at e[2]
        size_t end = e[2];
        if (end > BLOCK - 1) end = BLOCK - 1;
        for (size_t p = 4; p < end;) {
            unsigned tag = e[p] >> 5, n = e[p] & 0x1f;
            if (tag == TAG_AUDIO && n > 0) return true;
            p += 1 + n;
        }
    }
    return false;
}

enum vrx_screen_off_mode vrx_screen_off_mode(bool link_audio) {
    return link_audio ? VRX_OFF_PLANES : VRX_OFF_CRTC;
}
