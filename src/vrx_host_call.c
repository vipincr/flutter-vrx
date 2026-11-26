// SPDX-License-Identifier: MIT
#include "vrx_host_call.h"

#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define DEFAULT_HOST_SOCKET "/run/vrx/io.vrx.Host"
// a PNG of a 480x320 panel on an ARM926 takes about a second; a full store or a dark screen answers at once
#define SCREENSHOT_TIMEOUT_MS 15000

static int send_all(int fd, const char *buf, size_t len) {
    while (len) {
        ssize_t n = send(fd, buf, len, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        buf += n;
        len -= (size_t) n;
    }
    return 0;
}

// the string value of "error" in a reply, "" when it has none
static void error_name(const char *reply, char *out, size_t cap) {
    out[0] = 0;
    const char *at = strstr(reply, "\"error\"");
    if (!at) return;
    at = strchr(at + 7, '"');
    if (!at) return;
    const char *end = strchr(at + 1, '"');
    if (!end) return;
    size_t n = (size_t) (end - (at + 1));
    if (n >= cap) n = cap - 1;
    memcpy(out, at + 1, n);
    out[n] = 0;
}

int vrx_host_call_fd(int fd, const char *method, int timeout_ms, char *error, size_t cap) {
    char call[160];
    int n = snprintf(call, sizeof call, "{\"method\":\"%s\"}", method);
    if (n <= 0 || (size_t) n >= sizeof call) return -1;
    if (send_all(fd, call, (size_t) n + 1) != 0) return -1;     // the NUL ends the message
    char reply[512];
    size_t have = 0;
    for (;;) {
        struct pollfd p = { .fd = fd, .events = POLLIN };
        int r = poll(&p, 1, timeout_ms);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return -1;
        ssize_t got = recv(fd, reply + have, sizeof reply - 1 - have, 0);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) return -1;
        have += (size_t) got;
        char *nul = memchr(reply, 0, have);
        if (nul) break;
        if (have >= sizeof reply - 1) break;                    // a reply this long is no answer to a call with none
    }
    reply[have < sizeof reply ? have : sizeof reply - 1] = 0;
    char name[96];
    error_name(reply, name, sizeof name);
    if (!name[0]) return 0;
    if (error && cap) snprintf(error, cap, "%s", name);
    return 1;
}

static atomic_flag in_flight = ATOMIC_FLAG_INIT;

static void *screenshot_thread(void *unused) {
    (void) unused;
    const char *path = getenv("VRX_HOST_SOCKET");
    if (!path || !path[0]) path = DEFAULT_HOST_SOCKET;
    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    int fd = -1;
    if (strlen(path) < sizeof addr.sun_path) {
        strcpy(addr.sun_path, path);
        fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    }
    if (fd < 0 || connect(fd, (struct sockaddr *) &addr, sizeof addr) != 0) {
        fprintf(stderr, "[vrx-compositor] screenshot: cannot reach vrx-host at %s: %s\n", path, strerror(errno));
    } else {
        char error[96] = "";
        int rc = vrx_host_call_fd(fd, "io.vrx.Host.Screenshot", SCREENSHOT_TIMEOUT_MS, error, sizeof error);
        if (rc > 0) fprintf(stderr, "[vrx-compositor] screenshot: vrx-host refused: %s\n", error);
        else if (rc < 0) fprintf(stderr, "[vrx-compositor] screenshot: vrx-host did not answer\n");
    }
    if (fd >= 0) close(fd);
    atomic_flag_clear(&in_flight);
    return NULL;
}

void vrx_host_screenshot(void) {
    if (atomic_flag_test_and_set(&in_flight)) return;
    pthread_t t;
    if (pthread_create(&t, NULL, screenshot_thread, NULL) != 0) {
        fprintf(stderr, "[vrx-compositor] screenshot: no thread: %s\n", strerror(errno));
        atomic_flag_clear(&in_flight);
        return;
    }
    pthread_detach(t);
}
