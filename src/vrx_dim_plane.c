// SPDX-License-Identifier: MIT
#include "vrx_dim_plane.h"

uint64_t vrx_dim_plane_alpha(uint16_t shown, uint16_t floor) {
    if (shown > 1000) shown = 1000;
    if (floor < 1) floor = 1;
    if (floor > 999) floor = 999;
    const uint64_t max = (uint64_t) VRX_DIM_PLANE_OPAQUE * VRX_DIM_PLANE_MAX_PERMILLE / 1000;
    if (shown >= floor) return max * (1000u - shown) / (1000u - floor);
    return max + (VRX_DIM_PLANE_OPAQUE - max) * (uint64_t) (floor - shown) / floor;
}
