#pragma once

#include <lvgl.h>

namespace WorkDesk {
lv_obj_t* createHome();
void updateHome(bool connected);
lv_obj_t* createSessions();
lv_obj_t* createTimer();
lv_obj_t* createResources();
lv_obj_t* createWeather();
lv_obj_t* createPorts();
lv_obj_t* createUsage();
void updateUsage(bool connected);
void updateResources(bool connected);
void updateWeather(bool connected);
void updatePorts(bool connected);
int updateSessions(bool connected, int wheelDelta = 0);
void enterSessionsByWheel(int direction);
void updateTimer(uint32_t now);
void initWheel();
int readWheel();
void initBatteryIndicator();
}
