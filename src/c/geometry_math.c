#include "geometry_math.h"

void draw_centered_text(GContext *ctx, const char *text, GPoint center, GFont font) {
    GRect text_bounds = GRect(center.x - 20, center.y - 12, 40, 24);
    graphics_draw_text(ctx, text, font, text_bounds,
                       GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

GPoint get_point_on_circle(GPoint center, int radius, int32_t angle) {
    return GPoint(
        center.x + (radius * sin_lookup(angle)) / TRIG_MAX_RATIO,
                  center.y - (radius * cos_lookup(angle)) / TRIG_MAX_RATIO
    );
}

void draw_baton_hand(GContext *ctx, GPoint pivot, int32_t angle, int length, int base_offset, int tip_radius, int base_radius) {
    GPoint tip_center = get_point_on_circle(pivot, length, angle);
    GPoint base_center = get_point_on_circle(pivot, base_offset, angle);

    int32_t left_angle = (angle - (TRIG_MAX_ANGLE / 4)) % TRIG_MAX_ANGLE;
    int32_t right_angle = (angle + (TRIG_MAX_ANGLE / 4)) % TRIG_MAX_ANGLE;

    GPoint tip_left = get_point_on_circle(tip_center, tip_radius, left_angle);
    GPoint tip_right = get_point_on_circle(tip_center, tip_radius, right_angle);
    GPoint base_left = get_point_on_circle(base_center, base_radius, left_angle);
    GPoint base_right = get_point_on_circle(base_center, base_radius, right_angle);

    GPathInfo poly_info = {
        .num_points = 4,
        .points = (GPoint []) { tip_left, tip_right, base_right, base_left }
    };
    GPath *poly = gpath_create(&poly_info);
    graphics_context_set_fill_color(ctx, GColorWhite);
    if (poly) {
        gpath_draw_filled(ctx, poly);
        gpath_destroy(poly);
    } else {
        // Out of memory: a plain line still shows the time
        graphics_context_set_stroke_color(ctx, GColorWhite);
        graphics_context_set_stroke_width(ctx, tip_radius * 2 - 1);
        graphics_draw_line(ctx, base_center, tip_center);
    }

    graphics_fill_circle(ctx, tip_center, tip_radius - 2);
    graphics_fill_circle(ctx, base_center, base_radius - 2);
}
