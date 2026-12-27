#include "settings.h"

#define SETTINGS_KEY_V1 1
#define SETTINGS_KEY_V2 2

static struct Settings settings;

bool is_hourly_chime() { return settings.is_hourly_chime; }

GColor get_bg_color() { return settings.bg_color; }

GColor get_clock_hands_color() { return settings.clock_hands_color; }

enum ClockDisplayMode get_clock_display_mode() { return settings.clock_display_mode; }

enum PblViewDisplayMode get_pblview_display_mode() { return settings.pblview_display_mode; }

void set_bg_color(GColor color) { settings.bg_color = color; }

void set_clock_hands_color(GColor color) { settings.clock_hands_color = color; }

void set_clock_display_mode(enum ClockDisplayMode mode) { settings.clock_display_mode = mode; }

void set_pblview_display_mode(enum PblViewDisplayMode pblview_display_mode) {
    settings.pblview_display_mode = pblview_display_mode;
}

void set_hourly_chime(bool is_hourly_chime) { settings.is_hourly_chime = is_hourly_chime; }

void load_settings() {
    settings.bg_color = GColorVividCerulean;
    settings.clock_hands_color = GColorVividCerulean;
    settings.clock_display_mode = ANALOG;
    settings.pblview_display_mode = RNG;
    settings.is_hourly_chime = 1;

    if (persist_read_data(SETTINGS_KEY_V2, &settings, sizeof(settings)) == E_DOES_NOT_EXIST) {
        if (persist_read_data(SETTINGS_KEY_V1, &settings, sizeof(settings)) != E_DOES_NOT_EXIST) {
            APP_LOG(APP_LOG_LEVEL_DEBUG, "Migrating v1 configuration to v2.");
            settings.clock_display_mode = settings.clock_display_mode == 1 ? DIGITAL : ANALOG;
            save_settings();
            persist_delete(SETTINGS_KEY_V1);
        }
    }

    APP_LOG(APP_LOG_LEVEL_DEBUG, "Copied settings from memory.");
    APP_LOG(APP_LOG_LEVEL_DEBUG, "setting: bg_color = %d", settings.bg_color);
    APP_LOG(APP_LOG_LEVEL_DEBUG, "setting: clock_hands_color = %d", settings.clock_hands_color);
    APP_LOG(APP_LOG_LEVEL_DEBUG, "setting: clock_display_mode = %d", settings.clock_display_mode);
    APP_LOG(APP_LOG_LEVEL_DEBUG, "setting: pblview_display_mode = %d", settings.pblview_display_mode);
}

void save_settings() {
    int bytes = persist_write_data(SETTINGS_KEY_V2, &settings, sizeof(settings));
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Wrote %d bytes to memory for settings.", bytes);
}
