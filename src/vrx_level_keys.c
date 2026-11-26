// SPDX-License-Identifier: MIT
#include "vrx_level_keys.h"

enum vrx_level_key vrx_level_key_of(uint32_t key) {
    switch (key) {
    case 99: return VRX_LEVEL_SCREENSHOT;
    case 580: return VRX_LEVEL_CAROUSEL;
    case 113: return VRX_LEVEL_MUTE;
    case 114: return VRX_LEVEL_VOLUME_DOWN;
    case 115: return VRX_LEVEL_VOLUME_UP;
    case 224: return VRX_LEVEL_BRIGHTNESS_DOWN;
    case 225: return VRX_LEVEL_BRIGHTNESS_UP;
    case 163: return VRX_LEVEL_MEDIA_NEXT;
    case 164: case 200: case 201: return VRX_LEVEL_MEDIA_PLAYPAUSE;
    case 165: return VRX_LEVEL_MEDIA_PREVIOUS;
    case 166: return VRX_LEVEL_MEDIA_STOP;
    default: return VRX_LEVEL_NONE;
    }
}

const char *vrx_media_word(enum vrx_level_key key) {
    switch (key) {
    case VRX_LEVEL_MEDIA_PLAYPAUSE: return "playpause";
    case VRX_LEVEL_MEDIA_NEXT: return "next";
    case VRX_LEVEL_MEDIA_PREVIOUS: return "previous";
    case VRX_LEVEL_MEDIA_STOP: return "stop";
    default: return 0;
    }
}

int vrx_level_key_repeats(enum vrx_level_key key) {
    return key != VRX_LEVEL_NONE && key != VRX_LEVEL_SCREENSHOT && key != VRX_LEVEL_CAROUSEL && !vrx_media_word(key);
}

int vrx_is_alt(uint32_t key) {
    return key == 56 || key == 100;
}

int vrx_carousel_chord(uint32_t key, int alt_down) {
    return alt_down && key == 15;
}

uint16_t vrx_level_brightness_step(uint16_t stored, int dir, uint16_t step, uint16_t floor) {
    int v = (int) stored + (dir < 0 ? -(int) step : (int) step);
    if (v < (int) floor) v = floor;
    if (v > 1000) v = 1000;
    return (uint16_t) v;
}
