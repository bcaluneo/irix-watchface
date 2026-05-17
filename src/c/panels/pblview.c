#include "pblview.h"

#include "../config/settings.h"

struct SegmentData {
    signed g_h, y_h, r_h;
};

#define BAR_WIDTH 135
#define BAR_X 48
#define BAR_Y 200

#define SEGMENT_HEIGHT 10
#define SEGMENT_WIDTH 3
#define SEGMENT_COUNT BAR_WIDTH / SEGMENT_WIDTH

#define LOOKBACK_MINUTES 720
static HealthMinuteData minute_data[LOOKBACK_MINUTES];

static Layer* canvas;
static TextLayer *metric_text_layer, *title_text_layer;

static char title_buffer[32];

static struct SegmentData display_segs[SEGMENT_COUNT];

void populate_seg_from_bpm_sample(struct SegmentData* seg, int bpm, int min_bpm,
                                  int max_bpm) {
    int normalized_pct = (bpm - min_bpm) * 100 / (max_bpm - min_bpm);

    if (normalized_pct < 0) normalized_pct = 0;
    if (normalized_pct > 100) normalized_pct = 100;

    if (normalized_pct <= 50) {
        seg->y_h = normalized_pct * SEGMENT_HEIGHT / 50;
        seg->g_h = SEGMENT_HEIGHT - seg->y_h;
        seg->r_h = 0;
    } else {
        seg->r_h = (normalized_pct - 50) * SEGMENT_HEIGHT / 50;
        seg->y_h = SEGMENT_HEIGHT - seg->r_h;
        seg->g_h = 0;
    }

    APP_LOG(APP_LOG_LEVEL_DEBUG,
            "sample = %d, normalized_pct = %d, g=%d,y=%d,r=%d", bpm,
            normalized_pct, seg->g_h, seg->y_h, seg->r_h);
}

void reset_display_segs() {
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        display_segs[i].g_h = 0;
        display_segs[i].y_h = 0;
        display_segs[i].r_h = 0;
    }
}

void populate_display_segs_randomly() {
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        int g_h = (rand() % SEGMENT_HEIGHT) + 1;
        int y_h = g_h < 10 ? (rand() % (SEGMENT_HEIGHT - g_h)) + 1 : 0;
        int r_h = (g_h + y_h) < 10 ? SEGMENT_HEIGHT - g_h - y_h : 0;

        display_segs[i].g_h = g_h;
        display_segs[i].y_h = y_h;
        display_segs[i].r_h = r_h;
    }
}

void populate_display_segs_from_bpm() {
    time_t end = time(NULL);
    time_t start = end - (LOOKBACK_MINUTES * 60);

    int num_records = health_service_get_minute_history(
        minute_data, LOOKBACK_MINUTES, &start, &end);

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
        APP_LOG(APP_LOG_LEVEL_INFO,
                "Received 0 valid health records, skipping.");
        return;
    }

    int first_non_zero_ix = 0;
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        if (samples[i] > 0) {
            first_non_zero_ix = i;
            break;
        }
    }

    int *effective_samples = NULL;
    int effective_length = SEGMENT_COUNT;

    // Skip over any 0 elements in the sample array without needing to reverse it.
    if (first_non_zero_ix > 0) {
        effective_samples = &samples[first_non_zero_ix];
        effective_length = SEGMENT_COUNT - first_non_zero_ix;
    }

    APP_LOG(APP_LOG_LEVEL_INFO, "Filled %d records, min_bpm = %d, max_bpm = %d",
            filled, min_bpm, max_bpm);

    int sum = 0;
    int count = 0;

    for (int i = 0; i < effective_length; ++i) {
        struct SegmentData* segment = &display_segs[i];
        int ix = effective_length - 1 - i; // Reverse the order we render so oldest records are first.
        int bpm = effective_samples ? effective_samples[ix] : samples[ix];

        if (bpm == 0) continue;

        sum += bpm;
        count++;
        populate_seg_from_bpm_sample(segment, bpm, min_bpm, max_bpm);
    }

    int avg = sum / count;
    snprintf(title_buffer, sizeof(title_buffer), "(%d/%d/%d)", min_bpm, max_bpm,
             avg);
    text_layer_set_text(title_text_layer, title_buffer);
}

