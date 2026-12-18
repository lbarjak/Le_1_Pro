#ifndef LE1PRO_FRAME_H
#define LE1PRO_FRAME_H

#include <stddef.h>
#include <stdint.h>

#define FRAME_FORMAT_RGBA_8888 1
#define FRAME_FORMAT_RGBX_8888 2
#define FRAME_MAX_DIM 4096

/* Retained full-screen RGBA8888 image (memory bytes R,G,B,A per pixel). */
typedef struct FrameBuffer {
    uint8_t *pixels;
    int32_t width;
    int32_t height;
    int32_t stride; /* pixels per row; >= width; may include right padding */
} FrameBuffer;

/* Geometry of an LVGL partial flush: inclusive area coordinates and source stride. */
typedef struct FrameRect {
    int32_t x1;
    int32_t y1;
    int32_t x2;
    int32_t y2;
} FrameRect;

int frame_init(FrameBuffer *fb, int32_t width, int32_t height, int32_t stride);
void frame_free(FrameBuffer *fb);
void frame_clear(FrameBuffer *fb);

/* Convert one LVGL v8 32-bit color value to RGBA8888 bytes.
 * Pinned LVGL v8.3.11 lv_color32_t layout (struct fields in memory order on little-endian):
 *   byte0 blue, byte1 green, byte2 red, byte3 alpha  -> full = a<<24 | r<<16 | g<<8 | b.
 * Output is explicit [red, green, blue, 255]. */
void frame_lv32_to_rgba(uint32_t lv_color_full, uint8_t out_rgba[4]);

/* Copy a clipped LVGL partial buffer (color_p) into the retained full image. Source is
 * contiguous pixels for the area (width = x2-x1+1, height = y2-y1+1), stride 0 means
 * contiguous; otherwise source row stride in pixels. Only visible pixels inside the
 * retained image are written; out-of-range/clip is safe. Returns 0 or negative error. */
int frame_blit_lv32(FrameBuffer *dst, const uint32_t *src, const FrameRect *area,
                    int32_t src_stride);

/* Copy the complete retained image to a locked Android window buffer. Only width*height
 * visible pixels are written; destination stride padding bytes are left untouched.
 * Supports RGBA_8888/RGBX_8888. Returns 0 or negative error. */
int frame_copy_to_window(const FrameBuffer *fb, int32_t buf_width, int32_t buf_height,
                         int32_t buf_stride, int32_t format, uint8_t *bits);

#endif
