#include <pebble.h>

#ifndef SETTINGS_H
#define SETTINGS_H

enum ClockDisplayMode {
    DIGITAL, ANALOG, CALENDAR, CLOCK_DISPLAY_MODE_COUNT
};

enum PblViewDisplayMode {
    RNG, BPM, STP
};

struct Settings {
    GColor bg_color, clock_hands_color;
    enum ClockDisplayMode clock_display_mode;
    enum PblViewDisplayMode pblview_display_mode;
    bool is_hourly_chime;
};

bool is_hourly_chime();
GColor get_bg_color();
GColor get_clock_hands_color();
enum ClockDisplayMode get_clock_display_mode();
enum PblViewDisplayMode get_pblview_display_mode();

void set_hourly_chime(bool is_hourly_chime);
void set_bg_color(GColor color);
void set_clock_hands_color(GColor color);
void set_clock_display_mode(enum ClockDisplayMode clock_display_mode);
void set_pblview_display_mode(enum PblViewDisplayMode pblview_display_mode);

void load_settings();
void save_settings();

#endif
