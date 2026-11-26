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
    TEST_ASSERT_EQUAL(VRX_LEVEL_SCREENSHOT, vrx_level_key_of(99));    // KEY_SYSRQ: Print Screen (plan 0048 D5)
    TEST_ASSERT_EQUAL(VRX_LEVEL_CAROUSEL, vrx_level_key_of(580));    // KEY_APPSELECT 0x244 (plan 0048 L7)
    TEST_ASSERT_EQUAL(VRX_LEVEL_MEDIA_NEXT, vrx_level_key_of(163));        // KEY_NEXTSONG
    TEST_ASSERT_EQUAL(VRX_LEVEL_MEDIA_PLAYPAUSE, vrx_level_key_of(164));   // KEY_PLAYPAUSE: the PocketTerm35's Fn+Y
    TEST_ASSERT_EQUAL(VRX_LEVEL_MEDIA_PREVIOUS, vrx_level_key_of(165));    // KEY_PREVIOUSSONG
    TEST_ASSERT_EQUAL(VRX_LEVEL_MEDIA_STOP, vrx_level_key_of(166));        // KEY_STOPCD
    TEST_ASSERT_EQUAL(VRX_LEVEL_MEDIA_PLAYPAUSE, vrx_level_key_of(200));   // KEY_PLAYCD and KEY_PAUSECD toggle too
    TEST_ASSERT_EQUAL(VRX_LEVEL_MEDIA_PLAYPAUSE, vrx_level_key_of(201));
    TEST_ASSERT_EQUAL(VRX_LEVEL_NONE, vrx_level_key_of(167));              // KEY_RECORD is no media key of ours
    TEST_ASSERT_EQUAL(VRX_LEVEL_NONE, vrx_level_key_of(210));         // KEY_PRINT (AC Print) is left alone
    TEST_ASSERT_EQUAL(VRX_LEVEL_NONE, vrx_level_key_of(30));   // KEY_A
    TEST_ASSERT_EQUAL(VRX_LEVEL_NONE, vrx_level_key_of(0));
}

static void test_repeat(void) {
    TEST_ASSERT_TRUE(vrx_level_key_repeats(VRX_LEVEL_VOLUME_UP));
    TEST_ASSERT_TRUE(vrx_level_key_repeats(VRX_LEVEL_BRIGHTNESS_DOWN));
    TEST_ASSERT_FALSE(vrx_level_key_repeats(VRX_LEVEL_SCREENSHOT));   // a held Print Screen is one shot, not thirty a second
    TEST_ASSERT_FALSE(vrx_level_key_repeats(VRX_LEVEL_CAROUSEL));
    TEST_ASSERT_FALSE(vrx_level_key_repeats(VRX_LEVEL_NONE));
    TEST_ASSERT_FALSE(vrx_level_key_repeats(VRX_LEVEL_MEDIA_NEXT));   // a held Next is one track, not thirty
}

static void test_media_words(void) {
    TEST_ASSERT_EQUAL_STRING("playpause", vrx_media_word(VRX_LEVEL_MEDIA_PLAYPAUSE));
    TEST_ASSERT_EQUAL_STRING("next", vrx_media_word(VRX_LEVEL_MEDIA_NEXT));
    TEST_ASSERT_EQUAL_STRING("previous", vrx_media_word(VRX_LEVEL_MEDIA_PREVIOUS));
    TEST_ASSERT_EQUAL_STRING("stop", vrx_media_word(VRX_LEVEL_MEDIA_STOP));
    TEST_ASSERT_NULL(vrx_media_word(VRX_LEVEL_VOLUME_UP));
    TEST_ASSERT_NULL(vrx_media_word(VRX_LEVEL_NONE));
}

static void test_alt_tab(void) {
    TEST_ASSERT_TRUE(vrx_is_alt(56));     // KEY_LEFTALT
    TEST_ASSERT_TRUE(vrx_is_alt(100));    // KEY_RIGHTALT
    TEST_ASSERT_FALSE(vrx_is_alt(29));    // KEY_LEFTCTRL
    TEST_ASSERT_TRUE(vrx_carousel_chord(15, 1));     // Tab with Alt down
    TEST_ASSERT_FALSE(vrx_carousel_chord(15, 0));    // a Tab is a Tab
    TEST_ASSERT_FALSE(vrx_carousel_chord(30, 1));    // Alt+A is the app's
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
    RUN_TEST(test_repeat);
    RUN_TEST(test_media_words);
    RUN_TEST(test_alt_tab);
    RUN_TEST(test_brightness_step);
    return UNITY_END();
}
