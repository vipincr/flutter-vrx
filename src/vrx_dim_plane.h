// SPDX-License-Identifier: MIT
// The black plane a screen dims by when its light cannot dim (no backlight device, and an MCU that does not speak the vrx light
// protocol). Pure: shown brightness in, plane alpha out.
#ifndef VRX_DIM_PLANE_H
#define VRX_DIM_PLANE_H

#include <stdint.h>

// The most a lit screen is dimmed by a plane, per mille of full alpha. A plane only blends the picture towards black; the backlight
// behind it stays at full, so the panel's own black is a grey and the plane cannot make the glass darker than that. At 600 the
// picture keeps 40 percent of its encoded value: white text is 13 percent of full luminance (0.4^2.2) against a panel black of
// 0.2-0.5 percent, a clearly readable 3.6:1 under WCAG's 0.05 flare, and that is the dimmest the slider goes. At the standard's floor
// ([light] lit_floor_permille, 80) a real backlight is below one percent of full luminance, which no plane can imitate (a plane
// that tried left a black screen under a lit backlight: PocketTerm35, 2026-11-26, alpha 92 percent at the slider's bottom). Only
// brightness 0, the through-dark moment between two pictures, is fully black.
#define VRX_DIM_PLANE_MAX_PERMILLE 600u

#define VRX_DIM_PLANE_OPAQUE 0xffffu    // the plane property's alpha range

// The alpha of the black plane for the light's shown brightness `shown` (per mille, perceived) given the standard's lit floor:
//   shown 1000        0 (no plane)
//   shown = floor     VRX_DIM_PLANE_MAX_PERMILLE of opaque (the dimmest lit screen)
//   in between        linear in shown, so the whole slider moves the picture
//   below the floor   continues to fully opaque at 0: a fade through dark is smooth, and 0 alone is black.
// The person's own level is never below the floor (vrx_screen_light_target), so only a transition passes through the lower part.
uint64_t vrx_dim_plane_alpha(uint16_t shown, uint16_t floor);

#endif
