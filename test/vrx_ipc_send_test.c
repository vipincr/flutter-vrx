// SPDX-License-Identifier: MIT
// The frame hand-off's sender (vrx plan 0048 D4): a vrx_msg_frame with one descriptor per layer, received the way vrx-host receives it
// (recvmsg, SCM_RIGHTS), and the descriptors are the very files that were sent. A stream socket pair stands in for the
// SOCK_SEQPACKET link (macOS has none; one message each way needs no boundaries).
#include <fcntl.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unity.h>

#include "vrx_ipc_send.h"

void setUp() {
}

void tearDown() {
}

static int receive(int fd, void *buf, size_t cap, int *fds, int max_fds) {
    struct iovec iov = { .iov_base = buf, .iov_len = cap };
    char cbuf[CMSG_SPACE(sizeof(int) * 4)];
    struct msghdr mh = { .msg_iov = &iov, .msg_iovlen = 1, .msg_control = cbuf, .msg_controllen = sizeof cbuf };
    ssize_t n = recvmsg(fd, &mh, 0);
    TEST_ASSERT_TRUE(n > 0);
    int got = 0;
    for (struct cmsghdr *cm = CMSG_FIRSTHDR(&mh); cm; cm = CMSG_NXTHDR(&mh, cm)) {
        if (cm->cmsg_level != SOL_SOCKET || cm->cmsg_type != SCM_RIGHTS) continue;
        int count = (int) ((cm->cmsg_len - CMSG_LEN(0)) / sizeof(int));
        for (int i = 0; i < count && got < max_fds; i++) memcpy(&fds[got++], CMSG_DATA(cm) + i * sizeof(int), sizeof(int));
    }
    return got;
}

void test_a_frame_reaches_the_peer_with_its_layers_and_descriptors() {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    int a = open("/dev/null", O_RDONLY), b = open("/dev/zero", O_RDONLY);
    struct vrx_msg_frame m = { .token = 7, .layers = 2 };
    m.layer[0] = (struct vrx_frame_layer){ .fourcc = 0x34325258, .width = 480, .height = 320, .pitch = 1920 };
    m.layer[1] = (struct vrx_frame_layer){ .fourcc = 0x34325241, .width = 480, .height = 320, .pitch = 1920 };
    int pass[2] = { a, b };
    TEST_ASSERT_EQUAL_INT(0, vrx_ipc_send(sv[0], VRX_MSG_FRAME, &m, sizeof m, pass, 2));
    unsigned char buf[256];
    int fds[4], got = receive(sv[1], buf, sizeof buf, fds, 4);
    TEST_ASSERT_EQUAL_INT(2, got);
    struct vrx_msg_header h;
    memcpy(&h, buf, sizeof h);
    TEST_ASSERT_EQUAL_UINT32(VRX_MSG_FRAME, h.type);
    TEST_ASSERT_EQUAL_UINT32(sizeof m, h.length);
    struct vrx_msg_frame r;
    memcpy(&r, buf + sizeof h, sizeof r);
    TEST_ASSERT_EQUAL_UINT32(7, r.token);
    TEST_ASSERT_EQUAL_UINT32(2, r.layers);
    TEST_ASSERT_EQUAL_UINT32(0x34325258, r.layer[0].fourcc);
    TEST_ASSERT_EQUAL_UINT32(1920, r.layer[1].pitch);
    struct stat sa, sb, ra, rb;
    fstat(a, &sa); fstat(b, &sb); fstat(fds[0], &ra); fstat(fds[1], &rb);
    TEST_ASSERT_TRUE(sa.st_rdev == ra.st_rdev && sb.st_rdev == rb.st_rdev);   // in order: bottom layer first
    TEST_ASSERT_TRUE(sa.st_rdev != sb.st_rdev);
    for (int i = 0; i < 2; i++) close(fds[i]);
    close(a); close(b); close(sv[0]); close(sv[1]);
}

void test_an_answer_with_no_layers_carries_no_descriptor() {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    struct vrx_msg_frame m = { .token = 9, .layers = 0 };
    TEST_ASSERT_EQUAL_INT(0, vrx_ipc_send(sv[0], VRX_MSG_FRAME, &m, sizeof m, NULL, 0));
    unsigned char buf[256];
    int fds[4];
    TEST_ASSERT_EQUAL_INT(0, receive(sv[1], buf, sizeof buf, fds, 4));
    close(sv[0]); close(sv[1]);
}

void test_more_descriptors_than_layers_are_refused() {
    int sv[2];
    TEST_ASSERT_EQUAL_INT(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
    int pass[3] = { 0, 0, 0 };
    TEST_ASSERT_EQUAL_INT(-1, vrx_ipc_send(sv[0], VRX_MSG_FRAME, "x", 1, pass, 3));
    close(sv[0]); close(sv[1]);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_a_frame_reaches_the_peer_with_its_layers_and_descriptors);
    RUN_TEST(test_an_answer_with_no_layers_carries_no_descriptor);
    RUN_TEST(test_more_descriptors_than_layers_are_refused);
    return UNITY_END();
}
