add_executable(platformchannel_test
    platformchannel_test.c
)

target_link_libraries(
    platformchannel_test
    flutterpi_module
    Unity
)

add_test(platformchannel_test platformchannel_test)

add_executable(flutterpi_test
    flutterpi_test.c
)

target_link_libraries(
    flutterpi_test
    flutterpi_module
    Unity
)

add_test(flutterpi_test flutterpi_test)
# vrx camera plugin: the pure wire parts need no flutter-pi and no Linux
add_executable(vrx_camera_wire_test
    vrx_camera_wire_test.c
    ../src/plugins/vrx_camera/wire.c
)

target_include_directories(vrx_camera_wire_test PRIVATE ../src)

target_link_libraries(
    vrx_camera_wire_test
    Unity
)

add_test(vrx_camera_wire_test vrx_camera_wire_test)

# the compositor's VT hold (plan 0028 D2): a fake ioctl, no VT needed
add_executable(vrx_vt_test
    vrx_vt_test.c
    ../src/vrx_vt.c
)

target_include_directories(vrx_vt_test PRIVATE ../src)

target_link_libraries(
    vrx_vt_test
    Unity
)

add_test(vrx_vt_test vrx_vt_test)

# the power-off countdown's wire: numbers and sizes vrx-host encodes
add_executable(vrx_ipc_power_off_wire_test
    vrx_ipc_power_off_wire_test.c
)

target_include_directories(vrx_ipc_power_off_wire_test PRIVATE ../src)

target_link_libraries(
    vrx_ipc_power_off_wire_test
    Unity
)

add_test(vrx_ipc_power_off_wire_test vrx_ipc_power_off_wire_test)

# the frame hand-off's wire (plan 0048 D4): numbers, sizes and offsets vrx-host decodes
add_executable(vrx_ipc_frame_wire_test
    vrx_ipc_frame_wire_test.c
)

target_include_directories(vrx_ipc_frame_wire_test PRIVATE ../src)

target_link_libraries(
    vrx_ipc_frame_wire_test
    Unity
)

add_test(vrx_ipc_frame_wire_test vrx_ipc_frame_wire_test)

# the one sender of a compositor message, and the frame hand-off's descriptors riding it (plan 0048 D4)
add_executable(vrx_ipc_send_test
    vrx_ipc_send_test.c
    ../src/vrx_ipc_send.c
)

target_include_directories(vrx_ipc_send_test PRIVATE ../src)

target_link_libraries(
    vrx_ipc_send_test
    Unity
)

add_test(vrx_ipc_send_test vrx_ipc_send_test)

# the light's sequence (plan 0033): the stored brightness, the migration, the fade, retargeting; a fake device and clock
add_executable(vrx_screen_light_test
    vrx_screen_light_test.c
    ../src/vrx_screen_light.c
)

target_include_directories(vrx_screen_light_test PRIVATE ../src)

target_link_libraries(
    vrx_screen_light_test
    Unity
    ${VRX_LIGHT_TARGET}
)

add_test(vrx_screen_light_test vrx_screen_light_test)

# the compositor's door to the display's light (plan 0049 Part C): a fake writer with libvrx-light's (state, generation) contract
add_executable(vrx_display_port_test
    vrx_display_port_test.c
    ../src/vrx_display_port.c
    ../src/vrx_screen_light.c
)

target_include_directories(vrx_display_port_test PRIVATE ../src)

target_link_libraries(
    vrx_display_port_test
    Unity
    ${VRX_LIGHT_TARGET}
)

add_test(vrx_display_port_test vrx_display_port_test)

# the black plane a screen with no dimmable light dims by: a legible dimmest level, black only at 0
add_executable(vrx_dim_plane_test
    vrx_dim_plane_test.c
    ../src/vrx_dim_plane.c
)

target_include_directories(vrx_dim_plane_test PRIVATE ../src)

target_link_libraries(
    vrx_dim_plane_test
    Unity
)

add_test(vrx_dim_plane_test vrx_dim_plane_test)

# the resume's presentation (plan 0034): the splash in the dark, the wake's wait for the essentials, the dip, the splash file
add_executable(vrx_resume_test
    vrx_resume_test.c
    ../src/vrx_resume.c
)

target_include_directories(vrx_resume_test PRIVATE ../src)

target_link_libraries(
    vrx_resume_test
    Unity
    ${VRX_LIGHT_TARGET}
)

add_test(vrx_resume_test vrx_resume_test)

# vrx-linux, which owns the screen's words (vectors/screen-wire.json) and the UI standard the light's header is generated from
set(VRX_LINUX_DIR "${CMAKE_SOURCE_DIR}/../vrx/yocto/layers/vrx/vrx-linux" CACHE PATH "vrx-linux, the owner of the vectors and of the vendored UI standard")

add_executable(vrx_ipc_screen_wire_test
    vrx_ipc_screen_wire_test.c
)

target_include_directories(vrx_ipc_screen_wire_test PRIVATE ../src)

target_link_libraries(
    vrx_ipc_screen_wire_test
    Unity
)

add_test(NAME vrx_ipc_screen_wire_test COMMAND vrx_ipc_screen_wire_test "${VRX_LINUX_DIR}/vectors/screen-wire.json")

# src/vrx_light_standard.h is generated from vrx-linux's vendored standard: a re-vendor that leaves it stale fails here
# (and in the pre-push hook). A missing standard fails too.
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
add_test(NAME vrx_light_standard_header
    COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/scripts/ui-standard-light.py"
            "${VRX_LINUX_DIR}/flutter/vrx_kit/standard/vrx-ui-standard.toml" --check)

# the keys that move a level (plan 0037 D6): which kernel codes are level keys, and the brightness step with its floor
add_executable(vrx_level_keys_test
    vrx_level_keys_test.c
    ../src/vrx_level_keys.c
)

target_include_directories(vrx_level_keys_test PRIVATE ../src)

target_link_libraries(
    vrx_level_keys_test
    Unity
)

add_test(vrx_level_keys_test vrx_level_keys_test)

# the density file the compositor reads (plan 0047 B4): the ppi the image resolved and the millimetres every app is told
add_executable(vrx_display_conf_test
    vrx_display_conf_test.c
    ../src/vrx_display_conf.c
)

target_include_directories(vrx_display_conf_test PRIVATE ../src)

target_link_libraries(
    vrx_display_conf_test
    Unity
    m
)

add_test(vrx_display_conf_test vrx_display_conf_test)

# the call a key makes on vrx-host (plan 0048 D4): the request it sends and how it reads the answer, over a socket pair
add_executable(vrx_host_call_test
    vrx_host_call_test.c
    ../src/vrx_host_call.c
)

target_include_directories(vrx_host_call_test PRIVATE ../src)

target_link_libraries(
    vrx_host_call_test
    Unity
    Threads::Threads
)

add_test(vrx_host_call_test vrx_host_call_test)

# frame pacing for a vrx app: one frame per vblank, never an older one (idle-power audit)
add_executable(vrx_vsync_test
    vrx_vsync_test.c
    ../src/vrx_vsync.c
)

target_include_directories(vrx_vsync_test PRIVATE ../src)

target_link_libraries(
    vrx_vsync_test
    Unity
)

add_test(vrx_vsync_test vrx_vsync_test)

# does the display link carry audio (screen off keeps it): the vc4 EDID test (idle-power/audio fix)
add_executable(vrx_edid_test
    vrx_edid_test.c
    ../src/vrx_edid.c
)

target_include_directories(vrx_edid_test PRIVATE ../src)

target_link_libraries(
    vrx_edid_test
    Unity
)

add_test(vrx_edid_test vrx_edid_test)
