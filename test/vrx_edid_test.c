// SPDX-License-Identifier: MIT
// Whether the sink takes audio (the vc4 test), and what screen-off does about it.
#include <string.h>
#include <unity.h>

#include "vrx_edid.h"

void setUp() {}
void tearDown() {}

// A base block announcing `ext` extensions, then each extension zeroed with tag 2 (CEA), revision 3.
static size_t edid(uint8_t *out, int ext) {
    memset(out, 0, 128 * (ext + 1));
    static const uint8_t hdr[8] = { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 };
    memcpy(out, hdr, 8);
    out[126] = (uint8_t) ext;
    for (int i = 1; i <= ext; i++) {
        out[128 * i] = 0x02;
        out[128 * i + 1] = 3;
        out[128 * i + 2] = 4;  // no data blocks, no detailed timings
    }
    return 128 * (size_t) (ext + 1);
}

void test_basic_audio_bit_means_audio() {
    uint8_t b[256];
    size_t n = edid(b, 1);
    b[128 + 3] = 0x40 | 0x20;  // basic audio + YCbCr 4:4:4
    TEST_ASSERT_TRUE(vrx_edid_has_audio(b, n));
}

void test_no_basic_audio_bit_and_no_audio_block_means_none() {
    uint8_t b[256];
    size_t n = edid(b, 1);
    b[128 + 3] = 0x20;  // underscan/YCbCr only
    TEST_ASSERT_FALSE(vrx_edid_has_audio(b, n));
}

void test_an_audio_data_block_means_audio_without_the_bit() {
    uint8_t b[256];
    size_t n = edid(b, 1);
    b[128 + 2] = 4 + 1 + 3 + 1 + 3;  // a video block (tag 2) then an audio block (tag 1, one SAD)
    b[128 + 4] = (2 << 5) | 3;
    b[128 + 8] = (1 << 5) | 3;
    TEST_ASSERT_TRUE(vrx_edid_has_audio(b, n));
}

void test_a_video_only_block_is_not_audio() {
    uint8_t b[256];
    size_t n = edid(b, 1);
    b[128 + 2] = 4 + 1 + 3;
    b[128 + 4] = (2 << 5) | 3;
    TEST_ASSERT_FALSE(vrx_edid_has_audio(b, n));
}

void test_no_extension_and_junk_are_no_audio() {
    uint8_t b[256];
    TEST_ASSERT_FALSE(vrx_edid_has_audio(b, edid(b, 0)));
    TEST_ASSERT_FALSE(vrx_edid_has_audio(NULL, 0));
    TEST_ASSERT_FALSE(vrx_edid_has_audio(b, 64));
    size_t n = edid(b, 1);
    b[128 + 3] = 0x40;
    TEST_ASSERT_FALSE_MESSAGE(vrx_edid_has_audio(b, n - 1), "an announced extension that is cut off is not read");
    b[128] = 0x70;  // not a CEA extension
    TEST_ASSERT_FALSE(vrx_edid_has_audio(b, n));
}

void test_a_later_extension_counts() {
    uint8_t b[384];
    size_t n = edid(b, 2);
    b[256 + 3] = 0x40;
    TEST_ASSERT_TRUE(vrx_edid_has_audio(b, n));
}

void test_screen_off_keeps_the_link_only_when_it_carries_audio() {
    TEST_ASSERT_EQUAL(VRX_OFF_PLANES, vrx_screen_off_mode(true));
    TEST_ASSERT_EQUAL(VRX_OFF_CRTC, vrx_screen_off_mode(false));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_basic_audio_bit_means_audio);
    RUN_TEST(test_no_basic_audio_bit_and_no_audio_block_means_none);
    RUN_TEST(test_an_audio_data_block_means_audio_without_the_bit);
    RUN_TEST(test_a_video_only_block_is_not_audio);
    RUN_TEST(test_no_extension_and_junk_are_no_audio);
    RUN_TEST(test_a_later_extension_counts);
    RUN_TEST(test_screen_off_keeps_the_link_only_when_it_carries_audio);
    return UNITY_END();
}
