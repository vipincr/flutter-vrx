// SPDX-License-Identifier: MIT
#include "vrx_vsync.h"

struct vrx_vsync_reply vrx_vsync_plan(uint64_t ref_ns, uint64_t period_ns, uint64_t fallback_period_ns,
                                      uint64_t last_vblank_ns, uint64_t now_ns) {
    if (!ref_ns || !period_ns) {
        // no phase yet: a grid of the nominal period through the last answer
        period_ns = fallback_period_ns ? fallback_period_ns : 16666667ull;
        ref_ns = last_vblank_ns ? last_vblank_ns : now_ns;
    }
    // the last vblank at or before now (the phase itself when it is still ahead)
    uint64_t g = now_ns > ref_ns ? ref_ns + (now_ns - ref_ns) / period_ns * period_ns : ref_ns;
    struct vrx_vsync_reply r = { 0 };
    if (g > last_vblank_ns) {
        r.vblank_ns = g;
        r.at_ns = g > now_ns ? g : 0;
    } else {
        // this interval's frame is already answered (or the phase moved back
        // under it): the next vblank, and never an earlier one than the last
        r.vblank_ns = last_vblank_ns + period_ns;
        r.at_ns = r.vblank_ns > now_ns ? r.vblank_ns : 0;
    }
    r.next_vblank_ns = r.vblank_ns + period_ns;
    return r;
}
