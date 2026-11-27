// SPDX-License-Identifier: MIT
// Frame pacing: an engine that asks again the instant it is answered (a
// running animation) is held to one frame per vblank, and the answered vblank
// never goes backwards.
#include <unity.h>

#include "vrx_vsync.h"

#define P 16666667ull

void setUp() {}
void tearDown() {}

// An engine that re-requests every 100 us for one second. `deferred` answers
// wait for their time, as the timer would deliver them.
static unsigned run(uint64_t ref, uint64_t period, uint64_t *max_backwards) {
    uint64_t last = 0, now = 5000000000ull, end = now + 1000000000ull;
    unsigned frames = 0;
    *max_backwards = 0;
    while (now < end) {
        struct vrx_vsync_reply r = vrx_vsync_plan(ref, period, P, last, now);
        if (r.at_ns > now) now = r.at_ns;  // the timer fires
        if (last && r.vblank_ns < last) *max_backwards = last - r.vblank_ns;
        last = r.vblank_ns;
        frames++;
        now += 100000;  // the frame is built in 100 us and asks again
    }
    return frames;
}

void test_a_busy_engine_gets_one_frame_per_vblank() {
    uint64_t back;
    unsigned n = run(1000000000ull + 3333333ull, P, &back);
    TEST_ASSERT_UINT_WITHIN(2, 60, n);
    TEST_ASSERT_EQUAL_UINT64(0, back);
}

void test_without_a_phase_it_is_paced_too() {
    uint64_t back;
    unsigned n = run(0, 0, &back);
    TEST_ASSERT_UINT_WITHIN(2, 60, n);
    TEST_ASSERT_EQUAL_UINT64(0, back);
}

void test_an_idle_engine_is_answered_at_once() {
    struct vrx_vsync_reply r = vrx_vsync_plan(1000000000ull, P, P, 0, 1000000000ull + 5 * P + 1000);
    TEST_ASSERT_EQUAL_UINT64(0, r.at_ns);
    TEST_ASSERT_EQUAL_UINT64(1000000000ull + 5 * P, r.vblank_ns);
    TEST_ASSERT_EQUAL_UINT64(r.vblank_ns + P, r.next_vblank_ns);
}

void test_a_phase_that_moves_back_never_reports_an_older_frame() {
    // the first answer rode phase A; a flip then re-anchors the grid 2 ms earlier
    uint64_t now = 2000000000ull;
    struct vrx_vsync_reply a = vrx_vsync_plan(1000000000ull, P, P, 0, now);
    struct vrx_vsync_reply b = vrx_vsync_plan(1000000000ull - 2000000ull, P, P, a.vblank_ns, now + 1000);
    TEST_ASSERT_TRUE(b.vblank_ns >= a.vblank_ns);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_a_busy_engine_gets_one_frame_per_vblank);
    RUN_TEST(test_without_a_phase_it_is_paced_too);
    RUN_TEST(test_an_idle_engine_is_answered_at_once);
    RUN_TEST(test_a_phase_that_moves_back_never_reports_an_older_frame);
    return UNITY_END();
}
