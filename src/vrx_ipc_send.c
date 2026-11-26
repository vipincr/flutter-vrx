// SPDX-License-Identifier: MIT
#include "vrx_ipc_send.h"

#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/uio.h>

int vrx_ipc_send(int fd, uint32_t type, const void *payload, size_t len, const int *pass_fds, int n_fds) {
    if (n_fds < 0 || n_fds > VRX_FRAME_MAX_LAYERS) {
        errno = EINVAL;
        return -1;
    }
    struct vrx_msg_header h = { .type = type, .length = (uint32_t) len };
    struct iovec iov[2] = {
        { .iov_base = &h, .iov_len = sizeof h },
        { .iov_base = (void *) payload, .iov_len = len },
    };
    char cbuf[CMSG_SPACE(sizeof(int) * VRX_FRAME_MAX_LAYERS)];
    memset(cbuf, 0, sizeof cbuf);
    struct msghdr mh = { .msg_iov = iov, .msg_iovlen = len ? 2 : 1 };
    if (n_fds > 0) {
        mh.msg_control = cbuf;
        mh.msg_controllen = CMSG_SPACE(sizeof(int) * (size_t) n_fds);
        struct cmsghdr *cm = CMSG_FIRSTHDR(&mh);
        cm->cmsg_level = SOL_SOCKET;
        cm->cmsg_type = SCM_RIGHTS;
        cm->cmsg_len = CMSG_LEN(sizeof(int) * (size_t) n_fds);
        memcpy(CMSG_DATA(cm), pass_fds, sizeof(int) * (size_t) n_fds);
    }
#ifdef MSG_NOSIGNAL
    return sendmsg(fd, &mh, MSG_NOSIGNAL) < 0 ? -1 : 0;
#else
    return sendmsg(fd, &mh, 0) < 0 ? -1 : 0;   // a host that runs the tests (macOS); the board is Linux and has it
#endif
}
