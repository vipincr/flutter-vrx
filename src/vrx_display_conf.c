// SPDX-License-Identifier: MIT
#include "vrx_display_conf.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool vrx_display_conf_ppi(const char *path, double *ppi) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    bool found = false;
    double value = 0;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "ppi=", 4) != 0) continue;
        char *end = NULL;
        double v = strtod(line + 4, &end);
        if (end == line + 4 || !isfinite(v) || v <= 0 || v > 10000) { found = false; continue; }
        found = true;
        value = v;
    }
    fclose(f);
    if (found) *ppi = value;
    return found;
}

uint32_t vrx_display_mm(uint32_t px, double ppi) {
    double mm = floor(px * 25.4 / ppi + 0.5);
    return mm < 1 ? 1 : (uint32_t) mm;
}
