#include "messaging.h"

#include "../config/settings.h"
#include "../panels/background.h"
#include "../panels/toolchest.h"
#include "../panels/xclock.h"
#include "../panels/pblview.h"

void inbox_received(DictionaryIterator* iter, void* context) {
    Tuple* bg_color = dict_find(iter, MESSAGE_KEY_BG_COLOR);
    Tuple* clock_hands_color = dict_find(iter, MESSAGE_KEY_CLOCK_HANDS_COLOR);
    Tuple* xclock_disp_mode = dict_find(iter, MESSAGE_KEY_XCLOCK_MODE);
    Tuple* pblview_disp_mode = dict_find(iter, MESSAGE_KEY_PBLVIEW_MODE);
    Tuple* hourly_chime = dict_find(iter, MESSAGE_KEY_HOURLY_CHIME);

    if (hourly_chime) {
        set_hourly_chime(hourly_chime->value->int32);
        APP_LOG(APP_LOG_LEVEL_DEBUG, "is_hourly_chime = %d", is_hourly_chime());
    }

    if (pblview_disp_mode) {
        set_pblview_display_mode(atoi(pblview_disp_mode->value->cstring));
        APP_LOG(APP_LOG_LEVEL_DEBUG, "pblview_disp_mode = %d", get_pblview_display_mode());
        tick_toolchest();
    }

    if (bg_color) {
        set_bg_color(GColorFromHEX(bg_color->value->int32));
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Updated bg_color to %d.", get_bg_color());
    }

    if (clock_hands_color) {
        set_clock_hands_color(GColorFromHEX(clock_hands_color->value->int32));
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Updated clock_hands_color to %d.",
                get_clock_hands_color());
    }

    if (xclock_disp_mode) {
        set_clock_display_mode(atoi(xclock_disp_mode->value->cstring));
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Updated clock_display_mode to %d.",
                get_clock_display_mode());
    }

    set_toolchest_hidden(get_clock_display_mode() == CALENDAR);

    tick_pblview();
    redraw_bg();
    update_clock_bg();
    update_xclock_display_mode();
    light_enable_interaction();

    save_settings();
}

void inbox_dropped(AppMessageResult reason, void* context) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped. Reason: %d", (int)reason);
}
