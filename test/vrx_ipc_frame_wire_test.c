// SPDX-License-Identifier: MIT
// The frame hand-off's wire (vrx plan 0048 D4, vrx_ipc.h): the numbers, sizes and offsets vrx-linux's rust/screenshot/src/handoff.rs
// decodes and vectors/frame-wire.json records. Pure: no sockets.
#include <stddef.h>

#include <unity.h>

#include "vrx_ipc.h"

void setUp() {
}

void tearDown() {
}

void test_message_numbers_are_vrx_hosts() {
    TEST_ASSERT_EQUAL_UINT32(30, VRX_MSG_FRAME_REQUEST);
    TEST_ASSERT_EQUAL_UINT32(31, VRX_MSG_FRAME);
}

void test_the_carousel_message() {
    TEST_ASSERT_EQUAL_UINT32(32, VRX_MSG_CAROUSEL);
    TEST_ASSERT_EQUAL_size_t(4, sizeof(struct vrx_msg_carousel));
}

void test_the_request_is_one_word() {
    TEST_ASSERT_EQUAL_size_t(4, sizeof(struct vrx_msg_frame_request));
}

void test_the_reply_layout_is_the_vector() {
    TEST_ASSERT_EQUAL_INT(2, VRX_FRAME_MAX_LAYERS);
    TEST_ASSERT_EQUAL_size_t(32, sizeof(struct vrx_frame_layer));
    TEST_ASSERT_EQUAL_size_t(72, sizeof(struct vrx_msg_frame));
    TEST_ASSERT_EQUAL_size_t(0, offsetof(struct vrx_msg_frame, token));
    TEST_ASSERT_EQUAL_size_t(4, offsetof(struct vrx_msg_frame, layers));
    TEST_ASSERT_EQUAL_size_t(8, offsetof(struct vrx_msg_frame, layer));
    TEST_ASSERT_EQUAL_size_t(0, offsetof(struct vrx_frame_layer, fourcc));
    TEST_ASSERT_EQUAL_size_t(4, offsetof(struct vrx_frame_layer, width));
    TEST_ASSERT_EQUAL_size_t(8, offsetof(struct vrx_frame_layer, height));
    TEST_ASSERT_EQUAL_size_t(12, offsetof(struct vrx_frame_layer, pitch));
    TEST_ASSERT_EQUAL_size_t(16, offsetof(struct vrx_frame_layer, offset));
    TEST_ASSERT_EQUAL_size_t(24, offsetof(struct vrx_frame_layer, modifier));
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_message_numbers_are_vrx_hosts);
    RUN_TEST(test_the_carousel_message);
    RUN_TEST(test_the_request_is_one_word);
    RUN_TEST(test_the_reply_layout_is_the_vector);
    return UNITY_END();
}
