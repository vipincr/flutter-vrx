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
// a media key is an intent raised and nothing more: vrx-host answers at once
#define MEDIA_TIMEOUT_MS 2000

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

int vrx_host_call_text(const char *method, const char *params, char *out, size_t cap) {
    int n = params && params[0] ? snprintf(out, cap, "{\"method\":\"%s\",\"parameters\":%s}", method, params)
                                : snprintf(out, cap, "{\"method\":\"%s\"}", method);
    if (n <= 0 || (size_t) n >= cap) return -1;
    return n + 1;                                               // the NUL ends the message
}

int vrx_host_call_fd(int fd, const char *method, int timeout_ms, char *error, size_t cap) {
    return vrx_host_call_fd_params(fd, method, NULL, timeout_ms, error, cap);
}

int vrx_host_call_fd_params(int fd, const char *method, const char *params, int timeout_ms, char *error, size_t cap) {
    char call[200];
    int n = vrx_host_call_text(method, params, call, sizeof call);
    if (n < 0) return -1;
    if (send_all(fd, call, (size_t) n) != 0) return -1;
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

// One call on its own thread. A key's call never blocks the compositor's loop and never stacks: each kind of call has one flag, and a
// key pressed while the last of its kind is in flight is dropped (vrx-host serialises them anyway, and a hung vrx-host must not make threads).
struct job {
    const char *label;
    const char *method;
    char params[64];
    int timeout_ms;
    atomic_flag *flag;
};

static void *job_thread(void *arg) {
    struct job *j = arg;
    const char *path = getenv("VRX_HOST_SOCKET");
    if (!path || !path[0]) path = DEFAULT_HOST_SOCKET;
    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    int fd = -1;
    if (strlen(path) < sizeof addr.sun_path) {
        strcpy(addr.sun_path, path);
        fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    }
    if (fd < 0 || connect(fd, (struct sockaddr *) &addr, sizeof addr) != 0) {
        fprintf(stderr, "[vrx-compositor] %s: cannot reach vrx-host at %s: %s\n", j->label, path, strerror(errno));
    } else {
        char error[96] = "";
        int rc = vrx_host_call_fd_params(fd, j->method, j->params[0] ? j->params : NULL, j->timeout_ms, error, sizeof error);
        if (rc > 0) fprintf(stderr, "[vrx-compositor] %s: vrx-host refused: %s\n", j->label, error);
        else if (rc < 0) fprintf(stderr, "[vrx-compositor] %s: vrx-host did not answer\n", j->label);
    }
    if (fd >= 0) close(fd);
    atomic_flag_clear(j->flag);
    free(j);
    return NULL;
}

static void run_job(atomic_flag *flag, const char *label, const char *method, const char *params, int timeout_ms) {
    if (atomic_flag_test_and_set(flag)) return;
    struct job *j = calloc(1, sizeof *j);
    if (!j) {
        atomic_flag_clear(flag);
        return;
    }
    j->label = label;
    j->method = method;
    j->timeout_ms = timeout_ms;
    j->flag = flag;
    if (params) snprintf(j->params, sizeof j->params, "%s", params);
    pthread_t t;
    if (pthread_create(&t, NULL, job_thread, j) != 0) {
        fprintf(stderr, "[vrx-compositor] %s: no thread: %s\n", label, strerror(errno));
        atomic_flag_clear(flag);
        free(j);
        return;
    }
    pthread_detach(t);
}

static atomic_flag screenshot_in_flight = ATOMIC_FLAG_INIT;
static atomic_flag media_in_flight = ATOMIC_FLAG_INIT;

void vrx_host_screenshot(void) {
    run_job(&screenshot_in_flight, "screenshot", "io.vrx.Host.Screenshot", NULL, SCREENSHOT_TIMEOUT_MS);
}

void vrx_host_media(const char *key) {
    // the key word is one of four fixed words, never a person's text: it is spelled into JSON as is
    char params[64];
    if (snprintf(params, sizeof params, "{\"key\":\"%s\"}", key) >= (int) sizeof params) return;
    run_job(&media_in_flight, "media key", "io.vrx.Host.Media", params, MEDIA_TIMEOUT_MS);
}
