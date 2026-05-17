#include "xclock.h"

#include "../config/settings.h"
#include "../utils.h"

struct ClockHandData {
    GPoint clock_center, tick_point;
    float mag;
    int base_xo, base_yo;
    int center_xo, center_yo;
    int dx, dy;
};

#define CLOCK_X_OFFSET 85
#define CLOCK_Y_OFFSET 32

#define ANALOG_CLOCK_CENTER GPoint(136, 82)
#define DEFAULT_CLOCK_CENTER GPoint(136, 110)

static Layer* canvas;
static TextLayer *date_text_layer, *clock_text_layer, *large_clock_text_layer,
    *large_date_text_layer;
static char date_buffer[16], clock_buffer[32];

static float hour_hand_angle = 0, minute_hand_angle = 0;

static const GSize minute_hand_rect = GSize(71, 71);
static const GSize hour_hand_rect = GSize(51, 51);

static const float HAND_BASE_OFFSET = 0.0f;
static const float HAND_BASE_HALF_WIDTH = 6.5f;

static GPoint clock_center;
static GRect minute_hand_bounds, hour_hand_bounds;

void calculate_clock_hand_data(struct ClockHandData* clock_hand_data) {
    int dx = clock_hand_data->tick_point.x - clock_hand_data->clock_center.x;
    int dy = clock_hand_data->tick_point.y - clock_hand_data->clock_center.y;
    float mag = my_sqrt(dx * dx + dy * dy);

    clock_hand_data->dx = dx;
    clock_hand_data->dy = dy;
    clock_hand_data->mag = mag;

    // Calculate the offset we need to apply so that the normal vector's create
    // a triangle with the base size we want.
    clock_hand_data->base_xo =
        (int)((-(clock_hand_data->dy) / clock_hand_data->mag) *
              HAND_BASE_HALF_WIDTH);
    clock_hand_data->base_yo =
        (int)((clock_hand_data->dx / clock_hand_data->mag) *
              HAND_BASE_HALF_WIDTH);

    // Calculate an offset to move the center from the bottom of the triangle.
    clock_hand_data->center_xo =
        (int)(clock_hand_data->dx / clock_hand_data->mag * HAND_BASE_OFFSET);
    clock_hand_data->center_yo =
        (int)(clock_hand_data->dy / clock_hand_data->mag * HAND_BASE_OFFSET);
}

void draw_clock_hand(GContext* ctx, struct ClockHandData* clock_hand_data) {
    int center_xo = clock_hand_data->center_xo;
    int center_yo = clock_hand_data->center_xo;
    int base_xo = clock_hand_data->base_xo;
    int base_yo = clock_hand_data->base_yo;

    GPoint clock_center = clock_hand_data->clock_center;
    GPoint tick_point = clock_hand_data->tick_point;

    GPoint hand_p1 = GPoint(clock_center.x - base_xo - center_xo,
                            clock_center.y - base_yo - center_yo);

    GPoint hand_p2 = GPoint(clock_center.x + base_xo - center_xo,
                            clock_center.y + base_yo - center_yo);

    GPoint hand_p3 = GPoint(tick_point.x - center_xo, tick_point.y - center_yo);

    GPathInfo path_info = {.num_points = 3,
                           .points = (GPoint[]){hand_p1, hand_p2, hand_p3}};

    GPath* clock_hand_path = gpath_create(&path_info);

    graphics_context_set_fill_color(ctx, get_clock_hands_color());
    gpath_draw_filled(ctx, clock_hand_path);

    graphics_context_set_stroke_color(ctx, GColorBlack);
    gpath_draw_outline(ctx, clock_hand_path);

    gpath_destroy(clock_hand_path);
}

void redraw_xclock() {
    clock_center = get_clock_display_mode() == ANALOG ? ANALOG_CLOCK_CENTER
                                                      : DEFAULT_CLOCK_CENTER;

    minute_hand_bounds = GRect(clock_center.x - (minute_hand_rect.w / 2),
                               clock_center.y - (minute_hand_rect.h / 2),
                               minute_hand_rect.w, minute_hand_rect.h);

    hour_hand_bounds = GRect(clock_center.x - (hour_hand_rect.w / 2),
                             clock_center.y - (hour_hand_rect.h / 2),
                             hour_hand_rect.w, hour_hand_rect.h);

    layer_set_hidden(canvas, get_clock_display_mode() == DIGITAL);

    layer_set_hidden(text_layer_get_layer(large_clock_text_layer),
                     get_clock_display_mode() != DIGITAL);
    layer_set_hidden(text_layer_get_layer(large_date_text_layer),
                     get_clock_display_mode() != DIGITAL);

    layer_set_hidden(text_layer_get_layer(date_text_layer),
                     get_clock_display_mode() != BOTH);
    layer_set_hidden(text_layer_get_layer(clock_text_layer),
                     get_clock_display_mode() != BOTH);
}

void update_clock_canvas(Layer* layer, GContext* ctx) {
    graphics_context_set_compositing_mode(ctx, GCompOpSet);

    struct ClockHandData minute_hand_data = {
        .clock_center = clock_center,
        .tick_point =
            gpoint_from_polar(minute_hand_bounds, GOvalScaleModeFitCircle,
                              DEG_TO_TRIGANGLE(minute_hand_angle))};

    struct ClockHandData hour_hand_data = {
        .clock_center = clock_center,
        .tick_point =
            gpoint_from_polar(hour_hand_bounds, GOvalScaleModeFitCircle,
                              DEG_TO_TRIGANGLE(hour_hand_angle))};

    calculate_clock_hand_data(&minute_hand_data);
    calculate_clock_hand_data(&hour_hand_data);

    draw_clock_hand(ctx, &minute_hand_data);
    draw_clock_hand(ctx, &hour_hand_data);
}

