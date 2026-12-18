#include "hmi_model.h"

#include <stddef.h>

#define HMI_EDGE 8

static const char *const CONTROL_NAMES[HMI_CONTROL_COUNT] = {"RED", "YELLOW", "GREEN"};

void hmi_model_init(HmiModel *m, int32_t width, int32_t height) {
    if (m == NULL) {
        return;
    }
    m->width = width > 0 ? width : 0;
    m->height = height > 0 ? height : 0;
    m->selected = HMI_SELECTION_NONE;
    m->active_control = HMI_SELECTION_NONE;
    m->pointer_id = -1;
    m->touch_active = 0;
}

void hmi_model_resize(HmiModel *m, int32_t width, int32_t height) {
    if (m == NULL) {
        return;
    }
    m->width = width > 0 ? width : 0;
    m->height = height > 0 ? height : 0;
    hmi_model_cancel_touch(m);
}

void hmi_model_clear_selection(HmiModel *m) {
    if (m != NULL) {
        m->selected = HMI_SELECTION_NONE;
    }
}

void hmi_model_cancel_touch(HmiModel *m) {
    if (m != NULL) {
        m->active_control = HMI_SELECTION_NONE;
        m->pointer_id = -1;
        m->touch_active = 0;
    }
}

int hmi_model_hit(const HmiModel *m, int32_t x, int32_t y) {
    if (m == NULL || m->width <= HMI_EDGE * 2 || m->height <= HMI_EDGE * 4) {
        return HMI_SELECTION_NONE;
    }
    if (x < HMI_EDGE || x >= m->width - HMI_EDGE || y < HMI_EDGE || y >= m->height - HMI_EDGE) {
        return HMI_SELECTION_NONE;
    }
    int32_t usable_h = m->height - HMI_EDGE * 2 - HMI_EDGE * 2;
    if (usable_h < HMI_CONTROL_COUNT) {
        return HMI_SELECTION_NONE;
    }
    int32_t each = usable_h / HMI_CONTROL_COUNT;
    if (each <= 0) {
        return HMI_SELECTION_NONE;
    }
    for (int i = 0; i < HMI_CONTROL_COUNT; ++i) {
        int32_t top = HMI_EDGE + i * (each + HMI_EDGE);
        int32_t bottom = top + each;
        if (y >= top && y < bottom) {
            return i;
        }
    }
    return HMI_SELECTION_NONE;
}

int hmi_model_touch_down(HmiModel *m, int32_t pointer_id, int32_t x, int32_t y) {
    if (m == NULL) {
        return -1;
    }
    if (m->touch_active) {
        /* second finger invalidates the gesture and clears selection intent */
        hmi_model_cancel_touch(m);
        return -1;
    }
    m->touch_active = 1;
    m->pointer_id = pointer_id;
    m->active_control = hmi_model_hit(m, x, y);
    return -1;
}

int hmi_model_touch_move(HmiModel *m, int32_t pointer_id, int32_t x, int32_t y) {
    if (m == NULL || !m->touch_active) {
        return -1;
    }
    if (pointer_id != m->pointer_id) {
        hmi_model_cancel_touch(m);
        return -1;
    }
    if (m->active_control != hmi_model_hit(m, x, y)) {
        m->active_control = HMI_SELECTION_NONE;
    }
    return -1;
}

int hmi_model_touch_up(HmiModel *m, int32_t pointer_id, int32_t x, int32_t y) {
    if (m == NULL || !m->touch_active) {
        return -1;
    }
    int was_pointer = m->pointer_id;
    int down_control = m->active_control;
    hmi_model_cancel_touch(m);
    if (pointer_id != was_pointer) {
        return -1;
    }
    int up_control = hmi_model_hit(m, x, y);
    if (down_control == HMI_SELECTION_NONE || up_control != down_control) {
        return -1;
    }
    if (m->selected != up_control) {
        m->selected = up_control;
        return up_control;
    }
    return -1;
}

int hmi_model_touch_cancel(HmiModel *m, int32_t pointer_id) {
    if (m == NULL) {
        return -1;
    }
    if (pointer_id == -1 || pointer_id == m->pointer_id) {
        hmi_model_cancel_touch(m);
    }
    return -1;
}

const char *hmi_control_name(int index) {
    if (index < 0 || index >= HMI_CONTROL_COUNT) {
        return "?";
    }
    return CONTROL_NAMES[index];
}
