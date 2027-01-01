#include "base-clock.h"

static Layer *clock_layer, *calendar_layer;

static char* dows[COL_COUNT] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
static char* cells[COL_COUNT * ROW_COUNT];
static char clock_buffer[32], month_buffer[32], battery_buffer[8];
static int prev_dom = 0;

static TextLayer* dow_headers[COL_COUNT];
static TextLayer* days[ROW_COUNT][COL_COUNT];
static TextLayer *clock_text_layer, *month_text_layer, *battery_text_layer;

static bool is_leap_year(int year) { return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0); }

int get_days_in_month(int month, int year) {
    if (month < 1 || month > 12) {
        return -1;
    }

    static const int days_per_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && is_leap_year(year)) {
        return 29;
    }

    return days_per_month[month - 1];
}

int resolve_starting_shift(struct tm* local_time) {
    struct tm start_of_month = {0};
    start_of_month.tm_year = local_time->tm_year;
    start_of_month.tm_mon = local_time->tm_mon;
    start_of_month.tm_mday = 1;
    start_of_month.tm_hour = 12;
    mktime(&start_of_month);
    return start_of_month.tm_wday;
}

void init_text_layer_row(char* cols[COL_COUNT], TextLayer* text_layers[COL_COUNT], GPoint origin, GSize padding,
                         GTextAlignment alignment) {
    int total_width = 0;
    GSize cell_sizes[COL_COUNT];
    for (int i = 0; i < COL_COUNT; ++i) {
        GSize text_size =
            graphics_text_layout_get_content_size(cols[i], fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                                                  GRect(0, 0, PANEL_WIDTH, 50), GTextOverflowModeWordWrap, alignment);
        total_width += text_size.w;
        cell_sizes[i] = text_size;
    }

    int total_padding = padding.w * (COL_COUNT - 1);
    int xo = origin.x + (PANEL_WIDTH - (total_width + total_padding)) / 2;

    for (int i = 0; i < COL_COUNT; ++i) {
        GSize cell_size = cell_sizes[i];
        int cell_width = cell_size.w;

        text_layers[i] = text_layer_create(GRect(xo, origin.y + padding.h, cell_width + (i == 5 ? 2 : 0), cell_size.h));
        xo += cell_width + padding.w;

        init_text_layer(text_layers[i], cols[i], GColorClear, GColorBlack, FONT_KEY_GOTHIC_18_BOLD, alignment);
        layer_add_child(calendar_layer, text_layer_get_layer(text_layers[i]));
    }
}

void calendar_set_clock_hidden(bool hidden) { layer_set_hidden(clock_layer, hidden); }

void calendar_tick_clock(struct tm* local_time) {
    fill_clock_buffer(local_time, clock_buffer, sizeof(clock_buffer));
    strftime(month_buffer, sizeof(month_buffer), "%b. %Y", local_time);
    snprintf(battery_buffer, sizeof(battery_buffer), "%d%%", battery_state_service_peek().charge_percent);

    int days_in_month = get_days_in_month(local_time->tm_mon + 1, local_time->tm_year + 1900);
    int shift = resolve_starting_shift(local_time);

    int current_dom = local_time->tm_mday;
    if (prev_dom == 0) {
        prev_dom = current_dom;
    } else if (prev_dom == current_dom) {
        return;
    } else {
        prev_dom = current_dom;
    }

    for (int i = 0; i < COL_COUNT * ROW_COUNT; ++i) {
        snprintf(cells[i], 8, " ");
    }

    for (int i = shift; i < days_in_month + shift; ++i) {
        int row = i / COL_COUNT;
        int col = i % COL_COUNT;
        int dom = i - shift + 1;
        TextLayer* text_layer = days[row][col];

        if (dom < local_time->tm_mday) {
            text_layer_set_text_color(text_layer, GColorDarkGray);
        } else {
            text_layer_set_text_color(text_layer, GColorBlack);
        }

        snprintf(cells[i], 8, "%d", dom);
        text_layer_set_text(text_layer, cells[i]);
    }
}

void calendar_load_clock(Layer* window_layer) {
    APP_LOG(APP_LOG_LEVEL_INFO, "Loaded Calendar clock strategy.");

    clock_layer = layer_create(layer_get_bounds(window_layer));
    calendar_layer = layer_create(layer_get_bounds(window_layer));
    battery_text_layer = text_layer_create(GRect(90, CLOCK_Y - 16, 70, 16));

    clock_text_layer = text_layer_create(GRect(15, CLOCK_Y, PANEL_WIDTH, 30));
    month_text_layer = text_layer_create(GRect(15, CLOCK_Y + 10, PANEL_WIDTH - 7, 25));

    for (int i = ROW_COUNT - 1; i >= 0; --i) {
        TextLayer** col_text_layers = days[i];
        init_text_layer_row(dows, col_text_layers, GPoint(12, CALENDAR_Y + Y_PADDING), GSize(X_PADDING, i * Y_PADDING),
                            GTextAlignmentRight);

        for (int j = COL_COUNT - 1; j >= 0; --j) {
            int ix = i * COL_COUNT + j;
            cells[ix] = malloc(8 * sizeof(char));
            snprintf(cells[ix], 8, " ");
            text_layer_set_text(col_text_layers[j], cells[ix]);
        }
    }

    init_text_layer_row(dows, dow_headers, GPoint(12, CALENDAR_Y), GSize(X_PADDING, 0), GTextAlignmentCenter);

    init_text_layer(battery_text_layer, "-1%", GColorClear, GColorBlack, FONT_KEY_GOTHIC_14, GTextAlignmentRight);
    init_text_layer(clock_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_28_BOLD, GTextAlignmentLeft);
    init_text_layer(month_text_layer, "N/A", GColorClear, GColorBlack, FONT_KEY_GOTHIC_18_BOLD, GTextAlignmentRight);

    layer_add_child(clock_layer, calendar_layer);
    layer_add_child(clock_layer, text_layer_get_layer(battery_text_layer));
    layer_add_child(clock_layer, text_layer_get_layer(clock_text_layer));
    layer_add_child(clock_layer, text_layer_get_layer(month_text_layer));

    text_layer_set_text(battery_text_layer, battery_buffer);
    text_layer_set_text(month_text_layer, month_buffer);
    text_layer_set_text(clock_text_layer, clock_buffer);

    layer_add_child(window_layer, clock_layer);
}

void calendar_unload_clock() {
    text_layer_destroy(clock_text_layer);
    text_layer_destroy(month_text_layer);
    text_layer_destroy(battery_text_layer);
    layer_destroy(calendar_layer);
    layer_destroy(clock_layer);

    for (int i = 0; i < COL_COUNT; ++i) {
        text_layer_destroy(dow_headers[i]);
    }

    for (int i = 0; i < ROW_COUNT; ++i) {
        for (int j = 0; j < COL_COUNT; ++j) {
            text_layer_destroy(days[i][j]);
        }
    }

    for (int i = 0; i < COL_COUNT * ROW_COUNT; ++i) {
        free(cells[i]);
    }
}
