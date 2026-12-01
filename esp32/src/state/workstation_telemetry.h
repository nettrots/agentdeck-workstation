#pragma once

#include <stdint.h>

struct WorkstationTelemetry {
    int cpu, memory, disk, freeGiB, ports;
    unsigned long sampledAt;
    int temperature, conditions, high, low, rain, weatherAge;
    int localUtcOffsetMinutes;
    int daylight;
    uint32_t receivedAt;
    char city[40];
};

// Both writer and reader hold the shared agent state lock.
extern WorkstationTelemetry g_workstationTelemetry;
