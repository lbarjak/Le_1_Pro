#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/window.h>
#include <stdlib.h>

#include "fill.h"

#define LOG_TAG "le1pro-colortest"

typedef struct AppState {
    ANativeActivity *activity;
    ANativeWindow *window;
} AppState;

static void log_error(const char *what, int code) {
    __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "%s failed: %d", what, code);
}

static void draw_green(ANativeWindow *window) {
    if (window == NULL) {
        return;
    }
    int32_t rc = ANativeWindow_setBuffersGeometry(window, 0, 0, WINDOW_FORMAT_RGBA_8888);
    if (rc != 0) {
        log_error("setBuffersGeometry", rc);
        return;
    }
    ANativeWindow_Buffer buffer;
    rc = ANativeWindow_lock(window, &buffer, NULL);
    if (rc != 0) {
        log_error("lock", rc);
        return;
    }
    int fill_rc = fill_green_rows(buffer.width, buffer.height, buffer.stride, buffer.format,
                                  (uint8_t *) buffer.bits);
    if (fill_rc != 0) {
        log_error("fill_green_rows", fill_rc);
    }
    int32_t post_rc = ANativeWindow_unlockAndPost(window);
    if (post_rc != 0) {
        log_error("unlockAndPost", post_rc);
    }
}

static void on_native_window_created(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        state->window = window;
        ANativeActivity_setWindowFlags(activity, AWINDOW_FLAG_FULLSCREEN, 0);
        draw_green(window);
    }
}

static void on_native_window_resized(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        state->window = window;
        draw_green(window);
    }
}

static void on_native_window_redraw_needed(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        state->window = window;
        draw_green(window);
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
        draw_green(state->window);
    }
}

static void on_destroy(ANativeActivity *activity) {
    free(activity->instance);
    activity->instance = NULL;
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
    activity->instance = state;
    activity->callbacks->onResume = on_resume;
    activity->callbacks->onDestroy = on_destroy;
    activity->callbacks->onNativeWindowCreated = on_native_window_created;
    activity->callbacks->onNativeWindowResized = on_native_window_resized;
    activity->callbacks->onNativeWindowRedrawNeeded = on_native_window_redraw_needed;
    activity->callbacks->onNativeWindowDestroyed = on_native_window_destroyed;
}
