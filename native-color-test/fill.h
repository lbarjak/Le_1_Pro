#ifndef LE1PRO_FILL_H
#define LE1PRO_FILL_H

#include <stdint.h>

/* Pixel formats accepted by the fill helper (match Android's RGBA/RGBX 32-bit formats). */
#define FILL_FORMAT_RGBA_8888 1
#define FILL_FORMAT_RGBX_8888 2

#define FILL_MAX_DIM 8192
#define FILL_MAX_STRIDE 16384

/* Fill width x height pixels with an opaque RGB colour (memory bytes r,g,b,0xFF in the
 * RGBA_8888/RGBX_8888 byte layout). Only the visible width bytes of each row are touched;
 * stride padding is left untouched. Returns 0 on success or a negative error code:
 *   -1 invalid dimensions, -2 invalid stride, -3 unsupported format,
 *   -4 null buffer, -5 size overflow.
 */
int fill_solid_rows(int32_t width, int32_t height, int32_t stride, int32_t format,
                    uint8_t r, uint8_t g, uint8_t b, uint8_t *bits);

/* Backwards-compatible green helper from v1. */
int fill_green_rows(int32_t width, int32_t height, int32_t stride, int32_t format,
                    uint8_t *bits);

#endif
