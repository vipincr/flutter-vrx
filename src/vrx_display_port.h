// SPDX-License-Identifier: MIT
// The compositor's one door to the display's light (vrx plan 0049 Part C). The light's device is libvrx-light's struct vrx_display,
// which writes it and writes it again after the device behind it restarted; this port is what the compositor holds around that call:
// what the screen shows (lit, level, panel) for the screen report, the count of restarts so a failing device is logged once per
// restart and not once per fade step, and the cause of each restart. It keeps no copy of the device's state to decide a write by:
// whether a write is due is the library's (state, generation) check, so a device that restarted behind us is never believed lit or dark.
// Pure: the writer is the caller's, so the sequence is testable on a host with a fake one.
#ifndef VRX_DISPLAY_PORT_H
#define VRX_DISPLAY_PORT_H

#include <stdbool.h>

#include "vrx_ipc.h"

struct vrx_display_port_ops {
    // write the light: lit at a device `level`, or dark. 0, or -errno. A screen with no light writes nothing and returns 0.
    int (*write)(void *ctx, bool lit, int level);
    // the device behind the light restarted (libvrx-light re-applies the last order). `cause` is the library's vocabulary.
    int (*restarted)(void *ctx, const char *cause);
    // a write failed: called once per restart generation, not per attempt
    void (*failed)(void *ctx, int err);
    void *ctx;
};

struct vrx_display_port {
    struct vrx_display_port_ops ops;
    bool lit;             // what the last successful write left the light as
    int level;            // its device level (0 when dark, or when this screen has no light)
    uint32_t panel;       // VRX_PANEL_ON | VRX_PANEL_PLANES_OFF | VRX_PANEL_DPMS_OFF: the compositor's own state of the CRTC
    unsigned epoch;       // moves on every restart
    unsigned failed_epoch;
    bool failed_said;
};

void vrx_display_port_init(struct vrx_display_port *p, const struct vrx_display_port_ops *ops);

// Show the light: every call goes to the writer, which skips what it already wrote (same state, same device generation).
int vrx_display_port_show(struct vrx_display_port *p, bool lit, int level);

// The device restarted, or came back (resume, hotplug, a tty back, the MCU's start line).
int vrx_display_port_restarted(struct vrx_display_port *p, const char *cause);

// The CRTC's state, set by the code that commits the planes or DPMS.
void vrx_display_port_panel(struct vrx_display_port *p, uint32_t panel);

// "on", "planes-off" or "dpms-off", for /run/vrx-ui/screen.
const char *vrx_display_port_panel_name(uint32_t panel);

#endif
