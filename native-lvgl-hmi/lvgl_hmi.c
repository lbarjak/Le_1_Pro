#include <android/input.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/window.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>

#include "lvgl.h"
#include "frame.h"
#include "hmi_model.h"

#define LOG_TAG "le1pro-lvglhmi"
#define LOOPER_ID_INPUT 2
#define LOOPER_ID_TIMER 3
#define DRAW_BUF_PIXELS (64 * 64)
#define TIMER_PERIOD_MS 30
#define HMI_MARGIN 8

typedef struct AppState {
    ANativeActivity *activity;
    ANativeWindow *window;
    AInputQueue *input_queue;
    int32_t width;
    int32_t height;
    FrameBuffer frame;
    HmiModel model;
    lv_disp_draw_buf_t draw_buf;
    lv_disp_drv_t disp_drv;
    lv_disp_t *disp;
    lv_obj_t *controls[HMI_CONTROL_COUNT];
    lv_color_t draw_mem[DRAW_BUF_PIXELS];
    int lv_ready;
    int timer_fd;
    int timer_registered;
    uint64_t last_tick_ms;
    int touch_pointer_active;
    int32_t touch_pointer_id;
} AppState;

static void log_error(const char *what, int code) {
    __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, "%s failed: %d", what, code);
}

static uint64_t monotonic_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return (uint64_t) ts.tv_sec * 1000ull + (uint64_t) ts.tv_nsec / 1000000ull;
}

static lv_color_t control_bg(int idx) {
    switch (idx) {
        case HMI_RED:
            return lv_color_make(220, 32, 32);
        case HMI_YELLOW:
            return lv_color_make(230, 200, 32);
        case HMI_GREEN:
            return lv_color_make(32, 190, 64);
        default:
            return lv_color_make(40, 40, 40);
    }
}

static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    AppState *state = (AppState *) drv->user_data;
    if (state != NULL && state->frame.pixels != NULL && area != NULL && color_p != NULL) {
        FrameRect rect = {area->x1, area->y1, area->x2, area->y2};
        int rc = frame_blit_lv32(&state->frame, (const uint32_t *) color_p, &rect, 0);
        if (rc != 0) {
            log_error("frame_blit_lv32", rc);
        }
    }
    lv_disp_flush_ready(drv);
}

static void lvgl_monitor_cb(lv_disp_drv_t *drv, uint32_t time, uint32_t px) {
    (void) time;
    (void) px;
    AppState *state = (AppState *) drv->user_data;
    if (state == NULL || state->window == NULL || state->frame.pixels == NULL) {
        return;
    }
    ANativeWindow *window = state->window;
    int32_t rc = ANativeWindow_setBuffersGeometry(window, state->frame.width,
                                                  state->frame.height, WINDOW_FORMAT_RGBA_8888);
    if (rc != 0) {
        log_error("setBuffersGeometry", rc);
        return;
    }
    ANativeWindow_Buffer buffer;
    memset(&buffer, 0, sizeof(buffer));
    rc = ANativeWindow_lock(window, &buffer, NULL);
    if (rc != 0) {
        log_error("lock", rc);
        return;
    }
    int format = buffer.format == WINDOW_FORMAT_RGBX_8888 ? FRAME_FORMAT_RGBX_8888
                                                          : FRAME_FORMAT_RGBA_8888;
    int copy_rc = frame_copy_to_window(&state->frame, buffer.width, buffer.height,
                                       buffer.stride, format, (uint8_t *) buffer.bits);
    if (copy_rc != 0) {
        log_error("frame_copy_to_window", copy_rc);
    }
    int32_t post_rc = ANativeWindow_unlockAndPost(window);
    if (post_rc != 0) {
        log_error("unlockAndPost", post_rc);
    }
}

