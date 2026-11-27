// SPDX-License-Identifier: MIT
//
// Frame pacing for a vrx app (idle-power audit, 2026-11-27).
//
// The engine asks for a frame (the vsync callback) and the answer is the
// vblank the frame belongs to. Answering at once with "the last vblank" lets
// a running animation ask again as soon as its frame is built, so it renders
// as fast as the GPU allows and the compositor throws most frames away (a
// newer frame supersedes a queued one, so nothing ever pushes back). One frame
// per vblank is the contract: a request that arrives after its interval's
// frame was already answered waits for the next vblank. The answered vblank
// never moves backwards either (the engine logs "Reported frame time is older
// than the last one; clamping" when it does).
//
// Pure arithmetic: the caller owns the clock and the timer.

#ifndef VRX_VSYNC_H
#define VRX_VSYNC_H

#include <stdint.h>

struct vrx_vsync_reply {
    uint64_t vblank_ns;       // the frame's vblank, for the engine
    uint64_t next_vblank_ns;  // and the one after it
    uint64_t at_ns;           // when to answer: 0 = now, else a CLOCK_MONOTONIC time
};

// `ref_ns`/`period_ns`: the panel's vblank phase (a real flip and the refresh
// period), 0 until the compositor has said. `fallback_period_ns` is used
// without one. `last_vblank_ns` is the vblank of the previous answer (0 =
// none). `now_ns` is CLOCK_MONOTONIC.
struct vrx_vsync_reply vrx_vsync_plan(uint64_t ref_ns, uint64_t period_ns, uint64_t fallback_period_ns,
                                      uint64_t last_vblank_ns, uint64_t now_ns);

#endif