void tick_xclock() {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Ticked xclock.");

    time_t now = time(NULL);
    struct tm* local_time = localtime(&now);

    minute_hand_angle = local_time->tm_min * (360.0f / 60.0f);
    hour_hand_angle = (local_time->tm_hour * (360.0f / 12.0f)) +
                      (local_time->tm_min * (30.0f / 60.0f));

    int local_hour = local_time->tm_hour % 12;
    if (local_hour == 0) local_hour = 12;

    APP_LOG(APP_LOG_LEVEL_INFO,
            "clock info: minutes = %d, minute_hand_angle = %d, hour_hand_angle "
            "= %d",
            local_time->tm_min, (int)minute_hand_angle, (int)hour_hand_angle);

    if (clock_is_24h_style()) {
        strftime(clock_buffer, sizeof(clock_buffer), "%H:%M ", local_time);
    } else {
        memset(clock_buffer, 0, sizeof(clock_buffer));

        char hour_tmp[8], minutes_tmp[8];
        snprintf(hour_tmp, sizeof(hour_tmp), "%d", local_hour);
        strftime(minutes_tmp, sizeof(minutes_tmp), ":%M %p ", local_time);

        strcat(clock_buffer, hour_tmp);
        strcat(clock_buffer, minutes_tmp);
    }

    strcat(clock_buffer, local_time->tm_isdst > 0 ? "DST" : "");

    strftime(date_buffer, sizeof(date_buffer), "%a %m/%d", local_time);
    text_layer_set_text(clock_text_layer, clock_buffer);
    text_layer_set_text(date_text_layer, date_buffer);
    text_layer_set_text(large_clock_text_layer, clock_buffer);
    text_layer_set_text(large_date_text_layer, date_buffer);

    if (is_hourly_chime()) {
        bool time_to_chime = local_time->tm_min == 0;
        bool can_chime = persist_read_bool(MESSAGE_KEY_CAN_CHIME_FLAG);

        APP_LOG(APP_LOG_LEVEL_INFO, "before: can_chime_flag = %d", can_chime);

        if (time_to_chime && can_chime) {
            vibes_double_pulse();
            can_chime = 0;
            APP_LOG(APP_LOG_LEVEL_INFO,
                    "Ringing hourly chime and setting can_chime to false.");
        } else if (!time_to_chime) {
            can_chime = 1;
            APP_LOG(APP_LOG_LEVEL_INFO,
                    "Cleared can_chime flag for next hour.");
        }

        persist_write_bool(MESSAGE_KEY_CAN_CHIME_FLAG, can_chime);
    }

    redraw_xclock();
}

void load_xclock(Window* window) {
    Layer* window_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(window_layer);

    clock_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET, 103, 20));
    date_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET + 13, 103, 20));

    large_clock_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET, 103, 35));
    large_date_text_layer =
        text_layer_create(GRect(CLOCK_X_OFFSET, CLOCK_Y_OFFSET + 25, 103, 35));

    text_layer_set_text(clock_text_layer, "N/A");
    text_layer_set_text(date_text_layer, "N/A");
    text_layer_set_text(large_clock_text_layer, "N/A");
    text_layer_set_text(large_date_text_layer, "N/A");

    text_layer_set_background_color(large_clock_text_layer, GColorClear);
    text_layer_set_text_color(large_clock_text_layer, GColorBlack);
    text_layer_set_font(large_clock_text_layer,
                        fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
    text_layer_set_text_alignment(large_clock_text_layer, GTextAlignmentCenter);

    text_layer_set_background_color(large_date_text_layer, GColorClear);
    text_layer_set_text_color(large_date_text_layer, GColorBlack);
    text_layer_set_font(large_date_text_layer,
                        fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
    text_layer_set_text_alignment(large_date_text_layer, GTextAlignmentCenter);

    text_layer_set_background_color(clock_text_layer, GColorClear);
    text_layer_set_text_color(clock_text_layer, GColorBlack);
    text_layer_set_font(clock_text_layer,
                        fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
    text_layer_set_text_alignment(clock_text_layer, GTextAlignmentCenter);

    text_layer_set_background_color(date_text_layer, GColorClear);
    text_layer_set_text_color(date_text_layer, GColorBlack);
    text_layer_set_font(date_text_layer,
                        fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
    text_layer_set_text_alignment(date_text_layer, GTextAlignmentCenter);

    canvas = layer_create(GRect(0, 0, bounds.size.w, bounds.size.h));
    layer_set_update_proc(canvas, update_clock_canvas);

    layer_add_child(window_layer, canvas);
    layer_add_child(window_layer, text_layer_get_layer(clock_text_layer));
    layer_add_child(window_layer, text_layer_get_layer(date_text_layer));
    layer_add_child(window_layer, text_layer_get_layer(large_clock_text_layer));
    layer_add_child(window_layer, text_layer_get_layer(large_date_text_layer));

    tick_xclock();
}

void unload_xclock(Window* window) {
    layer_destroy(canvas);
    text_layer_destroy(clock_text_layer);
    text_layer_destroy(date_text_layer);
    text_layer_destroy(large_clock_text_layer);
    text_layer_destroy(large_date_text_layer);
}
