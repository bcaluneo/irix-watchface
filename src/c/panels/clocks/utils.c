#include "utils.h"

void fill_clock_buffer(struct tm* local_time, char* clock_buffer, int buffer_size) {
    int local_hour = local_time->tm_hour % 12;
    if (local_hour == 0) local_hour = 12;

    if (clock_is_24h_style()) {
        strftime(clock_buffer, buffer_size, "%H:%M ", local_time);
    } else {
        memset(clock_buffer, 0, buffer_size);

        char hour_tmp[8], minutes_tmp[8];
        snprintf(hour_tmp, sizeof(hour_tmp), "%d", local_hour);
        strftime(minutes_tmp, sizeof(minutes_tmp), ":%M %p ", local_time);

        strcat(clock_buffer, hour_tmp);
        strcat(clock_buffer, minutes_tmp);
    }
}

void fill_date_buffer(struct tm* local_time, char* date_buffer, int buffer_size, char* date_format) {
    strftime(date_buffer, buffer_size, date_format, local_time);
}
