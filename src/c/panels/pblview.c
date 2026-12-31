#include "pblview.h"

#include "../config/settings.h"

#define BAR_WIDTH 135
#define BAR_X 48
#define BAR_Y 200

#define SEGMENT_HEIGHT 10
#define SEGMENT_WIDTH 3
#define SEGMENT_COUNT BAR_WIDTH / SEGMENT_WIDTH

static const char METRIC_TEXT_STRINGS[3][4] = {"RNG\0", "BPM\0", "STP\0"};

static HealthMinuteData minute_data[LOOKBACK_MINUTES];
static struct HourlyStepData hourly_step_data = {.samples = {0}, .max = 0};
static struct BpmData bpm_data = {.min = 0, .max = 0, .avg = 0};

static Layer* analog_clock_canvas;
static TextLayer *metric_text_layer, *title_text_layer;

static char title_buffer[32];

static struct SegmentData display_segs[SEGMENT_COUNT];

void calculate_seg_from_bpm(struct SegmentData* seg, int bpm, int min_bpm, int max_bpm) {
    int normalized_pct = (bpm - min_bpm) * 100 / (max_bpm - min_bpm);

    if (normalized_pct < 0) normalized_pct = 0;
    if (normalized_pct > 100) normalized_pct = 100;

    if (normalized_pct <= 50) {
        seg->secondary_h = normalized_pct * SEGMENT_HEIGHT / 50;
        seg->primary_h = SEGMENT_HEIGHT - seg->secondary_h;
        seg->tertiary_h = 0;
    } else {
        seg->tertiary_h = (normalized_pct - 50) * SEGMENT_HEIGHT / 50;
        seg->secondary_h = SEGMENT_HEIGHT - seg->tertiary_h;
        seg->primary_h = 0;
    }

    APP_LOG(APP_LOG_LEVEL_DEBUG, "sample = %d, normalized_pct = %d, g=%d,y=%d,r=%d", bpm, normalized_pct,
            seg->primary_h, seg->secondary_h, seg->tertiary_h);
}

void reset_data() {
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        display_segs[i].primary_h = get_pblview_display_mode() == BPM ? SEGMENT_HEIGHT : 0;
        display_segs[i].secondary_h = 0;
        display_segs[i].tertiary_h = 0;

        display_segs[i].primary_color = GColorIslamicGreen;
        display_segs[i].secondary_color = GColorIcterine;
        display_segs[i].tertiary_color = GColorRed;
    }
}

void calculate_random_data() {
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        int g_h = (rand() % SEGMENT_HEIGHT) + 1;
        int y_h = g_h < 10 ? (rand() % (SEGMENT_HEIGHT - g_h)) + 1 : 0;
        int r_h = (g_h + y_h) < 10 ? SEGMENT_HEIGHT - g_h - y_h : 0;

        display_segs[i].primary_h = g_h;
        display_segs[i].secondary_h = y_h;
        display_segs[i].tertiary_h = r_h;
    }
}

void calculate_bpm_data() {
    time_t end = time(NULL);
    time_t start = end - (LOOKBACK_MINUTES * 60);

    int num_records = health_service_get_minute_history(minute_data, LOOKBACK_MINUTES, &start, &end);

    if (num_records == 0) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Received 0 health records, skipping.");
        return;
    }

    int min_bpm = 255;
    int max_bpm = 0;
    int samples[SEGMENT_COUNT] = {0};
    int filled = 0;

    for (int i = num_records - 1; i >= 0 && filled < SEGMENT_COUNT; --i) {
        if (minute_data[i].is_invalid) continue;

        int bpm = minute_data[i].heart_rate_bpm;
        if (bpm == 0) continue;
        if (bpm < min_bpm) min_bpm = bpm;
        if (bpm > max_bpm) max_bpm = bpm;

        samples[SEGMENT_COUNT - 1 - filled] = bpm;
        filled++;
    }

    if (filled == 0) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Received 0 valid health records, skipping.");
        return;
    }

    int first_non_zero_ix = 0;
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        if (samples[i] > 0) {
            first_non_zero_ix = i;
            break;
        }
    }

    int* effective_samples = NULL;
    int effective_length = SEGMENT_COUNT;

    // Skip over any 0 elements in the sample array without needing to reverse it.
    if (first_non_zero_ix > 0) {
        effective_samples = &samples[first_non_zero_ix];
        effective_length = SEGMENT_COUNT - first_non_zero_ix;
    }

    APP_LOG(APP_LOG_LEVEL_INFO, "Filled %d records, min_bpm = %d, max_bpm = %d", filled, min_bpm, max_bpm);

    int sum = 0;
    int count = 0;

    for (int i = 0; i < effective_length; ++i) {
        struct SegmentData* segment = &display_segs[i];
        int ix = effective_length - 1 - i;  // Reverse the order we render so oldest records are first.
        int bpm = effective_samples ? effective_samples[ix] : samples[ix];

        if (bpm == 0) continue;

        if (max_bpm < 120) {
            segment->secondary_color = GColorIslamicGreen;
            segment->tertiary_color = GColorIcterine;
        } else if (max_bpm >= 120 && max_bpm < 200) {
            segment->secondary_color = GColorIcterine;
            segment->tertiary_color = GColorOrange;
        } else {
            segment->secondary_color = GColorIcterine;
            segment->tertiary_color = GColorRed;
        }

        sum += bpm;
        count++;
        calculate_seg_from_bpm(segment, bpm, min_bpm, max_bpm);
    }

    bpm_data.avg = sum / count;
    bpm_data.min = min_bpm;
    bpm_data.max = max_bpm;
}

