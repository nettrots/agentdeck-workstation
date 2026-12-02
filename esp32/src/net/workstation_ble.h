#pragma once

#include <stdint.h>

namespace Net {
void workstationBlePoll();
void workstationBleToggle();
void workstationBleForget();
bool workstationBleEnabled();
bool workstationBleConnected();
int32_t workstationBlePin();
void workstationBleSend(const char* json);
}
