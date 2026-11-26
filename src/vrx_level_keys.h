// SPDX-License-Identifier: MIT
// The keys that move a level (vrx plan 0037 D6), generic: the kernel's key codes for volume, mute and brightness, named here once, and the
// brightness step. Pure, so a host runs it; the compositor decides what each does. No board names a key: a board that has one reports it.
#ifndef VRX_LEVEL_KEYS_H
#define VRX_LEVEL_KEYS_H

#include <stdint.h>

enum vrx_level_key {
    VRX_LEVEL_NONE = 0,
    VRX_LEVEL_VOLUME_UP,
    VRX_LEVEL_VOLUME_DOWN,
    VRX_LEVEL_MUTE,
    VRX_LEVEL_BRIGHTNESS_UP,
    VRX_LEVEL_BRIGHTNESS_DOWN,
    // not a level but the same table of kernel codes: Print Screen takes a screenshot (vrx plan 0048 D5), and does not repeat
    VRX_LEVEL_SCREENSHOT,
};

// What a Linux key code (input-event-codes.h: KEY_MUTE 113, KEY_VOLUMEDOWN 114, KEY_VOLUMEUP 115, KEY_BRIGHTNESSDOWN 224,
// KEY_BRIGHTNESSUP 225, and KEY_SYSRQ 99, which is Print Screen: a USB keyboard's usage 0x46, and the PocketTerm35's Fn+Select) is, or
// VRX_LEVEL_NONE. The numbers are the kernel's ABI.
enum vrx_level_key vrx_level_key_of(uint32_t linux_key);

// Whether a held key of this kind repeats: the levels do (a held volume key keeps stepping), a screenshot does not.
int vrx_level_key_repeats(enum vrx_level_key key);

// The person's brightness one `step` (the standard's [light] step) up (dir > 0) or down, per mille, held to [floor, 1000]: a key never
// takes a lit screen below its floor, which is the dimmest still readable ([light] lit_floor_permille).
uint16_t vrx_level_brightness_step(uint16_t stored, int dir, uint16_t step, uint16_t floor);

#endif
