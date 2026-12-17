#ifndef LE1PRO_FILL_H
#define LE1PRO_FILL_H

#include <stdint.h>

/* Pixel formats accepted by the fill helper (match Android's RGBA/RGBX 32-bit formats). */
#define FILL_FORMAT_RGBA_8888 1
#define FILL_FORMAT_RGBX_8888 2

#define FILL_MAX_DIM 8192
#define FILL_MAX_STRIDE 16384

/* Fill width x height pixels of a stride-padded 32-bit buffer with solid green
 * (memory bytes 0x00, 0xFF, 0x00, 0xFF produce green for either RGBA or RGBX byte order).
 * Only the visible width bytes of each row are touched; stride padding is left untouched.
 * Returns 0 on success or a negative error code:
 *   -1 invalid dimensions, -2 invalid stride, -3 unsupported format,
 *   -4 null buffer, -5 size overflow.
 */
int fill_green_rows(int32_t width, int32_t height, int32_t stride, int32_t format,
                    uint8_t *bits);

#endif
