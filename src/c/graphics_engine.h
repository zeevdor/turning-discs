#pragma once
#include <pebble.h>

// This allows main.c to turn the seconds arc on and off
void graphics_set_seconds_mode(bool active);

// This exposes the drawing loop to main.c so it can be attached to the layer
void canvas_update_proc(Layer *layer, GContext *ctx);

// Lifecycle functions to handle memory
void graphics_engine_init(void);
void graphics_engine_deinit(void);
