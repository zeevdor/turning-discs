#pragma once
#include <pebble.h>

void draw_centered_text(GContext *ctx, const char *text, GPoint center, GFont font);
GPoint get_point_on_circle(GPoint center, int radius, int32_t angle);
void draw_baton_hand(GContext *ctx, GPoint pivot, int32_t angle, int length, int base_offset, int tip_radius, int base_radius);
