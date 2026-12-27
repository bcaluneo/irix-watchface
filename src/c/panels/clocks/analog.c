#include "base-clock.h"

static Layer* clock_layer;
static float hour_hand_angle = 0, minute_hand_angle = 0;
static GRect minute_hand_bounds, hour_hand_bounds;

void calculate_clock_hand_data(struct ClockHandData* clock_hand_data) {
    int dx = clock_hand_data->tick_point.x - clock_hand_data->clock_center.x;
    int dy = clock_hand_data->tick_point.y - clock_hand_data->clock_center.y;
    float mag = my_sqrt(dx * dx + dy * dy);

    clock_hand_data->dx = dx;
    clock_hand_data->dy = dy;
    clock_hand_data->mag = mag;

    // Calculate the offset we need to apply so that the normal vector's create a triangle with the base size we want.
    clock_hand_data->base_xo = (int)((-(clock_hand_data->dy) / clock_hand_data->mag) * HAND_BASE_HALF_WIDTH);
    clock_hand_data->base_yo = (int)((clock_hand_data->dx / clock_hand_data->mag) * HAND_BASE_HALF_WIDTH);
}

void draw_clock_hand(GContext* ctx, struct ClockHandData* clock_hand_data) {
    int base_xo = clock_hand_data->base_xo;
    int base_yo = clock_hand_data->base_yo;

    GPoint clock_center = clock_hand_data->clock_center;
    GPoint tick_point = clock_hand_data->tick_point;

    GPoint hand_p1 = GPoint(clock_center.x - base_xo, clock_center.y - base_yo);
    GPoint hand_p2 = GPoint(clock_center.x + base_xo, clock_center.y + base_yo);
    GPoint hand_p3 = GPoint(tick_point.x, tick_point.y);

    GPathInfo path_info = {.num_points = 3, .points = (GPoint[]){hand_p1, hand_p2, hand_p3}};

    GPath* clock_hand_path = gpath_create(&path_info);

    graphics_context_set_fill_color(ctx, get_clock_hands_color());
    gpath_draw_filled(ctx, clock_hand_path);

    graphics_context_set_stroke_color(ctx, GColorBlack);
    gpath_draw_outline(ctx, clock_hand_path);

    gpath_destroy(clock_hand_path);
}

void analog_draw_clock(Layer* layer, GContext* ctx) {
    graphics_context_set_compositing_mode(ctx, GCompOpSet);

    struct ClockHandData minute_hand_data = {
        .clock_center = ANALOG_CLOCK_CENTER,
        .tick_point =
            gpoint_from_polar(minute_hand_bounds, GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(minute_hand_angle))};

    struct ClockHandData hour_hand_data = {
        .clock_center = ANALOG_CLOCK_CENTER,
        .tick_point = gpoint_from_polar(hour_hand_bounds, GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(hour_hand_angle))};

    calculate_clock_hand_data(&minute_hand_data);
    calculate_clock_hand_data(&hour_hand_data);

    draw_clock_hand(ctx, &minute_hand_data);
    draw_clock_hand(ctx, &hour_hand_data);
}

void analog_set_clock_hidden(bool hidden) { layer_set_hidden(clock_layer, hidden); }

void analog_tick_clock(struct tm* local_time) {
    minute_hand_angle = local_time->tm_min * (360.0f / 60.0f);
    hour_hand_angle = (local_time->tm_hour * (360.0f / 12.0f)) + (local_time->tm_min * (30.0f / 60.0f));
}

void analog_load_clock(Layer* window_layer) {
    APP_LOG(APP_LOG_LEVEL_INFO, "Loaded Analog clock strategy.");

    minute_hand_bounds =
        GRect(ANALOG_CLOCK_CENTER.x - (MINUTE_HAND_RECT.w / 2), ANALOG_CLOCK_CENTER.y - (MINUTE_HAND_RECT.h / 2),
              MINUTE_HAND_RECT.w, MINUTE_HAND_RECT.h);

    hour_hand_bounds = GRect(ANALOG_CLOCK_CENTER.x - (HOUR_HAND_RECT.w / 2),
                             ANALOG_CLOCK_CENTER.y - (HOUR_HAND_RECT.h / 2), HOUR_HAND_RECT.w, HOUR_HAND_RECT.h);

    clock_layer = layer_create(layer_get_bounds(window_layer));
    layer_set_update_proc(clock_layer, analog_draw_clock);
    layer_add_child(window_layer, clock_layer);
}

void analog_unload_clock() { layer_destroy(clock_layer); }
