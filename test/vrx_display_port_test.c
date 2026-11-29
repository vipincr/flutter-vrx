// SPDX-License-Identifier: MIT
// The compositor's door to the display's light (vrx plan 0049 Part C), against a fake writer that keeps libvrx-light's contract:
// it writes only when (state, device generation) differs from what it wrote, and a restart moves the generation and applies the last
// order again. The defect these hold: a Screen-off order, then the MCU restarted behind the compositor, and the compositor believed the
// light was already dark (bl_level) and never wrote it, so the panel came up lit.
#include <string.h>

#include <unity.h>

#include "vrx_display_port.h"
#include "vrx_light_standard.h"
#include "vrx_screen_light.h"

// the fake device, with its own state: what the glass shows is what was last written since its last restart
static struct {
    bool want_lit, applied_lit;       // libvrx-light's want and applied
    int want_level, applied_level;
    unsigned gen, applied_gen;
    bool have_applied;
    int writes;                       // writes that reached the device
    bool glass_lit;                   // what the device shows now: a restart powers up dark (program v7)
    int glass_level;
    int fail;                         // the write's error, 0 none
    int failed_calls;
    char cause[16];
} dev;

static bool same(bool al, int alv, bool bl, int blv) { return al == bl && (!al || alv == blv); }

static int dev_apply(bool lit, int level) {
    dev.want_lit = lit;
    dev.want_level = level;
    if (dev.have_applied && dev.applied_gen == dev.gen && same(dev.applied_lit, dev.applied_level, lit, level)) return 0;
    if (dev.fail) return dev.fail;
    dev.writes++;
    dev.glass_lit = lit;
    dev.glass_level = lit ? level : 0;
    dev.applied_lit = lit;
    dev.applied_level = level;
    dev.applied_gen = dev.gen;
    dev.have_applied = true;
    return 0;
}

static int op_write(void *ctx, bool lit, int level) { (void) ctx; return dev_apply(lit, level); }
static int op_restarted(void *ctx, const char *cause) {
    (void) ctx;
    snprintf(dev.cause, sizeof dev.cause, "%s", cause);
    dev.gen++;
    dev.glass_lit = false;            // the RP2040 comes up dark
    dev.glass_level = 0;
    return dev_apply(dev.want_lit, dev.want_level);
}
static void op_failed(void *ctx, int err) { (void) ctx; (void) err; dev.failed_calls++; }

static const struct vrx_display_port_ops ops = { op_write, op_restarted, op_failed, NULL };
static struct vrx_display_port port;

// the compositor's light_apply, as it maps what the fade shows to a device level
#define MAXLEVEL 100
static struct vrx_light map;

static void shown_apply(void *ctx, uint16_t shown) {
    (void) ctx;
    vrx_display_port_show(&port, shown > 0, shown ? vrx_light_level(&map, shown) : 0);
}
static int read_level(void *ctx) { (void) ctx; return -1; }
static int read_stored(void *ctx) { (void) ctx; return 700; }
static int write_stored(void *ctx, uint16_t v) { (void) ctx; (void) v; return 0; }
static struct vrx_screen_light sl;

void setUp(void) {
    memset(&dev, 0, sizeof dev);
    vrx_display_port_init(&port, &ops);
    vrx_light_init_scale(&map, VRX_LIGHT_SCALE_LINEAR, MAXLEVEL);
    struct vrx_screen_light_ops sops = { read_level, read_stored, write_stored, shown_apply, NULL };
    vrx_screen_light_open(&sl, &sops, NULL, VRX_STD_LIGHT_FLOOR_PERMILLE);
}
void tearDown(void) {}

static void lit_at_once(void) { vrx_screen_light_go(&sl, 0, true, 0); }
static void dark_at_once(void) { vrx_screen_light_go(&sl, 0, false, 0); }

void test_a_dark_order_then_a_device_restart_writes_dark_again(void) {
    lit_at_once();
    dark_at_once();
    TEST_ASSERT_FALSE(dev.glass_lit);
    dev.glass_lit = true;             // the restart lit the panel behind our back (the stock power-up): the defect's state
    vrx_display_port_restarted(&port, "mcu-up");
    TEST_ASSERT_FALSE_MESSAGE(dev.glass_lit, "the restart is answered by writing dark again");
    TEST_ASSERT_EQUAL_STRING("mcu-up", dev.cause);
}

void test_an_unchanged_order_writes_nothing(void) {
    lit_at_once();
    const int writes = dev.writes;
    vrx_display_port_show(&port, true, port.level);
    vrx_display_port_show(&port, true, port.level);
    lit_at_once();
    TEST_ASSERT_EQUAL(writes, dev.writes);
}

void test_a_resume_applies_the_light_again(void) {
    lit_at_once();
    TEST_ASSERT_TRUE(dev.glass_lit);
    const int level = dev.glass_level;
    dev.glass_lit = false;            // the resume left the backlight dark
    dev.glass_level = 0;
    vrx_display_port_restarted(&port, "resume");
    TEST_ASSERT_TRUE(dev.glass_lit);
    TEST_ASSERT_EQUAL(level, dev.glass_level);
}

void test_a_lit_restart_comes_back_lit_at_the_same_level(void) {
    lit_at_once();
    const int level = dev.glass_level;
    TEST_ASSERT_TRUE(level > 0);
    vrx_display_port_restarted(&port, "mcu-up");
    TEST_ASSERT_TRUE(dev.glass_lit);
    TEST_ASSERT_EQUAL(level, dev.glass_level);
}

void test_the_port_reports_what_was_applied_not_what_was_asked(void) {
    lit_at_once();
    TEST_ASSERT_TRUE(port.lit);
    int lit_level = port.level;
    dev.fail = -5;                    // the tty is gone: the dark order is refused
    dark_at_once();
    TEST_ASSERT_TRUE_MESSAGE(port.lit, "a refused write leaves the applied state as it was");
    TEST_ASSERT_EQUAL(lit_level, port.level);
}

void test_a_failing_device_is_said_once_per_restart_not_once_per_step(void) {
    dev.fail = -5;
    for (int i = 0; i < 20; i++) vrx_display_port_show(&port, true, 10 + i);
    TEST_ASSERT_EQUAL(1, dev.failed_calls);
    vrx_display_port_restarted(&port, "tty-back");
    vrx_display_port_show(&port, true, 50);
    TEST_ASSERT_EQUAL(2, dev.failed_calls);
}

void test_the_panel_has_a_name_for_the_screen_report(void) {
    TEST_ASSERT_EQUAL_UINT32(VRX_PANEL_ON, port.panel);
    vrx_display_port_panel(&port, VRX_PANEL_PLANES_OFF);
    TEST_ASSERT_EQUAL_STRING("planes-off", vrx_display_port_panel_name(port.panel));
    TEST_ASSERT_EQUAL_STRING("dpms-off", vrx_display_port_panel_name(VRX_PANEL_DPMS_OFF));
    TEST_ASSERT_EQUAL_STRING("on", vrx_display_port_panel_name(VRX_PANEL_ON));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_a_dark_order_then_a_device_restart_writes_dark_again);
    RUN_TEST(test_an_unchanged_order_writes_nothing);
    RUN_TEST(test_a_resume_applies_the_light_again);
    RUN_TEST(test_a_lit_restart_comes_back_lit_at_the_same_level);
    RUN_TEST(test_the_port_reports_what_was_applied_not_what_was_asked);
    RUN_TEST(test_a_failing_device_is_said_once_per_restart_not_once_per_step);
    RUN_TEST(test_the_panel_has_a_name_for_the_screen_report);
    return UNITY_END();
}
