// SPDX-License-Identifier: MIT
// The panel's density as the image resolved it (vrx plan 0047 B4): the boot step that sizes the text console writes
// /run/vrx/display.conf (key=value lines: ppi=, width_px=, height_px=, source=declared|edid|fallback), the declared
// VRX_PANEL_PPI first, then a plausible EDID, then 96. The compositor tells every app the panel's physical size from it
// and keeps no density rule of its own: the connector's own millimetres are used only when the file is absent.
// Pure, so a host runs it.
#ifndef VRX_DISPLAY_CONF_H
#define VRX_DISPLAY_CONF_H

#include <stdbool.h>
#include <stdint.h>

#define VRX_DISPLAY_CONF_PATH "/run/vrx/display.conf"

// The ppi in the file at `path`: true and *ppi when it holds a usable `ppi=` line (a finite number above zero), else false
// (no file, no such line, or a value that is not a density) and *ppi untouched. The last ppi line wins.
bool vrx_display_conf_ppi(const char *path, double *ppi);

// The physical length in whole millimetres of `px` pixels at `ppi`, at least 1.
uint32_t vrx_display_mm(uint32_t px, double ppi);

#endif
