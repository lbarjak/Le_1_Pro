#include "fill.h"

#include <stddef.h>

int fill_solid_rows(int32_t width, int32_t height, int32_t stride, int32_t format,
                    uint8_t r, uint8_t g, uint8_t b, uint8_t *bits) {
    if (width <= 0 || height <= 0 || width > FILL_MAX_DIM || height > FILL_MAX_DIM) {
        return -1;
    }
    if (stride < width || stride > FILL_MAX_STRIDE) {
        return -2;
    }
    if (format != FILL_FORMAT_RGBA_8888 && format != FILL_FORMAT_RGBX_8888) {
        return -3;
    }
    if (bits == NULL) {
        return -4;
    }
    size_t row_bytes = (size_t) width * 4u;
    size_t row_stride = (size_t) stride * 4u;
    size_t height_z = (size_t) height;
    if (height_z > (SIZE_MAX - row_stride) / row_stride) {
        return -5;
    }
    for (int32_t y = 0; y < height; ++y) {
        uint8_t *row = bits + (size_t) y * row_stride;
        for (size_t x = 0; x < row_bytes; x += 4u) {
            row[x] = r;
            row[x + 1u] = g;
            row[x + 2u] = b;
            row[x + 3u] = 0xFF;
        }
    }
    return 0;
}

int fill_green_rows(int32_t width, int32_t height, int32_t stride, int32_t format,
                    uint8_t *bits) {
    return fill_solid_rows(width, height, stride, format, 0, 255, 0, bits);
}
