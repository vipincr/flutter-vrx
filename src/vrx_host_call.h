// SPDX-License-Identifier: MIT
// One Varlink call on vrx-host (io.vrx.Host, /run/vrx/io.vrx.Host), with no parameters and no use for the answer: the compositor asks
// for what a key means and vrx-host does it (a screenshot, vrx plan 0048 D4). Nothing here blocks the compositor's loop: the call is
// made on a thread of its own.
#ifndef VRX_HOST_CALL_H
#define VRX_HOST_CALL_H

#include <stddef.h>

// Call `method` (e.g. "io.vrx.Host.Screenshot") on the connected stream `fd` and read the one reply (Varlink: a JSON object ended by a
// NUL byte), waiting at most `timeout_ms` for it. 0: it answered; 1: it answered with an error, whose name is copied into `error`
// (cap bytes, e.g. "io.vrx.Host.ScreenOff"); -1: nothing usable came (the stream failed, closed or was silent).
int vrx_host_call_fd(int fd, const char *method, int timeout_ms, char *error, size_t cap);

// Take a screenshot (io.vrx.Host.Screenshot) from a thread of its own, and return at once. vrx-host raises the intent that tells
// the shell's toast; a failure is logged here. One call at a time: a key pressed while one is in flight is dropped (vrx-host serialises
// them anyway, and a hung vrx-host must not stack threads).
void vrx_host_screenshot(void);

#endif
