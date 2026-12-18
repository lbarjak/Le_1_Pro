#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hmi_model.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(void) {
    HmiModel m;
    hmi_model_init(&m, 300, 600);
    CHECK(m.selected == HMI_SELECTION_NONE);
    CHECK(hmi_model_hit(&m, 5, 100) == HMI_SELECTION_NONE);
    CHECK(hmi_model_hit(&m, 295, 100) == HMI_SELECTION_NONE);
    CHECK(hmi_model_hit(&m, 150, 5) == HMI_SELECTION_NONE);
    /* usable height = 600-32=568, each=189; top0=8..196, top1=205..393, top2=402..590 */
    CHECK(hmi_model_hit(&m, 150, 8) == HMI_RED);
    CHECK(hmi_model_hit(&m, 150, 196) == HMI_RED);
    CHECK(hmi_model_hit(&m, 150, 197) == HMI_SELECTION_NONE); /* gap */
    CHECK(hmi_model_hit(&m, 150, 205) == HMI_YELLOW);
    CHECK(hmi_model_hit(&m, 150, 402) == HMI_GREEN);
    CHECK(hmi_model_hit(&m, 150, 590) == HMI_GREEN);
    CHECK(hmi_model_hit(&m, 150, 591) == HMI_SELECTION_NONE); /* bottom edge padding */

    /* valid single-finger tap selects once */
    CHECK(hmi_model_touch_down(&m, 0, 100, 250) == -1);
    CHECK(m.selected == HMI_SELECTION_NONE);
    CHECK(hmi_model_touch_up(&m, 0, 100, 250) == HMI_YELLOW);
    CHECK(m.selected == HMI_YELLOW);
    CHECK(hmi_model_touch_up(&m, 0, 100, 250) == -1); /* duplicate up no double activation */
    CHECK(m.selected == HMI_YELLOW);
    /* tapping selected again does not toggle/double-select */
    CHECK(hmi_model_touch_down(&m, 0, 100, 250) == -1);
    CHECK(hmi_model_touch_up(&m, 0, 100, 250) == -1);
    CHECK(m.selected == HMI_YELLOW);

    /* exclusive selection clears previous and selects new */
    CHECK(hmi_model_touch_down(&m, 1, 50, 50) == -1);
    CHECK(hmi_model_touch_up(&m, 1, 50, 50) == HMI_RED);
    CHECK(m.selected == HMI_RED);
    CHECK(hmi_model_touch_down(&m, 2, 50, 500) == -1);
    CHECK(hmi_model_touch_up(&m, 2, 50, 500) == HMI_GREEN);
    CHECK(m.selected == HMI_GREEN);

    /* move out of control cancels selection; cancel event cancels; pointer mismatch cancels */
    CHECK(hmi_model_touch_down(&m, 3, 100, 50) == -1);
    CHECK(hmi_model_touch_move(&m, 3, 100, 250) == -1);
    CHECK(hmi_model_touch_up(&m, 3, 100, 250) == -1);
    CHECK(m.selected == HMI_GREEN);
    CHECK(hmi_model_touch_down(&m, 4, 100, 50) == -1);
    CHECK(hmi_model_touch_cancel(&m, 4) == -1);
    CHECK(hmi_model_touch_up(&m, 4, 100, 50) == -1);
    CHECK(m.selected == HMI_GREEN);
    CHECK(hmi_model_touch_down(&m, 5, 100, 50) == -1);
    CHECK(hmi_model_touch_up(&m, 6, 100, 50) == -1);
    CHECK(m.selected == HMI_GREEN);

    /* multi-touch during a gesture invalidates it */
    CHECK(hmi_model_touch_down(&m, 7, 100, 50) == -1);
    CHECK(hmi_model_touch_down(&m, 8, 100, 50) == -1);
    CHECK(hmi_model_touch_up(&m, 7, 100, 50) == -1);
    CHECK(m.selected == HMI_GREEN);

    /* tap in gap/outside does not change; explicit clear works */
    CHECK(hmi_model_touch_down(&m, 9, 150, 198) == -1);
    CHECK(hmi_model_touch_up(&m, 9, 150, 198) == -1);
    CHECK(m.selected == HMI_GREEN);
    hmi_model_clear_selection(&m);
    CHECK(m.selected == HMI_SELECTION_NONE);
    /* resize cancels active gesture and keeps selection clear */
    hmi_model_resize(&m, 480, 800);
    CHECK(m.selected == HMI_SELECTION_NONE);
    CHECK(hmi_model_hit(&m, 100, 10) == HMI_RED);
    CHECK(hmi_model_hit(&m, 100, 700) == HMI_GREEN);
    CHECK(strcmp(hmi_control_name(HMI_RED), "RED") == 0);
    CHECK(strcmp(hmi_control_name(HMI_GREEN), "GREEN") == 0);
    CHECK(strcmp(hmi_control_name(-1), "?") == 0);

    if (failures != 0) {
        fprintf(stderr, "%d failures\n", failures);
        return 1;
    }
    printf("hmi_model tests OK\n");
    return 0;
}
