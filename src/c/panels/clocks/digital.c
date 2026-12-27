#include "base-clock.h"

static Layer* clock_layer;

static TextLayer *large_clock_text_layer, *large_date_text_layer, *year_text_layer, *week_day_text_layer;

static char date_buffer[16], clock_buffer[32], year_buffer[16], week_day_buffer[16];

void digital_set_clock_hidden(bool hidden) { layer_set_hidden(clock_layer, hidden); }

void digital_tick_clock(struct tm* local_time) {
    fill_clock_buffer(local_time, clock_buffer, sizeof(clock_buffer));
    fill_date_buffer(local_time, date_buffer, sizeof(date_buffer), "%a %b %d");

    strftime(week_day_buffer, sizeof(week_day_buffer), "W%V, D%j", local_time);

    char year_tmp[8];
    snprintf(year_buffer, sizeof(year_buffer), "Q%d, ", (int)((local_time->tm_mon / 3) + 1));
    strftime(year_tmp, sizeof(year_tmp), "%Y", local_time);
    strcat(year_buffer, year_tmp);
}

void digital_load_clock(Layer* window_layer) {
    clock_layer = layer_create(layer_get_bounds(window_layer));

    large_clock_text_layer = text_layer_create(DIGITAL_CLOCK_BOUNDS);
    large_date_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET + DIGITAL_CLOCK_SPACING, CLOCK_WIDTH, 30));
    week_day_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET + DIGITAL_CLOCK_SPACING * 2, CLOCK_WIDTH, 25));
    year_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET + DIGITAL_CLOCK_SPACING * 3, CLOCK_WIDTH, 35));

    init_text_layer(large_clock_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_24_BOLD,
                    GTextAlignmentCenter);
    init_text_layer(large_date_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_24_BOLD,
                    GTextAlignmentCenter);
    init_text_layer(year_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_24_BOLD, GTextAlignmentCenter);
    init_text_layer(week_day_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_24_BOLD,
                    GTextAlignmentCenter);

    text_layer_set_text(large_clock_text_layer, clock_buffer);
    text_layer_set_text(large_date_text_layer, date_buffer);
    text_layer_set_text(year_text_layer, year_buffer);
    text_layer_set_text(week_day_text_layer, week_day_buffer);

    layer_add_child(clock_layer, text_layer_get_layer(large_clock_text_layer));
    layer_add_child(clock_layer, text_layer_get_layer(large_date_text_layer));
    layer_add_child(clock_layer, text_layer_get_layer(year_text_layer));
    layer_add_child(clock_layer, text_layer_get_layer(week_day_text_layer));

    layer_add_child(window_layer, clock_layer);
}

void digital_unload_clock() {
    text_layer_destroy(large_clock_text_layer);
    text_layer_destroy(large_date_text_layer);
    text_layer_destroy(year_text_layer);
    text_layer_destroy(week_day_text_layer);
    layer_destroy(clock_layer);
}
