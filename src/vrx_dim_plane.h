// SPDX-License-Identifier: MIT
// The black plane a screen dims by when its light cannot dim (no backlight device, and an MCU that does not speak the vrx light
// protocol). Pure: shown brightness in, plane alpha out.
#ifndef VRX_DIM_PLANE_H
#define VRX_DIM_PLANE_H

#include <stdint.h>

#include "vrx_light_standard.h"

// The most a lit screen is dimmed by a plane is the standard's [light] dim_plane_max_alpha_permille (VRX_STD_LIGHT_DIM_PLANE_MAX_ALPHA_PERMILLE,
// 600), which carries the reason: the backlight behind a plane stays at full, so the plane cannot take the glass below the panel's own
// black grey, and the slider's bottom has to stay a legible picture, not a black screen (PocketTerm35, 2026-11-26). Only brightness 0, the
// through-dark moment between two pictures, is fully black.
#define VRX_DIM_PLANE_MAX_PERMILLE VRX_STD_LIGHT_DIM_PLANE_MAX_ALPHA_PERMILLE

#define VRX_DIM_PLANE_OPAQUE 0xffffu    // the plane property's alpha range

// The alpha of the black plane for the light's shown brightness `shown` (per mille, perceived) given the standard's lit floor:
//   shown 1000        0 (no plane)
//   shown = floor     VRX_DIM_PLANE_MAX_PERMILLE of opaque (the dimmest lit screen)
//   in between        linear in shown, so the whole slider moves the picture
//   below the floor   continues to fully opaque at 0: a fade through dark is smooth, and 0 alone is black.
// The person's own level is never below the floor (vrx_screen_light_target), so only a transition passes through the lower part.
uint64_t vrx_dim_plane_alpha(uint16_t shown, uint16_t floor);

#endif
