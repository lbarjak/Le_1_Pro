#ifndef LE1PRO_TOUCH_STATE_H
#define LE1PRO_TOUCH_STATE_H

#include <stdint.h>

typedef enum TapEvent {
    TAP_DOWN = 0,
    TAP_MOVE = 1,
    TAP_UP = 2,
    TAP_CANCEL = 3,
    TAP_MULTITOUCH = 4,
    TAP_OTHER = 5
} TapEvent;

typedef struct TapState {
    int active;
    int32_t pointer_id;
} TapState;

void tap_state_init(TapState *state);
/* Feed a normalized single-event classification. Returns 1 only on a validated
 * single-finger release (ADVANCE), otherwise 0. Multi-touch, cancel, pointer
 * up/down, moves and unrelated events never advance and invalidate a gesture. */
int tap_state_handle(TapState *state, int event, int pointer_count, int32_t pointer_id);

#endif
