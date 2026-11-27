// SPDX-License-Identifier: MIT
//
// Does the display link carry audio, and what then does "screen off" do?
//
// On a board whose speaker is fed from HDMI audio (the PocketTerm35), turning
// the CRTC off (ACTIVE=0) stops the HDMI link and the audio with it, so music
// went silent whenever the screen went dark. A sink takes audio when its EDID
// says so; the test is the one vc4 makes (drm_detect_monitor_audio): the
// CEA-861 extension's basic-audio bit, or an audio data block in its data
// block collection. Pure: the caller reads the EDID blob.

#ifndef VRX_EDID_H
#define VRX_EDID_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// True when the EDID (base block plus extensions, `len` bytes) declares audio.
bool vrx_edid_has_audio(const uint8_t *edid, size_t len);

enum vrx_screen_off_mode {
    VRX_OFF_CRTC,    // CRTC ACTIVE=0: the link stops (no audio to keep)
    VRX_OFF_PLANES,  // CRTC stays active, every plane off: black scanout, the link and its audio run on
};

enum vrx_screen_off_mode vrx_screen_off_mode(bool link_audio);

#endif
