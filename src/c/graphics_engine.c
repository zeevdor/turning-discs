#include "graphics_engine.h"
#include "geometry_math.h"

#define ORBIT_RADIUS 56
#define COMP_ORBIT_RADIUS 79    // Date Disk
#define HOUR_DIAL_RADIUS 58
#define HOUR_NUMBER_RADIUS 38
#define COMP_DIAL_RADIUS 34
#define INFO_ORBIT_RADIUS 79    // Info Disk distance from center
#define INFO_DIAL_RADIUS 34    // Info Disk size

// Local state for the graphics engine
static bool s_engine_show_seconds = false;
static GFont s_custom_font_16;

// Load Quicksand font into memory
void graphics_engine_init(void) {
    s_custom_font_16 = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_QUICKSAND_16));
}

void graphics_engine_deinit(void) {
    if (s_custom_font_16) {
        fonts_unload_custom_font(s_custom_font_16);
        s_custom_font_16 = NULL;
    }
}

void graphics_set_seconds_mode(bool active) {
    s_engine_show_seconds = active;
}

void canvas_update_proc(Layer *layer, GContext *ctx) {
    // --- 0. GRAB TIME AND SCREEN CENTER ---
    GRect bounds = layer_get_bounds(layer);
    GPoint center = grect_center_point(&bounds); // Automatically (130, 130)

    time_t temp = time(NULL);
    struct tm *tick_time = localtime(&temp);

    graphics_context_set_antialiased(ctx, true);

    // --- 1. CLEAR BACKGROUND ---
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);

    // --- 2. RENDER THE SECONDS ARC (Ghost Sweep) ---
    if (s_engine_show_seconds && tick_time->tm_sec > 0) {
        int arc_radius = 124;
        int arc_thickness = 6;

        GRect arc_rect = GRect(
            center.x - arc_radius,
            center.y - arc_radius,
            arc_radius * 2,
            arc_radius * 2
        );

        int32_t angle_start = 0;
        int32_t angle_end = (tick_time->tm_sec * TRIG_MAX_ANGLE) / 60;

        graphics_context_set_fill_color(ctx, GColorDarkGray);
        graphics_fill_radial(
            ctx, arc_rect, GOvalScaleModeFitCircle, arc_thickness, angle_start, angle_end
        );

        if (tick_time->tm_sec > 2) {
            int32_t glow_start = ((tick_time->tm_sec - 3) * TRIG_MAX_ANGLE) / 60;
            graphics_context_set_fill_color(ctx, GColorLightGray);
            graphics_fill_radial(
                ctx, arc_rect, GOvalScaleModeFitCircle, arc_thickness, glow_start, angle_end
            );
        }

        GPoint spark_center = get_point_on_circle(center, arc_radius, angle_end);
        graphics_context_set_fill_color(ctx, GColorWhite);
        graphics_fill_circle(ctx, spark_center, 2);
    }

    // --- 3. CALCULATE ANGLES ---
    int32_t minute_angle = (tick_time->tm_min * TRIG_MAX_ANGLE) / 60;
    int32_t hour_orbit_angle = (minute_angle + (TRIG_MAX_ANGLE / 2)) % TRIG_MAX_ANGLE;
    int32_t comp_orbit_angle = (minute_angle + (TRIG_MAX_ANGLE * 270 / 360)) % TRIG_MAX_ANGLE;
    int32_t info_orbit_angle = (minute_angle + (TRIG_MAX_ANGLE * 90 / 360)) % TRIG_MAX_ANGLE;
    int32_t hour_hand_angle = (((tick_time->tm_hour % 12) * 60 + tick_time->tm_min) * TRIG_MAX_ANGLE) / (12 * 60);

    // --- 4. CALCULATE DYNAMIC CENTERS ---
    GPoint hour_center = get_point_on_circle(center, ORBIT_RADIUS, hour_orbit_angle);
    GPoint comp_center = get_point_on_circle(center, COMP_ORBIT_RADIUS, comp_orbit_angle);

    GPoint info_center = get_point_on_circle(center, INFO_ORBIT_RADIUS, info_orbit_angle);

    // Load Fonts
    GFont font_hours = fonts_get_system_font(FONT_KEY_GOTHIC_18);
    GFont font_small = fonts_get_system_font(FONT_KEY_GOTHIC_14);
    GFont font_comp = s_custom_font_16 ? s_custom_font_16 : font_small;

    // --- 5. RENDER MINIMALIST STATOR ---
    graphics_context_set_stroke_width(ctx, 1);
    graphics_context_set_stroke_color(ctx, GColorDarkGray);
    graphics_draw_circle(ctx, center, 116);

    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_context_set_stroke_color(ctx, GColorWhite);

    // Marks every 5 minutes
    graphics_context_set_stroke_width(ctx, 2);
    for (int i = 5; i <= 60; i += 5) {
        int32_t angle = (i * TRIG_MAX_ANGLE) / 60;
        if (i == 60) {
            GPoint ring_pt = get_point_on_circle(center, 124, angle);
            graphics_context_set_stroke_color(ctx, GColorBlueMoon);
            graphics_draw_circle(ctx, ring_pt, 5);
            graphics_context_set_stroke_color(ctx, GColorWhite);
        } else {
            graphics_draw_line(ctx, get_point_on_circle(center, 118, angle), get_point_on_circle(center, 130, angle));
        }
    }

    // --- 6. RENDER MAIN ROTOR (Minute Hand) ---
    // min_length=110, base_offset=15 (Forward Float), tip=3, base=5
    draw_baton_hand(ctx, center, minute_angle, 110, 15, 3, 5);

    // --- Between 6. and 7. GLOBAL BATTERY STATE ---
    BatteryChargeState charge_state = battery_state_service_peek();
    bool is_critical_battery = (charge_state.charge_percent < 7);

    // --- 7. RENDER 3RD DISC (Date Cluster) ---
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, comp_center, COMP_DIAL_RADIUS);

    // CRITICAL OVERRIDE: Change the border to red if low battery
    graphics_context_set_stroke_width(ctx, 1);
    graphics_context_set_stroke_color(ctx, is_critical_battery ? GColorRed : GColorDarkGray);
    graphics_draw_circle(ctx, comp_center, COMP_DIAL_RADIUS);
    graphics_draw_circle(ctx, comp_center, COMP_DIAL_RADIUS-6);

    graphics_context_set_text_color(ctx, GColorWhite);

    // 7.1. Weekday, Day, Month stacked. Each line is drawn on its own so the spacing can be
    // tighter than the font's 16 px, which keeps "Wed" and "May" clear of the battery dots.
    static const char *const DATE_FORMATS[] = { "%a", "%d", "%b" };
    const int line_pitch = 14;
    for (int line = 0; line < 3; line++) {
        char date_text[32];
        if (strftime(date_text, sizeof(date_text), DATE_FORMATS[line], tick_time) == 0) {
            continue;  // Did not fit, so the buffer content is undefined
        }
        GRect line_bounds = GRect(comp_center.x - 20, comp_center.y - 10 + (line - 1) * line_pitch, 40, 23);
        graphics_draw_text(ctx, date_text, font_comp, line_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    }

    graphics_context_set_stroke_color(ctx, GColorDarkGray);
    graphics_draw_circle(ctx, comp_center, COMP_DIAL_RADIUS);

    // --- DRAW 20 EDGE DOTS ---
    graphics_context_set_fill_color(ctx, GColorWhite);

    int num_dots = 20;
    int dot_radius = 2;
    int dot_inset = 3;  // Pushes the center of the dot 3px inward from the edge

    // Calculate how many dots to illuminate (1 dot per 5%)
    // Adding 4 ensures even 1% battery shows at least 1 critical red dot.
    int active_dots = (charge_state.charge_percent + 4) / 5;

    for (int i = 0; i < num_dots; i++) {
        // Stop drawing if we've reached the current battery level
        if (i >= active_dots) {
            break;
        }

        //Determine color based on the specific dot index
        GColor dot_color;
        if (i == 0) {
            dot_color = GColorRed;               // Dot 1: 0-5%
        } else if (i == 1 || i == 2) {
            dot_color = GColorChromeYellow;      // Dot 2: 5-10%
        } else if (i >= 3  && i < 5) {
            dot_color = GColorYellow;      // Dots 3-6: 10-30%
        } else if (i >= 5 && i <= 18) {
            dot_color = GColorWhite;             // Dots 7-19: 30-95%
        } else {
            dot_color = GColorMalachite;         // Dot 20: 95-100% (Pebble Green)
        }

        graphics_context_set_fill_color(ctx, dot_color);

        // Calculate angle and position
        int32_t dot_angle = (TRIG_MAX_ANGLE * i) / num_dots;

        // Calculate a single center coordinate for the dot
        GPoint dot_center = get_point_on_circle(comp_center, COMP_DIAL_RADIUS - dot_inset, dot_angle);

        // Stamp the dot onto the canvas
        graphics_fill_circle(ctx, dot_center, dot_radius);
    }

    // --- 8. RENDER 2ND DISC (Hour Planetary Dial) ---
    graphics_context_set_fill_color(ctx, GColorDarkGray);
    graphics_fill_circle(ctx, hour_center, HOUR_DIAL_RADIUS);
    graphics_draw_circle(ctx, hour_center, HOUR_DIAL_RADIUS);
    // 2nd circle to make it look like a ring
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, hour_center, HOUR_DIAL_RADIUS-12);
    graphics_draw_circle(ctx, hour_center, HOUR_DIAL_RADIUS-12);
    graphics_context_set_text_color(ctx, GColorWhite);

    for (int i = 1; i <= 12; i++) {
        int32_t angle = (i * TRIG_MAX_ANGLE) / 12;

        if (i % 3 == 0) {
            GPoint pt = get_point_on_circle(hour_center, HOUR_NUMBER_RADIUS + 14, angle);
            char hr_text[3];
            snprintf(hr_text, sizeof(hr_text), "%d", i);
            draw_centered_text(ctx, hr_text, pt, font_hours);
        } else {
            graphics_context_set_stroke_color(ctx, GColorWhite);
            GPoint tick_outer = get_point_on_circle(hour_center, HOUR_DIAL_RADIUS, angle);
            GPoint tick_inner = get_point_on_circle(hour_center, HOUR_DIAL_RADIUS - 10, angle);
            graphics_draw_line(ctx, tick_inner, tick_outer);
        }
    }

    // --- 9. RENDER SATELLITE HAND (Hour Hand) ---
    // hr_length=42, base_offset=-8 (Backward Tail), tip=4, base=5
    draw_baton_hand(ctx, hour_center, hour_hand_angle, 42, -8, 4, 5);

    // --- 10. RENDER 4TH DISC (Info / Battery / Steps) ---

    // ONLY SHOW WHEN SECONDS ARE ACTIVE
    if (s_engine_show_seconds) {

        // CRITICAL OVERRIDE: Fill entire disk red if dying
        graphics_context_set_fill_color(ctx, is_critical_battery ? GColorRed : GColorBlack);
        graphics_fill_circle(ctx, info_center, INFO_DIAL_RADIUS);

        // --- RENDER INFO TEXT ---
        graphics_context_set_text_color(ctx, GColorWhite);

        // Today's steps from the OS, not available if Health is turned off
        HealthServiceAccessibilityMask steps_mask = health_service_metric_accessible(
            HealthMetricStepCount, time_start_of_today(), temp);
        bool has_steps = steps_mask & HealthServiceAccessibilityMaskAvailable;
        int current_steps = has_steps ? (int)health_service_sum_today(HealthMetricStepCount) : 0;

        char info_text[48];

        // Extract 24h time variables from the existing tick_time pointer
        int hr = tick_time->tm_hour;
        int min = tick_time->tm_min;
        int sec = tick_time->tm_sec;

        if (!has_steps) {
            snprintf(info_text, sizeof(info_text), "%d%%\n-- stp.\n%02d:%02d:%02d", (int)charge_state.charge_percent, hr, min, sec);
        } else if (current_steps > 99) {
            int thousands = current_steps / 1000;

            // Divide by 100 to get only the first decimal digit (e.g., 280 becomes 2)
            int fraction = (current_steps % 1000) / 100;

            // Removed the '02' from the format string so it only prints one number
            snprintf(info_text, sizeof(info_text), "%d%%\n%d.%dk stp.\n%02d:%02d:%02d", (int)charge_state.charge_percent, thousands, fraction, hr, min, sec);
        } else {
            // Standard display for 99 steps or under
            snprintf(info_text, sizeof(info_text), "%d%%\n%d stp.\n%02d:%02d:%02d", (int)charge_state.charge_percent, current_steps, hr, min, sec);
        }

        // Bounding box for 3 stacked lines, perfectly centered
        GRect info_bounds = GRect(info_center.x - 32, info_center.y - 22, 64, 60);

        graphics_draw_text(ctx, info_text, font_small, info_bounds, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    }

}
