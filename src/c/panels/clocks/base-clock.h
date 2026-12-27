#include <pebble.h>

#include "../../config/settings.h"
#include "../../utils.h"
#include "constants.h"
#include "utils.h"

#ifndef BASE_CLOCK_H
#define BASE_CLOCK_H

struct ClockHandData {
    GPoint clock_center, tick_point;
    float mag;
    int base_xo, base_yo;
    int dx, dy;
};

struct ClockStrategy {
    void (*tick_clock)(struct tm*);
    void (*load_clock)(Layer*);
    void (*unload_clock)();
    void (*set_hidden)(bool);
};

void analog_tick_clock(struct tm* local_time);
void analog_load_clock(Layer* window_layer);
void analog_set_clock_hidden(bool hidden);
void analog_unload_clock();

void calendar_tick_clock(struct tm* local_time);
void calendar_load_clock(Layer* window_layer);
void calendar_set_clock_hidden(bool hidden);
void calendar_unload_clock();

void digital_tick_clock(struct tm* local_time);
void digital_load_clock(Layer* window_layer);
void digital_set_clock_hidden(bool hidden);
void digital_unload_clock();

#endif
