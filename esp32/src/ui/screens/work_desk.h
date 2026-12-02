#pragma once

#include <lvgl.h>

namespace WorkDesk {
lv_obj_t* createHome();
void updateHome(bool connected);
lv_obj_t* createSessions(void (*stepPage)(int));
lv_obj_t* createTimer();
lv_obj_t* createResources();
lv_obj_t* createWeather();
lv_obj_t* createPorts();
void updateResources(bool connected);
void updateWeather(bool connected);
void updatePorts(bool connected);
void updateSessions(bool connected);
void browseSessions(int delta);
void enterSessionsByWheel(int direction);
void cancelSessionTap();
void updateTimer(uint32_t now);
void initWheel();
int readWheel();
}
