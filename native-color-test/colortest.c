#include <android/input.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/window.h>
#include <stdint.h>
#include <stdlib.h>

#include "colour.h"
#include "fill.h"
#include "touch_state.h"

#define LOG_TAG "le1pro-colortest"
#define LOOPER_ID_INPUT 2

typedef struct AppState {
    ANativeActivity *activity;
    ANativeWindow *window;
    AInputQueue *input_queue;
    ColourState colour;
    TapState tap;
} AppState;

static void log_error(const char *what, int code) {
    __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "%s failed: %d", what, code);
}

static void draw_current(AppState *state, int tap_advanced) {
    if (state == NULL || state->window == NULL) {
        return;
    }
    uint8_t r = 0, g = 0, b = 0;
    colour_rgb(state->colour.index, &r, &g, &b);
    int32_t rc = ANativeWindow_setBuffersGeometry(state->window, 0, 0,
                                                  WINDOW_FORMAT_RGBA_8888);
    if (rc != 0) {
        log_error("setBuffersGeometry", rc);
        return;
    }
    ANativeWindow_Buffer buffer;
    rc = ANativeWindow_lock(state->window, &buffer, NULL);
    if (rc != 0) {
        log_error("lock", rc);
        return;
    }
    int fill_rc = fill_solid_rows(buffer.width, buffer.height, buffer.stride, buffer.format,
                                  r, g, b, (uint8_t *) buffer.bits);
    if (fill_rc != 0) {
        log_error("fill_solid_rows", fill_rc);
    }
    int32_t post_rc = ANativeWindow_unlockAndPost(state->window);
    if (post_rc != 0) {
        log_error("unlockAndPost", post_rc);
        return;
    }
    if (fill_rc == 0) {
        if (tap_advanced) {
            __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "tap transition=%s taps=%u",
                                colour_name(state->colour.index), state->colour.taps);
        }
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "posted colour=%s taps=%u",
                            colour_name(state->colour.index), state->colour.taps);
    }
}

static void handle_input_event(AppState *state, AInputEvent *event) {
    if (state == NULL || event == NULL) {
        return;
    }
    if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) {
        return;
    }
    int32_t source = AInputEvent_getSource(event);
    if ((source & AINPUT_SOURCE_TOUCHSCREEN) != AINPUT_SOURCE_TOUCHSCREEN) {
        return;
    }
    int32_t action = AMotionEvent_getAction(event);
    int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
    int pointer_count = (int) AMotionEvent_getPointerCount(event);
    int32_t pointer_id = pointer_count > 0 ? AMotionEvent_getPointerId(event, 0) : -1;
    int tap_event = TAP_OTHER;
    switch (masked) {
        case AMOTION_EVENT_ACTION_DOWN:
            tap_event = TAP_DOWN;
            break;
        case AMOTION_EVENT_ACTION_MOVE:
            tap_event = TAP_MOVE;
            break;
        case AMOTION_EVENT_ACTION_UP:
            tap_event = TAP_UP;
            break;
        case AMOTION_EVENT_ACTION_CANCEL:
            tap_event = TAP_CANCEL;
            break;
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_UP:
            tap_event = TAP_MULTITOUCH;
            break;
        default:
            tap_event = TAP_OTHER;
            break;
    }
    if (tap_state_handle(&state->tap, tap_event, pointer_count, pointer_id)) {
        colour_state_advance(&state->colour);
        draw_current(state, 1);
    }
}

static int input_callback(int fd, int events, void *data) {
    (void) fd;
    (void) events;
    AppState *state = (AppState *) data;
    if (state == NULL || state->input_queue == NULL) {
        return 1;
    }
    AInputQueue *queue = state->input_queue;
    AInputEvent *event = NULL;
    while (AInputQueue_getEvent(queue, &event) >= 0) {
        if (AInputQueue_preDispatchEvent(queue, event)) {
            continue;
        }
        handle_input_event(state, event);
        AInputQueue_finishEvent(queue, event, 1);
    }
    return 1;
}

static void on_input_queue_created(ANativeActivity *activity, AInputQueue *queue) {
    AppState *state = (AppState *) activity->instance;
    if (state == NULL) {
        return;
    }
    state->input_queue = queue;
    tap_state_init(&state->tap);
    ALooper *looper = ALooper_forThread();
    if (looper == NULL) {
        looper = ALooper_prepare(0);
    }
    if (looper != NULL) {
        AInputQueue_attachLooper(queue, looper, LOOPER_ID_INPUT, input_callback, state);
    } else {
        log_error("ALooper", -1);
    }
}

static void on_input_queue_destroyed(ANativeActivity *activity, AInputQueue *queue) {
    AppState *state = (AppState *) activity->instance;
    if (state == NULL) {
        return;
    }
    if (state->input_queue == queue && queue != NULL) {
        AInputQueue_detachLooper(queue);
    }
    state->input_queue = NULL;
    tap_state_init(&state->tap);
}

static void on_native_window_created(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        state->window = window;
        ANativeActivity_setWindowFlags(activity, AWINDOW_FLAG_FULLSCREEN, 0);
        draw_current(state, 0);
    }
}

static void on_native_window_resized(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        state->window = window;
        draw_current(state, 0);
    }
}

static void on_native_window_redraw_needed(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        state->window = window;
        draw_current(state, 0);
    }
}

static void on_native_window_destroyed(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL && state->window == window) {
        state->window = NULL;
    }
}

static void on_resume(ANativeActivity *activity) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL && state->window != NULL) {
        draw_current(state, 0);
    }
}

static void on_destroy(ANativeActivity *activity) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        if (state->input_queue != NULL) {
            AInputQueue_detachLooper(state->input_queue);
            state->input_queue = NULL;
        }
        free(state);
        activity->instance = NULL;
    }
}

void ANativeActivity_onCreate(ANativeActivity *activity, void *savedState, size_t savedStateSize) {
    (void) savedState;
    (void) savedStateSize;
    AppState *state = (AppState *) calloc(1, sizeof(AppState));
    if (state == NULL) {
        __android_log_print(ANDROID_LOG_FATAL, LOG_TAG, "state allocation failed");
        return;
    }
    state->activity = activity;
    colour_state_init(&state->colour);
    tap_state_init(&state->tap);
    activity->instance = state;
    activity->callbacks->onResume = on_resume;
    activity->callbacks->onDestroy = on_destroy;
    activity->callbacks->onNativeWindowCreated = on_native_window_created;
    activity->callbacks->onNativeWindowResized = on_native_window_resized;
    activity->callbacks->onNativeWindowRedrawNeeded = on_native_window_redraw_needed;
    activity->callbacks->onNativeWindowDestroyed = on_native_window_destroyed;
    activity->callbacks->onInputQueueCreated = on_input_queue_created;
    activity->callbacks->onInputQueueDestroyed = on_input_queue_destroyed;
}
