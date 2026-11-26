// SPDX-License-Identifier: MIT
// The dim plane's alpha: no plane at full, a legible maximum at the light's floor, black only at 0, monotone throughout.
#include <unity.h>

#include "vrx_dim_plane.h"

#define FLOOR 80u  // the standard's [light] lit_floor_permille
#define MAX_ALPHA ((uint64_t) VRX_DIM_PLANE_OPAQUE * VRX_DIM_PLANE_MAX_PERMILLE / 1000)

void setUp(void) {}
void tearDown(void) {}

static void test_full_brightness_has_no_plane(void) {
    TEST_ASSERT_EQUAL_UINT64(0, vrx_dim_plane_alpha(1000, FLOOR));
    TEST_ASSERT_EQUAL_UINT64(0, vrx_dim_plane_alpha(5000, FLOOR));  // above full reads as full
}

static void test_the_floor_is_the_dimmest_lit_screen_and_never_black(void) {
    TEST_ASSERT_EQUAL_UINT64(MAX_ALPHA, vrx_dim_plane_alpha(FLOOR, FLOOR));
    TEST_ASSERT_TRUE(MAX_ALPHA < VRX_DIM_PLANE_OPAQUE);
    // the picture keeps at least 40 percent of its encoded value at the slider's bottom
    TEST_ASSERT_TRUE((VRX_DIM_PLANE_OPAQUE - vrx_dim_plane_alpha(FLOOR, FLOOR)) * 100 / VRX_DIM_PLANE_OPAQUE >= 40);
}

static void test_only_zero_is_black(void) {
    TEST_ASSERT_EQUAL_UINT64(VRX_DIM_PLANE_OPAQUE, vrx_dim_plane_alpha(0, FLOOR));
    for (uint16_t s = 1; s <= 1000; s++) TEST_ASSERT_TRUE_MESSAGE(vrx_dim_plane_alpha(s, FLOOR) < VRX_DIM_PLANE_OPAQUE, "a lit screen is never black");
}

static void test_alpha_never_rises_with_brightness(void) {
    uint64_t last = VRX_DIM_PLANE_OPAQUE;
    for (uint16_t s = 0; s <= 1000; s++) {
        const uint64_t a = vrx_dim_plane_alpha(s, FLOOR);
        TEST_ASSERT_TRUE_MESSAGE(a <= last, "monotone");
        last = a;
    }
}

static void test_the_whole_slider_moves_the_picture(void) {
    // no dead zone: every step of 62 per mille (a brightness key press) changes the alpha
    for (uint16_t s = FLOOR; s + 62 <= 1000; s += 62)
        TEST_ASSERT_TRUE(vrx_dim_plane_alpha(s, FLOOR) > vrx_dim_plane_alpha(s + 62, FLOOR));
    TEST_ASSERT_TRUE(vrx_dim_plane_alpha(500, FLOOR) < MAX_ALPHA);
}

static void test_a_degenerate_floor_still_gives_an_alpha(void) {
    TEST_ASSERT_EQUAL_UINT64(VRX_DIM_PLANE_OPAQUE, vrx_dim_plane_alpha(0, 0));
    TEST_ASSERT_EQUAL_UINT64(0, vrx_dim_plane_alpha(1000, 1000));
    TEST_ASSERT_TRUE(vrx_dim_plane_alpha(500, 1000) <= VRX_DIM_PLANE_OPAQUE);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_full_brightness_has_no_plane);
    RUN_TEST(test_the_floor_is_the_dimmest_lit_screen_and_never_black);
    RUN_TEST(test_only_zero_is_black);
    RUN_TEST(test_alpha_never_rises_with_brightness);
    RUN_TEST(test_the_whole_slider_moves_the_picture);
    RUN_TEST(test_a_degenerate_floor_still_gives_an_alpha);
    return UNITY_END();
}
