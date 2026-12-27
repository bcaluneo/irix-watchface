#include "xclock.h"

#include "../config/settings.h"
#include "../utils.h"
#include "clocks/base-clock.h"

struct ClockStrategy clock_strategies[CLOCK_DISPLAY_MODE_COUNT] = {{.load_clock = digital_load_clock,
                                                                    .unload_clock = digital_unload_clock,
                                                                    .tick_clock = digital_tick_clock,
                                                                    .set_hidden = digital_set_clock_hidden},
                                                                   {.load_clock = analog_load_clock,
                                                                    .unload_clock = analog_unload_clock,
                                                                    .tick_clock = analog_tick_clock,
                                                                    .set_hidden = analog_set_clock_hidden},
                                                                   {.load_clock = calendar_load_clock,
                                                                    .unload_clock = calendar_unload_clock,
                                                                    .tick_clock = calendar_tick_clock,
                                                                    .set_hidden = calendar_set_clock_hidden}};

struct ClockStrategy current_clock_strategy;

void update_xclock_display_mode() {
    struct ClockStrategy next_strategy = clock_strategies[get_clock_display_mode()];
    if (&next_strategy == &current_clock_strategy) {
        return;
    }

    current_clock_strategy.set_hidden(true);
    current_clock_strategy = next_strategy;
    current_clock_strategy.set_hidden(false);
    tick_xclock();
}

void tick_xclock() {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Ticked xclock.");

    time_t now = time(NULL);
    struct tm* local_time = localtime(&now);

    current_clock_strategy.tick_clock(local_time);

    if (is_hourly_chime()) {
        bool time_to_chime = local_time->tm_min == 0;
        bool can_chime = persist_read_bool(MESSAGE_KEY_CAN_CHIME_FLAG);

        APP_LOG(APP_LOG_LEVEL_INFO, "before: can_chime_flag = %d", can_chime);

        if (time_to_chime && can_chime) {
            vibes_double_pulse();
            can_chime = 0;
            APP_LOG(APP_LOG_LEVEL_INFO, "Ringing hourly chime and setting can_chime to false.");
        } else if (!time_to_chime) {
            can_chime = 1;
            APP_LOG(APP_LOG_LEVEL_INFO, "Cleared can_chime flag for next hour.");
        }

        persist_write_bool(MESSAGE_KEY_CAN_CHIME_FLAG, can_chime);
    }
}

void load_xclock(Window* window) {
    Layer* window_layer = window_get_root_layer(window);

    current_clock_strategy = clock_strategies[get_clock_display_mode()];

    for (int i = 0; i < CLOCK_DISPLAY_MODE_COUNT; ++i) {
        struct ClockStrategy strategy = clock_strategies[i];
        strategy.load_clock(window_layer);
        strategy.set_hidden(&strategy != &current_clock_strategy);
    }

    tick_xclock();
    update_xclock_display_mode();
}

void unload_xclock(Window* window) {
    for (int i = 0; i < CLOCK_DISPLAY_MODE_COUNT; ++i) {
        clock_strategies[i].unload_clock();
    }
}
