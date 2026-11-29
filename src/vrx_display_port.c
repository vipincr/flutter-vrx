// SPDX-License-Identifier: MIT
#include "vrx_display_port.h"

void vrx_display_port_init(struct vrx_display_port *p, const struct vrx_display_port_ops *ops) {
    *p = (struct vrx_display_port){ .ops = *ops, .panel = VRX_PANEL_ON };
}

int vrx_display_port_show(struct vrx_display_port *p, bool lit, int level) {
    if (!lit) level = 0;
    const int rc = p->ops.write(p->ops.ctx, lit, level);
    if (rc < 0) {
        if (!p->failed_said || p->failed_epoch != p->epoch) {
            p->failed_said = true;
            p->failed_epoch = p->epoch;
            p->ops.failed(p->ops.ctx, rc);
        }
        return rc;
    }
    p->lit = lit;
    p->level = level;
    return 0;
}

int vrx_display_port_restarted(struct vrx_display_port *p, const char *cause) {
    p->epoch++;
    return p->ops.restarted(p->ops.ctx, cause);
}

void vrx_display_port_panel(struct vrx_display_port *p, uint32_t panel) {
    p->panel = panel;
}

const char *vrx_display_port_panel_name(uint32_t panel) {
    switch (panel) {
    case VRX_PANEL_PLANES_OFF: return "planes-off";
    case VRX_PANEL_DPMS_OFF: return "dpms-off";
    default: return "on";
    }
}
