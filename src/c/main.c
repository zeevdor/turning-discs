#include <pebble.h>
#include "graphics_engine.h"

// --- STATIC VARIABLES ---
static Window *s_main_window;
static Layer *s_canvas_layer;

// --- CORE LOGIC & ENGINES ---
static void request_redraw(void) {
    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
    request_redraw();
}

// The detailed view (seconds arc, digital time, steps, battery) is shown while
// the backlight is on. Watchfaces receive no button or touch events.
static void set_detailed_view(bool active) {
    graphics_set_seconds_mode(active);
    tick_timer_service_subscribe(active ? SECOND_UNIT : MINUTE_UNIT, tick_handler);
    request_redraw();
}

static void backlight_handler(bool on) {
    set_detailed_view(on);
}

// --- WINDOW MANAGEMENT ---
static void main_window_load(Window *window) {
    // Loads the custom font
    graphics_engine_init();

    Layer *window_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(window_layer);

    s_canvas_layer = layer_create(bounds);
    if (!s_canvas_layer) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Could not create the canvas layer");
        return;
    }
    layer_set_update_proc(s_canvas_layer, canvas_update_proc);
    layer_add_child(window_layer, s_canvas_layer);
}

static void main_window_unload(Window *window) {
    if (s_canvas_layer) {
        layer_destroy(s_canvas_layer);
        s_canvas_layer = NULL;
    }
    graphics_engine_deinit();
}

// Resync after a notification or menu closes, in case the light changed meanwhile
static void app_focus_changed(bool in_focus) {
    if (in_focus) {
        set_detailed_view(light_is_on());
    }
}

// --- APP LIFECYCLE ---
static bool init(void) {
    s_main_window = window_create();
    if (!s_main_window) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Could not create the window");
        return false;
    }
    window_set_background_color(s_main_window, GColorBlack);
    window_set_window_handlers(s_main_window, (WindowHandlers) {
        .load = main_window_load,
        .unload = main_window_unload
    });

    window_stack_push(s_main_window, true);

    // Also covers launching with the light already on
    set_detailed_view(light_is_on());
    backlight_service_subscribe(backlight_handler);

    // Subscribe to notification dismissals
    app_focus_service_subscribe_handlers((AppFocusHandlers){
        .did_focus = app_focus_changed
    });
    return true;
}

static void deinit(void) {
    tick_timer_service_unsubscribe();
    backlight_service_unsubscribe();
    app_focus_service_unsubscribe();
    window_destroy(s_main_window);
}

int main(void) {
    if (init()) {
        app_event_loop();
        deinit();
    }
}