static void update_controls(AppState *state) {
    if (state == NULL || !state->lv_ready) {
        return;
    }
    for (int i = 0; i < HMI_CONTROL_COUNT; ++i) {
        lv_obj_t *btn = state->controls[i];
        if (btn == NULL) {
            continue;
        }
        int selected = state->model.selected == i;
        lv_obj_set_style_border_width(btn, selected ? 6 : 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(btn, selected ? lv_color_white() : lv_color_make(25, 25, 25),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_opa(btn, selected ? LV_OPA_COVER : LV_OPA_80,
                             LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    lv_obj_invalidate(lv_scr_act());
}

static void layout_controls(AppState *state) {
    if (state == NULL || !state->lv_ready || state->width <= HMI_MARGIN * 2
            || state->height <= HMI_MARGIN * 4) {
        return;
    }
    int32_t usable_h = state->height - HMI_MARGIN * 2 - HMI_MARGIN * 2;
    int32_t each = usable_h / HMI_CONTROL_COUNT;
    if (each <= 0) {
        return;
    }
    int32_t w = state->width - HMI_MARGIN * 2;
    for (int i = 0; i < HMI_CONTROL_COUNT; ++i) {
        lv_obj_t *btn = state->controls[i];
        if (btn == NULL) {
            continue;
        }
        int32_t y = HMI_MARGIN + i * (each + HMI_MARGIN);
        lv_obj_set_pos(btn, HMI_MARGIN, y);
        lv_obj_set_size(btn, w, each);
    }
    update_controls(state);
}

static void create_ui(AppState *state) {
    if (state == NULL) {
        return;
    }
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_make(12, 12, 16), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    static const char *const names[HMI_CONTROL_COUNT] = {"RED", "YELLOW", "GREEN"};
    for (int i = 0; i < HMI_CONTROL_COUNT; ++i) {
        lv_obj_t *btn = lv_btn_create(scr);
        state->controls[i] = btn;
        lv_obj_set_style_bg_color(btn, control_bg(i), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_radius(btn, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(btn, lv_color_make(25, 25, 25),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, names[i]);
        lv_obj_set_style_text_color(label, lv_color_make(250, 250, 250),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_center(label);
    }
}

static void setup_lvgl(AppState *state, int32_t width, int32_t height) {
    if (state == NULL || width <= 0 || height <= 0 || width > FRAME_MAX_DIM || height > FRAME_MAX_DIM) {
        return;
    }
    if (state->width == width && state->height == height && state->lv_ready) {
        return;
    }
    if (state->frame.pixels == NULL || state->width != width || state->height != height) {
        if (state->frame.pixels != NULL) {
            frame_free(&state->frame);
        }
        int rc = frame_init(&state->frame, width, height, width);
        if (rc != 0) {
            log_error("frame_init", rc);
            return;
        }
    }
    hmi_model_resize(&state->model, width, height);
    state->width = width;
    state->height = height;
    if (!state->lv_ready) {
        lv_init();
        lv_disp_draw_buf_init(&state->draw_buf, state->draw_mem, NULL, DRAW_BUF_PIXELS);
        lv_disp_drv_init(&state->disp_drv);
        state->disp_drv.hor_res = (lv_coord_t) width;
        state->disp_drv.ver_res = (lv_coord_t) height;
        state->disp_drv.flush_cb = lvgl_flush_cb;
        state->disp_drv.monitor_cb = lvgl_monitor_cb;
        state->disp_drv.draw_buf = &state->draw_buf;
        state->disp_drv.user_data = state;
        state->disp_drv.full_refresh = 0;
        state->disp = lv_disp_drv_register(&state->disp_drv);
        if (state->disp == NULL) {
            log_error("lv_disp_drv_register", -1);
            return;
        }
        state->lv_ready = 1;
        create_ui(state);
    } else if (state->disp != NULL) {
        state->disp->driver->hor_res = (lv_coord_t) width;
        state->disp->driver->ver_res = (lv_coord_t) height;
    }
    layout_controls(state);
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(state->disp);
}

static int timer_callback(int fd, int events, void *data) {
    (void) events;
    AppState *state = (AppState *) data;
    if (state == NULL || fd != state->timer_fd) {
        return 1;
    }
    uint64_t expirations = 0;
    while (read(fd, &expirations, sizeof(expirations)) == (ssize_t) sizeof(expirations)) {
        if (expirations == 0) {
            break;
        }
    }
    if (!state->lv_ready || state->disp == NULL) {
        return 1;
    }
    uint64_t now = monotonic_ms();
    uint64_t delta = state->last_tick_ms == 0 ? TIMER_PERIOD_MS : now - state->last_tick_ms;
    state->last_tick_ms = now;
    if (delta > 1000) {
        delta = 1000;
    }
    if (delta > 0) {
        lv_tick_inc((uint32_t) delta);
    }
    /* One bounded LVGL timer pass; final flush invokes monitor_cb and posts one full frame. */
    (void) lv_timer_handler();
    return 1;
}

static void ensure_timer(AppState *state) {
    if (state == NULL || state->timer_registered) {
        return;
    }
    if (state->timer_fd < 0) {
        state->timer_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
        if (state->timer_fd < 0) {
            log_error("timerfd_create", errno);
            return;
        }
    }
    struct itimerspec its;
    memset(&its, 0, sizeof(its));
    its.it_interval.tv_sec = 0;
    its.it_interval.tv_nsec = (long) TIMER_PERIOD_MS * 1000000L;
    its.it_value.tv_sec = 0;
    its.it_value.tv_nsec = (long) TIMER_PERIOD_MS * 1000000L;
    if (timerfd_settime(state->timer_fd, 0, &its, NULL) != 0) {
        log_error("timerfd_settime", errno);
        return;
    }
    ALooper *looper = ALooper_forThread();
    if (looper == NULL) {
        looper = ALooper_prepare(0);
    }
    if (looper == NULL) {
        log_error("ALooper_prepare", -1);
        return;
    }
    if (ALooper_addFd(looper, state->timer_fd, LOOPER_ID_TIMER, ALOOPER_EVENT_INPUT,
                      timer_callback, state) != 1) {
        log_error("ALooper_addFd", -1);
        return;
    }
    state->timer_registered = 1;
    state->last_tick_ms = monotonic_ms();
}

static void stop_timer(AppState *state) {
    if (state == NULL || !state->timer_registered || state->timer_fd < 0) {
        return;
    }
    ALooper *looper = ALooper_forThread();
    if (looper != NULL) {
        ALooper_removeFd(looper, state->timer_fd);
    }
    state->timer_registered = 0;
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
    int32_t x = pointer_count > 0 ? (int32_t) AMotionEvent_getX(event, 0) : 0;
    int32_t y = pointer_count > 0 ? (int32_t) AMotionEvent_getY(event, 0) : 0;
    int changed = -1;
    switch (masked) {
        case AMOTION_EVENT_ACTION_DOWN:
            if (pointer_count == 1) {
                changed = hmi_model_touch_down(&state->model, pointer_id, x, y);
            } else {
                hmi_model_cancel_touch(&state->model);
            }
            break;
        case AMOTION_EVENT_ACTION_MOVE:
            if (pointer_count != 1) {
                changed = hmi_model_touch_cancel(&state->model, pointer_id);
            } else {
                changed = hmi_model_touch_move(&state->model, pointer_id, x, y);
            }
            break;
        case AMOTION_EVENT_ACTION_UP:
            if (pointer_count == 1) {
                changed = hmi_model_touch_up(&state->model, pointer_id, x, y);
            } else {
                changed = hmi_model_touch_cancel(&state->model, pointer_id);
            }
            break;
        case AMOTION_EVENT_ACTION_CANCEL:
            changed = hmi_model_touch_cancel(&state->model, -1);
            break;
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_UP:
            changed = hmi_model_touch_cancel(&state->model, -1);
            break;
        default:
            break;
    }
    if (changed >= 0) {
        update_controls(state);
        if (state->disp != NULL) {
            lv_refr_now(state->disp);
        }
        __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "selected=%d", state->model.selected);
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
    hmi_model_cancel_touch(&state->model);
    ALooper *looper = ALooper_forThread();
    if (looper == NULL) {
        looper = ALooper_prepare(0);
    }
    if (looper != NULL) {
        AInputQueue_attachLooper(queue, looper, LOOPER_ID_INPUT, input_callback, state);
    } else {
        log_error("ALooper", -1);
    }
    ensure_timer(state);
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
    hmi_model_cancel_touch(&state->model);
}

static void on_native_window_created(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state == NULL || window == NULL) {
        return;
    }
    state->window = window;
    ANativeActivity_setWindowFlags(activity, AWINDOW_FLAG_FULLSCREEN, 0);
    int32_t w = ANativeWindow_getWidth(window);
    int32_t h = ANativeWindow_getHeight(window);
    setup_lvgl(state, w, h);
    if (state->disp != NULL) {
        lv_refr_now(state->disp);
    }
    ensure_timer(state);
}

static void on_native_window_resized(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state == NULL || window == NULL) {
        return;
    }
    state->window = window;
    int32_t w = ANativeWindow_getWidth(window);
    int32_t h = ANativeWindow_getHeight(window);
    setup_lvgl(state, w, h);
}

static void on_native_window_redraw_needed(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state == NULL || window == NULL || state->disp == NULL) {
        return;
    }
    state->window = window;
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(state->disp);
}

static void on_native_window_destroyed(ANativeActivity *activity, ANativeWindow *window) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL && state->window == window) {
        state->window = NULL;
    }
}

static void on_pause(ANativeActivity *activity) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL) {
        stop_timer(state);
        hmi_model_cancel_touch(&state->model);
        if (state->input_queue != NULL) {
            AInputQueue_detachLooper(state->input_queue);
            state->input_queue = NULL;
        }
    }
}

