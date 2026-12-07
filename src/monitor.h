#pragma once

#include "common.h"

struct GpuInfo {
    bool present = false;
    int index = 0;
    std::wstring name;
    LUID luid{};
    uint64_t vramUsedMb = 0;
    uint64_t vramTotalMb = 0;
    int usagePct = 0;
};

struct ProcessInstance {
    DWORD pid = 0;
    DWORD sessionId = 0;
    uint64_t ramKb = 0;
};

struct ProcessGroup {
    std::wstring name;
    std::wstring lowerName;
    uint64_t totalRamKb = 0;
    std::vector<ProcessInstance> instances;
};

struct MonitorSnapshot {
    int cpuPct = 0;
    uint64_t ramUsedMb = 0;
    uint64_t ramTotalMb = 0;
    int ramPct = 0;

    int diskPct = 0;
    double diskReadMBs = 0.0;
    double diskWriteMBs = 0.0;

    double netDownKBs = 0.0;
    double netUpKBs = 0.0;

    std::vector<GpuInfo> gpus;
    std::vector<ProcessGroup> processes;
    int totalProcessCount = 0;
};

void InitMonitor();
void ShutdownMonitor();
MonitorSnapshot SampleMonitor(bool includeProcesses);
