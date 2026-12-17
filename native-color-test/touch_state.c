#include "touch_state.h"

#include <stddef.h>

void tap_state_init(TapState *state) {
    if (state != NULL) {
        state->active = 0;
        state->pointer_id = -1;
    }
}

static void reset_gesture(TapState *state) {
    state->active = 0;
    state->pointer_id = -1;
}

int tap_state_handle(TapState *state, int event, int pointer_count, int32_t pointer_id) {
    if (state == NULL) {
        return 0;
    }
    if (event == TAP_MULTITOUCH || pointer_count > 1) {
        reset_gesture(state);
        return 0;
    }
    if (event == TAP_OTHER) {
        return 0;
    }
    if (event == TAP_CANCEL) {
        reset_gesture(state);
        return 0;
    }
    if (event == TAP_DOWN) {
        if (pointer_count == 1) {
            state->active = 1;
            state->pointer_id = pointer_id;
        } else {
            reset_gesture(state);
        }
        return 0;
    }
    if (event == TAP_MOVE) {
        if (state->active && (pointer_count != 1 || pointer_id != state->pointer_id)) {
            reset_gesture(state);
        }
        return 0;
    }
    if (event == TAP_UP) {
        int advance = state->active && pointer_count == 1 && pointer_id == state->pointer_id;
        reset_gesture(state);
        return advance;
    }
    return 0;
}