void update_pblview_canvas(Layer* layer, GContext* ctx) {
    graphics_context_set_stroke_color(ctx, GColorBlack);
    graphics_draw_rect(ctx,
                       GRect(BAR_X, BAR_Y, BAR_WIDTH + 2, SEGMENT_HEIGHT + 2));

    int x = 0;
    for (int i = 0; i < SEGMENT_COUNT; ++i) {
        struct SegmentData* segment = &display_segs[i];

        int g_h = segment->g_h;
        int y_h = segment->y_h;
        int r_h = segment->r_h;

        graphics_context_set_fill_color(ctx, GColorIslamicGreen);
        GRect g_bar = GRect(BAR_X + 1 + x, BAR_Y + 1, SEGMENT_WIDTH, g_h);
        graphics_fill_rect(ctx, g_bar, 0, GCornerNone);

        graphics_context_set_fill_color(ctx, GColorIcterine);
        GRect y_bar = GRect(BAR_X + 1 + x, BAR_Y + 1 + g_h, SEGMENT_WIDTH, y_h);
        graphics_fill_rect(ctx, y_bar, 0, GCornerNone);

        graphics_context_set_fill_color(ctx, GColorRed);
        GRect r_bar =
            GRect(BAR_X + 1 + x, BAR_Y + 1 + g_h + y_h, SEGMENT_WIDTH, r_h);
        graphics_fill_rect(ctx, r_bar, 0, GCornerNone);

        x += SEGMENT_WIDTH;
    }
}

void tick_pblview() {
    switch (get_pblview_display_mode()) {
        case BPM:
            text_layer_set_text(metric_text_layer, "BPM");
            layer_set_hidden(text_layer_get_layer(title_text_layer), 0);
            populate_display_segs_from_bpm();
            break;
        default:
            text_layer_set_text(metric_text_layer, "RNG");
            layer_set_hidden(text_layer_get_layer(title_text_layer), 1);
            populate_display_segs_randomly();
            break;
    }
}

void load_pblview(Window* window) {
    Layer* window_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(window_layer);

    metric_text_layer = text_layer_create(GRect(12 + 2, 193, 50, 20));

    text_layer_set_background_color(metric_text_layer, GColorClear);
    text_layer_set_text_color(metric_text_layer, GColorBlack);
    text_layer_set_font(metric_text_layer,
                        fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
    text_layer_set_text_alignment(metric_text_layer, GTextAlignmentLeft);

    title_text_layer = text_layer_create(GRect(91, 172, 70, 16));
    text_layer_set_text(title_text_layer, "");
    text_layer_set_background_color(title_text_layer, GColorClear);
    text_layer_set_text_color(title_text_layer, GColorBlack);
    text_layer_set_font(title_text_layer,
                        fonts_get_system_font(FONT_KEY_GOTHIC_14));
    text_layer_set_text_alignment(title_text_layer, GTextAlignmentLeft);

    canvas = layer_create(GRect(0, 0, bounds.size.w, bounds.size.h));
    layer_set_update_proc(canvas, update_pblview_canvas);

    switch (get_pblview_display_mode()) {
        case BPM:
            text_layer_set_text(metric_text_layer, "BPM");
            break;
        default:
            text_layer_set_text(metric_text_layer, "RNG");
            break;
    }

    layer_add_child(window_layer, canvas);
    layer_add_child(window_layer, text_layer_get_layer(metric_text_layer));
    layer_add_child(window_layer, text_layer_get_layer(title_text_layer));
}

void unload_pblview(Window* window) {
    layer_destroy(canvas);
    text_layer_destroy(metric_text_layer);
    text_layer_destroy(title_text_layer);
}
