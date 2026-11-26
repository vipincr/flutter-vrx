// SPDX-License-Identifier: MIT
// The density file the compositor reads (vrx plan 0047 B4): the ppi the image resolved, and the millimetres every app is told.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <unity.h>

#include "vrx_display_conf.h"

void setUp(void) {}
void tearDown(void) {}

static char path[64];

static void write_conf(const char *text) {
    snprintf(path, sizeof path, "/tmp/vrx_display_conf_test.%d", (int) getpid());
    FILE *f = fopen(path, "w");
    TEST_ASSERT_NOT_NULL(f);
    fputs(text, f);
    fclose(f);
}

static void test_reads_the_ppi(void) {
    double ppi = 0;
    write_conf("ppi=229.0\nwidth_px=640\nheight_px=480\nsource=declared\n");
    TEST_ASSERT_TRUE(vrx_display_conf_ppi(path, &ppi));
    TEST_ASSERT_EQUAL_DOUBLE(229.0, ppi);
    remove(path);
}

static void test_no_file_is_no_answer(void) {
    double ppi = 7;
    TEST_ASSERT_FALSE(vrx_display_conf_ppi("/nonexistent/vrx/display.conf", &ppi));
    TEST_ASSERT_EQUAL_DOUBLE(7, ppi);
}

static void test_garbage_is_no_answer(void) {
    double ppi = 7;
    write_conf("ppi=abc\n");
    TEST_ASSERT_FALSE(vrx_display_conf_ppi(path, &ppi));
    write_conf("ppi=0\n");
    TEST_ASSERT_FALSE(vrx_display_conf_ppi(path, &ppi));
    write_conf("ppi=-5\n");
    TEST_ASSERT_FALSE(vrx_display_conf_ppi(path, &ppi));
    write_conf("width_px=640\n");
    TEST_ASSERT_FALSE(vrx_display_conf_ppi(path, &ppi));
    TEST_ASSERT_EQUAL_DOUBLE(7, ppi);
    remove(path);
}

static void test_the_last_good_line_wins(void) {
    double ppi = 0;
    write_conf("ppi=96\nppi=229.5\n");
    TEST_ASSERT_TRUE(vrx_display_conf_ppi(path, &ppi));
    TEST_ASSERT_EQUAL_DOUBLE(229.5, ppi);
    remove(path);
}

// the apps divide the pixels by the millimetres and by 6.299 px/mm (160 dp/in): at 229 ppi that is 1.43, which the PocketTerm35 needs
static void test_the_millimetres_give_the_apps_their_ratio(void) {
    uint32_t wmm = vrx_display_mm(640, 229.0);
    TEST_ASSERT_EQUAL_UINT32(71, wmm);
    double ratio = ((double) 640 / wmm) / (160.0 / 25.4);
    TEST_ASSERT_DOUBLE_WITHIN(0.01, 1.43, ratio);
    TEST_ASSERT_EQUAL_UINT32(1, vrx_display_mm(0, 229.0));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_reads_the_ppi);
    RUN_TEST(test_no_file_is_no_answer);
    RUN_TEST(test_garbage_is_no_answer);
    RUN_TEST(test_the_last_good_line_wins);
    RUN_TEST(test_the_millimetres_give_the_apps_their_ratio);
    return UNITY_END();
}
