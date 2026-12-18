#ifndef LE1PRO_HMI_MODEL_H
#define LE1PRO_HMI_MODEL_H

#include <stdint.h>

#define HMI_CONTROL_COUNT 3
#define HMI_RED 0
#define HMI_YELLOW 1
#define HMI_GREEN 2
#define HMI_SELECTION_NONE (-1)

typedef struct HmiModel {
    int32_t width;
    int32_t height;
    int selected;       /* HMI_SELECTION_NONE or 0..2 */
    int active_control; /* touch currently down inside this control, or NONE */
    int32_t pointer_id;
    int touch_active;
} HmiModel;

void hmi_model_init(HmiModel *m, int32_t width, int32_t height);
void hmi_model_resize(HmiModel *m, int32_t width, int32_t height);
int hmi_model_hit(const HmiModel *m, int32_t x, int32_t y);
void hmi_model_clear_selection(HmiModel *m);
void hmi_model_cancel_touch(HmiModel *m);
/* Returns the newly selected control (0..2) when a valid single-finger release inside
 * the same control changes selection, otherwise -1. Multi-touch/cancel/move-out never
 * select. Duplicate release events cannot double-select. */
int hmi_model_touch_down(HmiModel *m, int32_t pointer_id, int32_t x, int32_t y);
int hmi_model_touch_move(HmiModel *m, int32_t pointer_id, int32_t x, int32_t y);
int hmi_model_touch_up(HmiModel *m, int32_t pointer_id, int32_t x, int32_t y);
int hmi_model_touch_cancel(HmiModel *m, int32_t pointer_id);
const char *hmi_control_name(int index);

#endif
