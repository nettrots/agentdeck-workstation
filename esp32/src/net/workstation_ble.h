#pragma once

#include <stdint.h>

namespace Net {
void workstationBleInitialize();
bool workstationBleAvailable();
void workstationBlePoll();
void workstationBleToggle();
void workstationBleSelect(bool enabled);
void workstationBleForget();
bool workstationBleEnabled();
bool workstationBleConnected();
int32_t workstationBlePin();
void workstationBleSend(const char* json);
}
