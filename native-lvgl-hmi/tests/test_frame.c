#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "frame.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static uint32_t lv32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    /* pinned LVGL v8.3.11 lv_color32_t little-endian layout: b,g,r,a */
    return ((uint32_t) a << 24) | ((uint32_t) r << 16) | ((uint32_t) g << 8) | (uint32_t) b;
}

int main(void) {
    uint8_t out[4] = {0};
    frame_lv32_to_rgba(lv32(0xFF, 0, 0, 0), out);
    CHECK(out[0] == 0xFF && out[1] == 0 && out[2] == 0 && out[3] == 0xFF);
    frame_lv32_to_rgba(lv32(0, 0xFF, 0, 0), out);
    CHECK(out[0] == 0 && out[1] == 0xFF && out[2] == 0 && out[3] == 0xFF);
    frame_lv32_to_rgba(lv32(0x12, 0x34, 0x56, 0), out);
    CHECK(out[0] == 0x12 && out[1] == 0x34 && out[2] == 0x56 && out[3] == 0xFF);

    FrameBuffer fb;
    CHECK(frame_init(&fb, 8, 4, 10) == 0); /* stride 10 with 2 px padding */
    CHECK(fb.pixels != NULL);
    for (int y = 0; y < 4; ++y) {
        uint8_t *row = fb.pixels + (size_t) y * 10 * 4;
        row[8 * 4 + 0] = 0xAA;
        row[8 * 4 + 1] = 0xAA;
        row[9 * 4 + 0] = 0x55;
    }

    /* partial flush area into center; clipped out-of-range ignored */
    FrameRect r1 = {2, 1, 5, 2}; /* 4x2 */
    uint32_t src1[8];
    for (int i = 0; i < 8; ++i) {
        src1[i] = lv32((uint8_t) (10 + i), 20, 30, 0);
    }
    CHECK(frame_blit_lv32(&fb, src1, &r1, 0) == 0);
    for (int y = 1; y <= 2; ++y) {
        for (int x = 2; x <= 5; ++x) {
            int idx = (y - 1) * 4 + (x - 2);
            uint8_t *p = fb.pixels + (size_t) (y * 10 + x) * 4;
            CHECK(p[0] == (uint8_t) (10 + idx));
            CHECK(p[1] == 20 && p[2] == 30 && p[3] == 0xFF);
        }
    }
    /* untouched pixels remain initial black opaque; padding untouched */
    uint8_t *p00 = fb.pixels;
    CHECK(p00[0] == 0 && p00[1] == 0 && p00[2] == 0 && p00[3] == 0xFF);
    CHECK(fb.pixels[8 * 4 + 0] == 0xAA && fb.pixels[9 * 4 + 0] == 0x55);

    /* clipped area extending before origin and beyond image */
    FrameRect r2 = {-2, -1, 2, 1}; /* 5x3 source; visible dst x 0..2, y 0..1 */
    uint32_t src2[15];
    for (int y = 0; y < 3; ++y) {
        for (int x = 0; x < 5; ++x) {
            src2[y * 5 + x] = lv32((uint8_t) (x + 1), (uint8_t) (y + 1), 0, 0);
        }
    }
    CHECK(frame_blit_lv32(&fb, src2, &r2, 0) == 0);
    for (int y = 0; y <= 1; ++y) {
        for (int x = 0; x <= 2; ++x) {
            int sx = x + 2; /* x - (-2) */
            int sy = y + 1; /* y - (-1) */
            uint8_t *p = fb.pixels + (size_t) (y * 10 + x) * 4;
            CHECK(p[0] == (uint8_t) (sx + 1));
            CHECK(p[1] == (uint8_t) (sy + 1));
            CHECK(p[2] == 0 && p[3] == 0xFF);
        }
    }
    FrameRect r3 = {100, 100, 110, 110};
    CHECK(frame_blit_lv32(&fb, src1, &r3, 0) == 0); /* completely clipped: no write */

    /* source stride support: rows have padding */
    uint32_t srow[10];
    memset(srow, 0, sizeof(srow));
    srow[0] = lv32(1, 2, 3, 0);
    srow[1] = lv32(4, 5, 6, 0);
    srow[4] = lv32(7, 8, 9, 0);
    srow[5] = lv32(10, 11, 12, 0);
    FrameRect r4 = {0, 0, 1, 1};
    CHECK(frame_blit_lv32(&fb, srow, &r4, 4) == 0); /* row stride 4 */
    CHECK(fb.pixels[1 * 10 * 4 + 0 * 4 + 0] == 7);
    CHECK(fb.pixels[1 * 10 * 4 + 1 * 4 + 0] == 10);

    /* rotating fake window buffers preserve entire frame and padding */
    int32_t stride = 12;
    size_t buf_bytes = (size_t) stride * 4 * 4;
    uint8_t *bufs[2];
    for (int k = 0; k < 2; ++k) {
        bufs[k] = (uint8_t *) malloc(buf_bytes);
        memset(bufs[k], 0xEE, buf_bytes); /* sentinel padding */
    }
    CHECK(frame_copy_to_window(&fb, 8, 4, stride, FRAME_FORMAT_RGBA_8888, bufs[0]) == 0);
    CHECK(frame_copy_to_window(&fb, 8, 4, stride, FRAME_FORMAT_RGBA_8888, bufs[1]) == 0);
    for (int k = 0; k < 2; ++k) {
        for (int y = 0; y < 4; ++y) {
            uint8_t *drow = bufs[k] + (size_t) y * stride * 4;
            uint8_t *srow2 = fb.pixels + (size_t) y * fb.stride * 4;
            CHECK(memcmp(drow, srow2, 8 * 4) == 0);
            for (int x = 8; x < stride; ++x) {
                CHECK(drow[x * 4 + 0] == 0xEE);
                CHECK(drow[x * 4 + 3] == 0xEE);
            }
        }
    }
    /* RGBX forces alpha opaque */
    CHECK(frame_copy_to_window(&fb, 8, 4, stride, FRAME_FORMAT_RGBX_8888, bufs[0]) == 0);
    for (int y = 0; y < 4; ++y) {
        uint8_t *drow = bufs[0] + (size_t) y * stride * 4;
        for (int x = 0; x < 8; ++x) {
            CHECK(drow[x * 4 + 3] == 0xFF);
        }
    }
    /* invalid inputs fail closed */
    CHECK(frame_copy_to_window(&fb, 8, 4, 7, FRAME_FORMAT_RGBA_8888, bufs[0]) < 0);
    CHECK(frame_copy_to_window(&fb, 8, 4, stride, 99, bufs[0]) < 0);
    CHECK(frame_copy_to_window(&fb, 9, 4, stride, FRAME_FORMAT_RGBA_8888, bufs[0]) < 0);
    CHECK(frame_blit_lv32(&fb, NULL, &r4, 0) < 0);
    FrameRect bad = {0, 0, -1, 0};
    CHECK(frame_blit_lv32(&fb, srow, &bad, 0) < 0);

    free(bufs[0]);
    free(bufs[1]);
    frame_free(&fb);
    CHECK(fb.pixels == NULL && fb.width == 0);

    if (failures != 0) {
        fprintf(stderr, "%d failures\n", failures);
        return 1;
    }
    printf("frame tests OK\n");
    return 0;
}
