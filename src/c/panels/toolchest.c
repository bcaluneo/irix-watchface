#include "toolchest.h"

#include "../config/settings.h"
#include "../utils.h"

static Layer* toolchest_layer;
static TextLayer *steps_text_layer, *heartrate_text_layer, *distance_temp_layer, *bat_text_layer;

static BitmapLayer* window_bitmap_layer;
static GBitmap* window_bitmap;

static char steps_buffer[16], bpm_buffer[16], distance_buffer[16], bat_buffer[16];

#define CELL_X_OFFSET 5

static int CELL_Y_OFFSETS[4] = {28, 54, 80, 106};

void set_toolchest_hidden(bool hidden) {
    layer_set_hidden(toolchest_layer, hidden);

    if (!hidden) {
        tick_toolchest();
    }
}

void tick_toolchest() {
    if (layer_get_hidden(toolchest_layer)) return;

    int step_count = get_health_metric_value(HealthMetricStepCount);
    int bpm = get_health_metric_value(HealthMetricHeartRateBPM);
    int distance = get_health_metric_value(HealthMetricWalkedDistanceMeters);

    if (step_count <= 0) {
        snprintf(steps_buffer, sizeof(steps_buffer), "%s", "N/A");
    } else {
        snprintf(steps_buffer, sizeof(steps_buffer), "%d", step_count);
    }

    if (bpm <= 0) {
        snprintf(bpm_buffer, sizeof(bpm_buffer), "%s", "N/A");
    } else {
        snprintf(bpm_buffer, sizeof(bpm_buffer), "%d", bpm);
    }

    if (distance <= 0) {
        snprintf(distance_buffer, sizeof(distance_buffer), "%s", "N/A");
    } else {
        MeasurementSystem disp_unit =
            health_service_get_measurement_system_for_display(HealthMetricWalkedDistanceMeters);

        APP_LOG(APP_LOG_LEVEL_DEBUG, "distance = %d", distance);

        if (disp_unit == MeasurementSystemImperial || disp_unit == MeasurementSystemUnknown) {
            print_float(distance_buffer, sizeof(distance_buffer), distance / 1609.344, 2);
            strcat(distance_buffer, "mi");
        } else if (distance < 1000) {
            snprintf(distance_buffer, sizeof(distance_buffer), "%dm", distance);
        } else {
            print_float(distance_buffer, sizeof(distance_buffer), distance / 1000.0, 2);
            strcat(distance_buffer, "km");
        }
    }

    snprintf(bat_buffer, sizeof(bat_buffer), "%d%%", battery_state_service_peek().charge_percent);

    text_layer_set_text(steps_text_layer, steps_buffer);
    text_layer_set_text(heartrate_text_layer, bpm_buffer);
    text_layer_set_text(distance_temp_layer, distance_buffer);
    text_layer_set_text(bat_text_layer, bat_buffer);

    APP_LOG(APP_LOG_LEVEL_INFO, "Toolchest ticked, step_count = %d, bpm = %d, distance = %d", step_count, bpm,
            distance);
}

void load_toolchest(Window* window) {
    Layer* window_layer = window_get_root_layer(window);

    window_bitmap = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_TOOLCHEST);

    GRect window_bounds = gbitmap_get_bounds(window_bitmap);
    window_bounds.origin = GPoint(4, 4);

    window_bitmap_layer = bitmap_layer_create(GRect(0, 0, window_bounds.size.w, window_bounds.size.h));
    toolchest_layer = layer_create(window_bounds);

    steps_text_layer = text_layer_create(GRect(CELL_X_OFFSET, CELL_Y_OFFSETS[0], 50, 20));
    heartrate_text_layer = text_layer_create(GRect(CELL_X_OFFSET, CELL_Y_OFFSETS[1], 50, 20));
    distance_temp_layer = text_layer_create(GRect(CELL_X_OFFSET, CELL_Y_OFFSETS[2], 50, 20));
    bat_text_layer = text_layer_create(GRect(CELL_X_OFFSET, CELL_Y_OFFSETS[3], 50, 20));

    init_text_layer(steps_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_18_BOLD, GTextAlignmentLeft);
    init_text_layer(heartrate_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_18_BOLD, GTextAlignmentLeft);
    init_text_layer(distance_temp_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_18_BOLD, GTextAlignmentLeft);
    init_text_layer(bat_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_18_BOLD, GTextAlignmentLeft);

    bitmap_layer_set_bitmap(window_bitmap_layer, window_bitmap);
    layer_add_child(toolchest_layer, bitmap_layer_get_layer(window_bitmap_layer));
    layer_add_child(toolchest_layer, text_layer_get_layer(steps_text_layer));
    layer_add_child(toolchest_layer, text_layer_get_layer(heartrate_text_layer));
    layer_add_child(toolchest_layer, text_layer_get_layer(distance_temp_layer));
    layer_add_child(toolchest_layer, text_layer_get_layer(bat_text_layer));

    layer_add_child(window_layer, toolchest_layer);
    set_toolchest_hidden(get_clock_display_mode() == CALENDAR);

    tick_toolchest();
}

void unload_toolchest(Window* window) {
    text_layer_destroy(steps_text_layer);
    text_layer_destroy(heartrate_text_layer);
    text_layer_destroy(distance_temp_layer);
    text_layer_destroy(bat_text_layer);
    layer_destroy(toolchest_layer);
    gbitmap_destroy(window_bitmap);
    bitmap_layer_destroy(window_bitmap_layer);
}
