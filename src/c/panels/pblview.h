#include <pebble.h>
#include "../utils.h"

#ifndef PBLVIEW_H
#define PBLVIEW_H

#define LOOKBACK_MINUTES 720
#define STEP_HOURS LOOKBACK_MINUTES / 60

struct SegmentData {
    signed primary_h, secondary_h, tertiary_h;
    GColor primary_color;
    GColor secondary_color;
    GColor tertiary_color;
};
struct HourlyStepData {
    int samples[STEP_HOURS];
    int max;
};

struct BpmData {
    int min, max, avg;
};

void tick_pblview();
void load_pblview(Window* window);
void unload_pblview(Window* window);

#endif
