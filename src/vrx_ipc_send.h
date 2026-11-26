// SPDX-License-Identifier: MIT
// One vrx_ipc.h message on a SOCK_SEQPACKET connection, with descriptors riding it as SCM_RIGHTS. The one sender: the compositor's every
// client_send is this, and so is the frame hand-off to vrx-host (vrx plan 0048 D4), which sends one descriptor per layer.
#ifndef VRX_IPC_SEND_H
#define VRX_IPC_SEND_H

#include <stddef.h>
#include <stdint.h>

#include "vrx_ipc.h"

// Send header + `payload` (len bytes, may be 0) to `fd`, passing `n_fds` descriptors (0 to VRX_FRAME_MAX_LAYERS) on the message. 0 on
// success, -1 with errno set (nothing is sent for more descriptors than the limit).
int vrx_ipc_send(int fd, uint32_t type, const void *payload, size_t len, const int *pass_fds, int n_fds);

#endif
