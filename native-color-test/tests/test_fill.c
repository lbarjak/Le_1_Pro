#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fill.h"

static void test_valid_geometry_and_stride_padding(void) {
    const int32_t width = 7;
    const int32_t height = 5;
    const int32_t stride = 10;
    const size_t total = (size_t) stride * (size_t) height * 4u + 64u;
    uint8_t *buffer = (uint8_t *) malloc(total);
    assert(buffer != NULL);
    memset(buffer, 0xA5, total);
    assert(fill_green_rows(width, height, stride, FILL_FORMAT_RGBA_8888, buffer) == 0);
    for (int32_t y = 0; y < height; ++y) {
        uint8_t *row = buffer + (size_t) y * (size_t) stride * 4u;
        for (int32_t x = 0; x < width; ++x) {
            assert(row[x * 4 + 0] == 0x00);
            assert(row[x * 4 + 1] == 0xFF);
            assert(row[x * 4 + 2] == 0x00);
            assert(row[x * 4 + 3] == 0xFF);
        }
        for (size_t b = (size_t) width * 4u; b < (size_t) stride * 4u; ++b) {
            assert(row[b] == 0xA5);
        }
    }
    for (size_t b = (size_t) stride * (size_t) height * 4u; b < total; ++b) {
        assert(buffer[b] == 0xA5);
    }
    free(buffer);
}

static void test_formats_and_errors(void) {
    uint8_t buffer[64];
    memset(buffer, 0x11, sizeof(buffer));
    assert(fill_green_rows(4, 4, 4, FILL_FORMAT_RGBX_8888, buffer) == 0);
    assert(buffer[0] == 0x00 && buffer[1] == 0xFF && buffer[2] == 0x00 && buffer[3] == 0xFF);
    memset(buffer, 0x11, sizeof(buffer));
    assert(fill_green_rows(0, 4, 4, FILL_FORMAT_RGBA_8888, buffer) == -1);
    assert(fill_green_rows(4, 0, 4, FILL_FORMAT_RGBA_8888, buffer) == -1);
    assert(fill_green_rows(FILL_MAX_DIM + 1, 1, FILL_MAX_DIM + 1, FILL_FORMAT_RGBA_8888, buffer) == -1);
    assert(fill_green_rows(4, 4, 3, FILL_FORMAT_RGBA_8888, buffer) == -2);
    assert(fill_green_rows(4, 4, FILL_MAX_STRIDE + 1, FILL_FORMAT_RGBA_8888, buffer) == -2);
    assert(fill_green_rows(4, 4, 4, 3, buffer) == -3);
    assert(fill_green_rows(4, 4, 4, FILL_FORMAT_RGBA_8888, NULL) == -4);
    for (size_t i = 0; i < sizeof(buffer); ++i) {
        assert(buffer[i] == 0x11);
    }
}

int main(void) {
    test_valid_geometry_and_stride_padding();
    test_formats_and_errors();
    printf("host fill tests PASSED (2 tests, 0 failures)\n");
    return 0;
}