static void on_resume(ANativeActivity *activity) {
    AppState *state = (AppState *) activity->instance;
    if (state != NULL && state->window != NULL && state->disp != NULL) {
        ensure_timer(state);
        lv_obj_invalidate(lv_scr_act());
        lv_refr_now(state->disp);
    }
}

static void on_destroy(ANativeActivity *activity) {
    AppState *state = (AppState *) activity->instance;
    if (state == NULL) {
        return;
    }
    stop_timer(state);
    if (state->timer_fd >= 0) {
        close(state->timer_fd);
        state->timer_fd = -1;
    }
    if (state->input_queue != NULL) {
        AInputQueue_detachLooper(state->input_queue);
        state->input_queue = NULL;
    }
    state->window = NULL;
    frame_free(&state->frame);
    state->disp = NULL;
    state->lv_ready = 0;
    free(state);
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
    state->timer_fd = -1;
    state->touch_pointer_id = -1;
    hmi_model_init(&state->model, 0, 0);
    activity->instance = state;
    activity->callbacks->onPause = on_pause;
    activity->callbacks->onResume = on_resume;
    activity->callbacks->onDestroy = on_destroy;
    activity->callbacks->onNativeWindowCreated = on_native_window_created;
    activity->callbacks->onNativeWindowResized = on_native_window_resized;
    activity->callbacks->onNativeWindowRedrawNeeded = on_native_window_redraw_needed;
    activity->callbacks->onNativeWindowDestroyed = on_native_window_destroyed;
    activity->callbacks->onInputQueueCreated = on_input_queue_created;
    activity->callbacks->onInputQueueDestroyed = on_input_queue_destroyed;
}
