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

// The same call with parameters: `params` is a JSON object's text (`{"key":"next"}`), or NULL for none.
int vrx_host_call_fd_params(int fd, const char *method, const char *params, int timeout_ms, char *error, size_t cap);

// The request `vrx_host_call_fd_params` writes, into `out` (cap bytes), the NUL that ends a Varlink message included in the count it
// returns; -1 when it does not fit. Pure, so a host test reads what goes on the wire.
int vrx_host_call_text(const char *method, const char *params, char *out, size_t cap);

// A media key was pressed (io.vrx.Host.Media { key }): `key` is "playpause", "next", "previous" or "stop", and vrx-host raises the
// intent the music service handles. Made from a thread of its own, like the screenshot; a key pressed while the last is in flight is
// dropped.
void vrx_host_media(const char *key);

// Take a screenshot (io.vrx.Host.Screenshot) from a thread of its own, and return at once. vrx-host raises the intent that tells
// the shell's toast; a failure is logged here. One call at a time: a key pressed while one is in flight is dropped (vrx-host serialises
// them anyway, and a hung vrx-host must not stack threads).
void vrx_host_screenshot(void);

#endif
