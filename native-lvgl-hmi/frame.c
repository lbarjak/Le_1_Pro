#include "frame.h"

#include <stdlib.h>
#include <string.h>

#define FRAME_EDGE 8

static int frame_valid_dims(int32_t w, int32_t h) {
    return w > 0 && h > 0 && w <= FRAME_MAX_DIM && h <= FRAME_MAX_DIM;
}

int frame_init(FrameBuffer *fb, int32_t width, int32_t height, int32_t stride) {
    if (fb == NULL) {
        return -1;
    }
    memset(fb, 0, sizeof(*fb));
    if (!frame_valid_dims(width, height)) {
        return -2;
    }
    if (stride < width || stride > FRAME_MAX_DIM) {
        return -3;
    }
    size_t row_bytes = (size_t) stride * 4u;
    size_t total = row_bytes * (size_t) height;
    if (total / row_bytes != (size_t) height) {
        return -4;
    }
    uint8_t *pixels = (uint8_t *) calloc(total, 1u);
    if (pixels == NULL) {
        return -5;
    }
    fb->pixels = pixels;
    fb->width = width;
    fb->height = height;
    fb->stride = stride;
    frame_clear(fb);
    return 0;
}

void frame_free(FrameBuffer *fb) {
    if (fb == NULL) {
        return;
    }
    free(fb->pixels);
    memset(fb, 0, sizeof(*fb));
}

void frame_clear(FrameBuffer *fb) {
    if (fb == NULL || fb->pixels == NULL) {
        return;
    }
    for (int32_t y = 0; y < fb->height; ++y) {
        uint8_t *row = fb->pixels + (size_t) y * (size_t) fb->stride * 4u;
        for (int32_t x = 0; x < fb->width; ++x) {
            row[x * 4 + 0] = 0;
            row[x * 4 + 1] = 0;
            row[x * 4 + 2] = 0;
            row[x * 4 + 3] = 0xFF;
        }
    }
}

void frame_lv32_to_rgba(uint32_t lv_color_full, uint8_t out_rgba[4]) {
    if (out_rgba == NULL) {
        return;
    }
    uint8_t blue = (uint8_t) (lv_color_full & 0xFFu);
    uint8_t green = (uint8_t) ((lv_color_full >> 8) & 0xFFu);
    uint8_t red = (uint8_t) ((lv_color_full >> 16) & 0xFFu);
    out_rgba[0] = red;
    out_rgba[1] = green;
    out_rgba[2] = blue;
    out_rgba[3] = 0xFFu;
}

int frame_blit_lv32(FrameBuffer *dst, const uint32_t *src, const FrameRect *area,
                    int32_t src_stride) {
    if (dst == NULL || dst->pixels == NULL || src == NULL || area == NULL) {
        return -1;
    }
    if (dst->width <= 0 || dst->height <= 0 || dst->stride < dst->width) {
        return -2;
    }
    int32_t w = area->x2 - area->x1 + 1;
    int32_t h = area->y2 - area->y1 + 1;
    if (w <= 0 || h <= 0 || w > FRAME_MAX_DIM || h > FRAME_MAX_DIM) {
        return -3;
    }
    if (src_stride == 0) {
        src_stride = w;
    }
    if (src_stride < w || src_stride > FRAME_MAX_DIM) {
        return -4;
    }
    int32_t x0 = area->x1 < 0 ? 0 : area->x1;
    int32_t y0 = area->y1 < 0 ? 0 : area->y1;
    int32_t x1 = area->x2 >= dst->width ? dst->width - 1 : area->x2;
    int32_t y1 = area->y2 >= dst->height ? dst->height - 1 : area->y2;
    if (x0 > x1 || y0 > y1) {
        return 0;
    }
    for (int32_t y = y0; y <= y1; ++y) {
        int32_t sy = y - area->y1;
        if (sy < 0 || sy >= h) {
            return -5;
        }
        const uint32_t *srow = src + (size_t) sy * (size_t) src_stride;
        uint8_t *drow = dst->pixels + (size_t) y * (size_t) dst->stride * 4u;
        for (int32_t x = x0; x <= x1; ++x) {
            int32_t sx = x - area->x1;
            if (sx < 0 || sx >= w) {
                return -6;
            }
            frame_lv32_to_rgba(srow[sx], drow + (size_t) x * 4u);
        }
    }
    return 0;
}

int frame_copy_to_window(const FrameBuffer *fb, int32_t buf_width, int32_t buf_height,
                         int32_t buf_stride, int32_t format, uint8_t *bits) {
    if (fb == NULL || fb->pixels == NULL || bits == NULL) {
        return -1;
    }
    if (format != FRAME_FORMAT_RGBA_8888 && format != FRAME_FORMAT_RGBX_8888) {
        return -2;
    }
    if (!frame_valid_dims(fb->width, fb->height) || buf_width != fb->width
            || buf_height != fb->height) {
        return -3;
    }
    if (buf_stride < buf_width || buf_stride > FRAME_MAX_DIM) {
        return -4;
    }
    if (fb->stride < fb->width) {
        return -5;
    }
    size_t total_needed = (size_t) buf_stride * 4u * (size_t) buf_height;
    if (total_needed / ((size_t) buf_stride * 4u) != (size_t) buf_height) {
        return -6;
    }
    for (int32_t y = 0; y < fb->height; ++y) {
        const uint8_t *srow = fb->pixels + (size_t) y * (size_t) fb->stride * 4u;
        uint8_t *drow = bits + (size_t) y * (size_t) buf_stride * 4u;
        for (int32_t x = 0; x < fb->width; ++x) {
            drow[x * 4 + 0] = srow[x * 4 + 0];
            drow[x * 4 + 1] = srow[x * 4 + 1];
            drow[x * 4 + 2] = srow[x * 4 + 2];
            drow[x * 4 + 3] = format == FRAME_FORMAT_RGBX_8888 ? 0xFF : srow[x * 4 + 3];
        }
    }
    return 0;
}
