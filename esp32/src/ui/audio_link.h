#pragma once

#include <lvgl.h>

namespace AudioLink {
void init();
void poll();
lv_obj_t* createScreen();
void update();
}
