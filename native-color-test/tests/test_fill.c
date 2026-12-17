#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "colour.h"
#include "fill.h"
#include "touch_state.h"

static void expect_pixel(const uint8_t *row, int x, uint8_t r, uint8_t g, uint8_t b) {
    assert(row[x * 4 + 0] == r);
    assert(row[x * 4 + 1] == g);
    assert(row[x * 4 + 2] == b);
    assert(row[x * 4 + 3] == 0xFF);
}

static void test_all_colours_with_padding(void) {
    const int32_t width = 7;
    const int32_t height = 5;
    const int32_t stride = 10;
    const size_t total = (size_t) stride * (size_t) height * 4u + 64u;
    uint8_t *buffer = (uint8_t *) malloc(total);
    assert(buffer != NULL);
    const uint8_t colours[3][3] = {{255, 0, 0}, {255, 255, 0}, {0, 255, 0}};
    for (int c = 0; c < 3; ++c) {
        memset(buffer, 0xA5, total);
        assert(fill_solid_rows(width, height, stride, FILL_FORMAT_RGBA_8888,
                               colours[c][0], colours[c][1], colours[c][2], buffer) == 0);
        for (int32_t y = 0; y < height; ++y) {
            uint8_t *row = buffer + (size_t) y * (size_t) stride * 4u;
            for (int32_t x = 0; x < width; ++x) {
                expect_pixel(row, x, colours[c][0], colours[c][1], colours[c][2]);
            }
            for (size_t b = (size_t) width * 4u; b < (size_t) stride * 4u; ++b) {
                assert(row[b] == 0xA5);
            }
        }
        for (size_t b = (size_t) stride * (size_t) height * 4u; b < total; ++b) {
            assert(buffer[b] == 0xA5);
        }
    }
    free(buffer);
}

static void test_formats_bounds_and_errors(void) {
    uint8_t buffer[64];
    memset(buffer, 0x11, sizeof(buffer));
    assert(fill_solid_rows(4, 4, 4, FILL_FORMAT_RGBX_8888, 255, 255, 0, buffer) == 0);
    expect_pixel(buffer, 0, 255, 255, 0);
    expect_pixel(buffer, 15, 255, 255, 0);
    memset(buffer, 0x11, sizeof(buffer));
    assert(fill_green_rows(4, 4, 4, FILL_FORMAT_RGBA_8888, buffer) == 0);
    expect_pixel(buffer, 0, 0, 255, 0);
    memset(buffer, 0x11, sizeof(buffer));
    assert(fill_solid_rows(0, 4, 4, FILL_FORMAT_RGBA_8888, 255, 0, 0, buffer) == -1);
    assert(fill_solid_rows(4, 0, 4, FILL_FORMAT_RGBA_8888, 255, 0, 0, buffer) == -1);
    assert(fill_solid_rows(FILL_MAX_DIM + 1, 1, FILL_MAX_DIM + 1, FILL_FORMAT_RGBA_8888,
                           255, 0, 0, buffer) == -1);
    assert(fill_solid_rows(4, 4, 3, FILL_FORMAT_RGBA_8888, 255, 0, 0, buffer) == -2);
    assert(fill_solid_rows(4, 4, FILL_MAX_STRIDE + 1, FILL_FORMAT_RGBA_8888, 255, 0, 0, buffer) == -2);
    assert(fill_solid_rows(4, 4, 4, 3, 255, 0, 0, buffer) == -3);
    assert(fill_solid_rows(4, 4, 4, FILL_FORMAT_RGBA_8888, 255, 0, 0, NULL) == -4);
    for (size_t i = 0; i < sizeof(buffer); ++i) {
        assert(buffer[i] == 0x11);
    }
}

static void test_colour_cycle(void) {
    ColourState state;
    colour_state_init(&state);
    assert(state.index == COLOUR_RED && state.taps == 0);
    uint8_t r = 0, g = 0, b = 0;
    colour_rgb(state.index, &r, &g, &b);
    assert(r == 255 && g == 0 && b == 0);
    colour_state_advance(&state);
    assert(state.index == COLOUR_YELLOW && state.taps == 1);
    colour_rgb(state.index, &r, &g, &b);
    assert(r == 255 && g == 255 && b == 0);
    colour_state_advance(&state);
    assert(state.index == COLOUR_GREEN && state.taps == 2);
    colour_rgb(state.index, &r, &g, &b);
    assert(r == 0 && g == 255 && b == 0);
    colour_state_advance(&state);
    assert(state.index == COLOUR_RED && state.taps == 3);
    colour_state_advance(&state);
    assert(state.index == COLOUR_YELLOW && state.taps == 4);
    assert(strcmp(colour_name(COLOUR_RED), "red") == 0);
    assert(strcmp(colour_name(COLOUR_YELLOW), "yellow") == 0);
    assert(strcmp(colour_name(COLOUR_GREEN), "green") == 0);
}

static void test_tap_state_machine(void) {
    TapState state;
    tap_state_init(&state);
    /* simple valid tap */
    assert(tap_state_handle(&state, TAP_DOWN, 1, 0) == 0);
    assert(tap_state_handle(&state, TAP_MOVE, 1, 0) == 0);
    assert(tap_state_handle(&state, TAP_UP, 1, 0) == 1);
    /* duplicate up does not advance */
    assert(tap_state_handle(&state, TAP_UP, 1, 0) == 0);
    /* up without down does not advance */
    assert(tap_state_handle(&state, TAP_UP, 1, 3) == 0);
    /* cancel cancels an active gesture */
    assert(tap_state_handle(&state, TAP_DOWN, 1, 0) == 0);
    assert(tap_state_handle(&state, TAP_CANCEL, 1, 0) == 0);
    assert(tap_state_handle(&state, TAP_UP, 1, 0) == 0);
    /* multi-touch cancels and never advances */
    assert(tap_state_handle(&state, TAP_DOWN, 1, 0) == 0);
    assert(tap_state_handle(&state, TAP_MULTITOUCH, 2, 0) == 0);
    assert(tap_state_handle(&state, TAP_UP, 2, 0) == 0);
    assert(tap_state_handle(&state, TAP_DOWN, 2, 0) == 0);
    assert(tap_state_handle(&state, TAP_UP, 1, 0) == 0);
    /* pointer id change invalidates gesture */
    assert(tap_state_handle(&state, TAP_DOWN, 1, 4) == 0);
    assert(tap_state_handle(&state, TAP_MOVE, 2, 4) == 0);
    assert(tap_state_handle(&state, TAP_UP, 1, 4) == 0);
    /* unrelated events are ignored */
    assert(tap_state_handle(&state, TAP_OTHER, 1, 0) == 0);
    /* next valid tap still works after invalid attempts */
    assert(tap_state_handle(&state, TAP_DOWN, 1, 7) == 0);
    assert(tap_state_handle(&state, TAP_UP, 1, 7) == 1);
}

int main(void) {
    test_all_colours_with_padding();
    test_formats_bounds_and_errors();
    test_colour_cycle();
    test_tap_state_machine();
    printf("host tests PASSED (4 tests, 0 failures)\n");
    return 0;
}
