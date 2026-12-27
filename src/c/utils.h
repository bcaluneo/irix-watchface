#include <pebble.h>

#ifndef UTILS_H
#define UTILS_H

#define init_text_layer(text_layer, initial_text, bg_color, text_color, font, alignment) \
    text_layer_set_text(text_layer, initial_text);                                       \
    text_layer_set_background_color(text_layer, bg_color);                               \
    text_layer_set_text_color(text_layer, text_color);                                   \
    text_layer_set_font(text_layer, fonts_get_system_font(font));                        \
    text_layer_set_text_alignment(text_layer, alignment);

HealthValue get_health_metric_value(HealthMetric metric);
double my_abs(double val);
double my_sqrt(double val);
void print_float(char* buffer, int buffer_size, float value, int precision);

#endif
