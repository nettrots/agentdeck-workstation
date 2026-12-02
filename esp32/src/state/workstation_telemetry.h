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

struct UsageLine {
    char provider[20];
    char account[12];
    char spanName[4];
    char sessionName[4];
    int session;
    int span;
    uint32_t resetSec;
};

struct UsageBoard {
    UsageLine lines[5];
    uint8_t count;
    uint32_t receivedAt;
};

// Both writer and reader hold the shared agent state lock.
extern WorkstationTelemetry g_workstationTelemetry;
extern UsageBoard g_usage;
