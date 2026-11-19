// SPDX-License-Identifier: MIT
// The keys that move a level (vrx plan 0037 D6): which kernel codes are level keys, and the brightness step with its floor.
#include <unity.h>

#include "vrx_level_keys.h"
#include "vrx_light_standard.h"

void setUp(void) {}
void tearDown(void) {}

static void test_keys(void) {
    TEST_ASSERT_EQUAL(VRX_LEVEL_VOLUME_UP, vrx_level_key_of(115));
    TEST_ASSERT_EQUAL(VRX_LEVEL_VOLUME_DOWN, vrx_level_key_of(114));
    TEST_ASSERT_EQUAL(VRX_LEVEL_MUTE, vrx_level_key_of(113));
    TEST_ASSERT_EQUAL(VRX_LEVEL_BRIGHTNESS_UP, vrx_level_key_of(225));
    TEST_ASSERT_EQUAL(VRX_LEVEL_BRIGHTNESS_DOWN, vrx_level_key_of(224));
    TEST_ASSERT_EQUAL(VRX_LEVEL_NONE, vrx_level_key_of(30));   // KEY_A
    TEST_ASSERT_EQUAL(VRX_LEVEL_NONE, vrx_level_key_of(0));
}

static void test_brightness_step(void) {
    const uint16_t step = VRX_STD_LIGHT_STEP_PERMILLE, floor = VRX_STD_LIGHT_FLOOR_PERMILLE;
    TEST_ASSERT_EQUAL_UINT16(500 + step, vrx_level_brightness_step(500, +1, step, floor));
    TEST_ASSERT_EQUAL_UINT16(500 - step, vrx_level_brightness_step(500, -1, step, floor));
    TEST_ASSERT_EQUAL_UINT16(1000, vrx_level_brightness_step(990, +1, step, floor));
    TEST_ASSERT_EQUAL_UINT16(floor, vrx_level_brightness_step(floor + 5, -1, step, floor));   // never dark, never under the floor
    TEST_ASSERT_EQUAL_UINT16(floor, vrx_level_brightness_step(0, -1, step, floor));
    TEST_ASSERT_EQUAL_UINT16(floor, vrx_level_brightness_step(0, +1, step, floor));          // up from dark lands on the floor when one step falls short of it
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_keys);
    RUN_TEST(test_brightness_step);
    return UNITY_END();
}