void calculate_step_data() {
    for (int i = 0; i < STEP_HOURS; ++i) {
        hourly_step_data.samples[i] = 0;
    }

    time_t end = time(NULL);
    time_t start = end - (LOOKBACK_MINUTES * 60);

    int num_records = health_service_get_minute_history(minute_data, LOOKBACK_MINUTES, &start, &end);

    if (num_records == 0) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Received 0 health records, skipping.");
        return;
    }

    for (int i = num_records - 1; i >= 0; --i) {
        HealthMinuteData data = minute_data[i];
        if (data.is_invalid) continue;
        hourly_step_data.samples[i / 60] += data.steps;
    }

    for (int i = 0; i < STEP_HOURS; ++i) {
        if (hourly_step_data.samples[i] > hourly_step_data.max) hourly_step_data.max = hourly_step_data.samples[i];
    }
}

void plot_step_data(GContext* ctx) {
    GPoint points[STEP_HOURS];

    for (int i = 0; i < STEP_HOURS; ++i) {
        int sample = hourly_step_data.samples[i];
        float pct = ((sample + 0.0f) / hourly_step_data.max);
        int y = SEGMENT_HEIGHT * pct;
        points[i] = GPoint(BAR_X + 5 + (i * BAR_WIDTH) / (STEP_HOURS - 1), BAR_Y + SEGMENT_HEIGHT - y);
    }

    for (int i = 0; i < STEP_HOURS / 2; ++i) {
        GPoint curr = points[i * 2];

        graphics_context_set_stroke_color(ctx, GColorBlack);
        graphics_context_set_fill_color(ctx, GColorLightGray);

        if (i != (STEP_HOURS / 2) - 1) {
            GPoint next = points[(i * 2) + 2];
            graphics_context_set_stroke_width(ctx, 2);
            graphics_draw_line(ctx, curr, next);
        }

        graphics_draw_circle(ctx, curr, 3);
        graphics_fill_circle(ctx, curr, 2);
    }
}

void update_pblview_canvas(Layer* layer, GContext* ctx) {
    enum PblViewDisplayMode display_mode = get_pblview_display_mode();

    if (display_mode == STP) {
        plot_step_data(ctx);
        return;
    }

    int x = 0;
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        struct SegmentData* segment = &display_segs[i];

        int g_h = segment->primary_h;
        int y_h = segment->secondary_h;
        int r_h = segment->tertiary_h;

        graphics_context_set_fill_color(ctx, segment->primary_color);
        GRect g_bar = GRect(BAR_X + 1 + x, BAR_Y + 1, SEGMENT_WIDTH, g_h);
        graphics_fill_rect(ctx, g_bar, 0, GCornerNone);

        graphics_context_set_fill_color(ctx, segment->secondary_color);
        GRect y_bar = GRect(BAR_X + 1 + x, BAR_Y + 1 + g_h, SEGMENT_WIDTH, y_h);
        graphics_fill_rect(ctx, y_bar, 0, GCornerNone);

        graphics_context_set_fill_color(ctx, segment->tertiary_color);
        GRect r_bar = GRect(BAR_X + 1 + x, BAR_Y + 1 + g_h + y_h, SEGMENT_WIDTH, r_h);
        graphics_fill_rect(ctx, r_bar, 0, GCornerNone);

        x += SEGMENT_WIDTH;
    }

    graphics_context_set_stroke_color(ctx, GColorBlack);
    graphics_draw_rect(ctx, GRect(BAR_X, BAR_Y, BAR_WIDTH + 2, SEGMENT_HEIGHT + 2));

    if (display_mode == BPM) {
        snprintf(title_buffer, sizeof(title_buffer), "%d/%d/%d", bpm_data.min, bpm_data.max, bpm_data.avg);
    }
}

void tick_pblview() {
    reset_data();

    text_layer_set_text(metric_text_layer, METRIC_TEXT_STRINGS[get_pblview_display_mode()]);

    switch (get_pblview_display_mode()) {
        case BPM:
            layer_set_hidden(text_layer_get_layer(title_text_layer), 0);
            calculate_bpm_data();
            break;
        case STP:
            layer_set_hidden(text_layer_get_layer(title_text_layer), 1);
            calculate_step_data();
            break;
        default:
            layer_set_hidden(text_layer_get_layer(title_text_layer), 1);
            calculate_random_data();
            break;
    }
}

void load_pblview(Window* window) {
    Layer* window_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(window_layer);

    metric_text_layer = text_layer_create(GRect(12 + 2, 193, 50, 20));
    title_text_layer = text_layer_create(GRect(90, 170, 70, 16));

    init_text_layer(metric_text_layer, METRIC_TEXT_STRINGS[get_pblview_display_mode()], GColorClear, GColorBlack,
                    FONT_KEY_GOTHIC_18_BOLD, GTextAlignmentLeft);
    init_text_layer(title_text_layer, "", GColorClear, GColorBlack, FONT_KEY_GOTHIC_14, GTextAlignmentRight);

    analog_clock_canvas = layer_create(GRect(0, 0, bounds.size.w, bounds.size.h));
    layer_set_update_proc(analog_clock_canvas, update_pblview_canvas);

    text_layer_set_text(title_text_layer, title_buffer);

    layer_add_child(window_layer, analog_clock_canvas);
    layer_add_child(window_layer, text_layer_get_layer(metric_text_layer));
    layer_add_child(window_layer, text_layer_get_layer(title_text_layer));
}

void unload_pblview(Window* window) {
    layer_destroy(analog_clock_canvas);
    text_layer_destroy(metric_text_layer);
    text_layer_destroy(title_text_layer);
}
