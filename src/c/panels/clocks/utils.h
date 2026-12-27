#include <pebble.h>

#ifndef CLOCK_UTILS_H
#define CLOCK_UTILS_H

void fill_clock_buffer(struct tm* local_time, char* clock_buffer, int buffer_size);
void fill_date_buffer(struct tm* local_time, char* date_buffer, int buffer_size, char* date_format);

#endif
