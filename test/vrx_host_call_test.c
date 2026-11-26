// SPDX-License-Identifier: MIT
// The call a key makes on vrx-host (vrx plan 0048 D4): the request it sends, and how it reads the one reply, over a socket pair.
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <unity.h>

#include "vrx_host_call.h"

void setUp(void) {}
void tearDown(void) {}

// the peer's side: queue a reply (with its NUL) before the call, read what the call sent after it
static void reply(int peer, const char *json) {
    TEST_ASSERT_EQUAL_INT((int) strlen(json) + 1, (int) write(peer, json, strlen(json) + 1));
}

static void test_the_request_is_the_method_alone(void) {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    reply(sv[1], "{\"parameters\":{\"path\":\"/data/public/Screenshots/vrx-1.png\"}}");
    char error[64] = "unset";
    TEST_ASSERT_EQUAL_INT(0, vrx_host_call_fd(sv[0], "io.vrx.Host.Screenshot", 1000, error, sizeof error));
    char sent[128] = {0};
    ssize_t n = read(sv[1], sent, sizeof sent);
    static const char want[] = "{\"method\":\"io.vrx.Host.Screenshot\"}";
    TEST_ASSERT_EQUAL_INT((int) sizeof want, (int) n);      // the NUL ends the message
    TEST_ASSERT_EQUAL_STRING(want, sent);
    close(sv[0]);
    close(sv[1]);
}

static void test_an_error_reply_names_the_error(void) {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    reply(sv[1], "{\"error\":\"io.vrx.Host.ScreenOff\",\"parameters\":{}}");
    char error[64] = "";
    TEST_ASSERT_EQUAL_INT(1, vrx_host_call_fd(sv[0], "io.vrx.Host.Screenshot", 1000, error, sizeof error));
    TEST_ASSERT_EQUAL_STRING("io.vrx.Host.ScreenOff", error);
    close(sv[0]);
    close(sv[1]);
}

static void test_a_host_that_hangs_up_is_no_answer(void) {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    close(sv[1]);
    TEST_ASSERT_EQUAL_INT(-1, vrx_host_call_fd(sv[0], "io.vrx.Host.Screenshot", 1000, NULL, 0));
    close(sv[0]);
}

static void test_a_silent_host_times_out(void) {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    TEST_ASSERT_EQUAL_INT(-1, vrx_host_call_fd(sv[0], "io.vrx.Host.Screenshot", 50, NULL, 0));
    close(sv[0]);
    close(sv[1]);
}

static void test_a_reply_without_its_end_is_no_answer(void) {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    // half a message: the NUL that ends it has not come
    const char head[] = "{\"error\":\"io.vrx.Host.NoSp";
    TEST_ASSERT_EQUAL_INT((int) strlen(head), (int) write(sv[1], head, strlen(head)));
    TEST_ASSERT_EQUAL_INT(-1, vrx_host_call_fd(sv[0], "io.vrx.Host.Screenshot", 50, NULL, 0));
    close(sv[0]);
    close(sv[1]);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_the_request_is_the_method_alone);
    RUN_TEST(test_an_error_reply_names_the_error);
    RUN_TEST(test_a_host_that_hangs_up_is_no_answer);
    RUN_TEST(test_a_silent_host_times_out);
    RUN_TEST(test_a_reply_without_its_end_is_no_answer);
    return UNITY_END();
}
