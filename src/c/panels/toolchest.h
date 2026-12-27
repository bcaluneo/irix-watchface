#include <pebble.h>

#ifndef TOOLCHEST_H
#define TOOLCHEST_H

void tick_toolchest();
void load_toolchest(Window* window);
void unload_toolchest(Window* window);
void set_toolchest_hidden(bool hidden);

#endif
