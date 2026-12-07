#include "monitor.h"

#include <dxgi1_4.h>
#include <pdh.h>
#include <pdhmsg.h>

#include <cwchar>
#include <map>
#include <unordered_map>

namespace {

PDH_HQUERY g_query = nullptr;
PDH_HCOUNTER g_cDiskTime = nullptr;
PDH_HCOUNTER g_cDiskRead = nullptr;
PDH_HCOUNTER g_cDiskWrite = nullptr;
PDH_HCOUNTER g_cNetRecv = nullptr;
PDH_HCOUNTER g_cNetSent = nullptr;
PDH_HCOUNTER g_cGpuEng = nullptr;
bool g_pdhReady = false;
bool g_pdhPrimed = false;

uint64_t FileTimeToU64(const FILETIME& ft) {
    return (static_cast<uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

int SampleCpuPct() {
    static uint64_t prevIdle = 0;
    static uint64_t prevKernel = 0;
    static uint64_t prevUser = 0;

    FILETIME ftIdle{}, ftKernel{}, ftUser{};
    if (!GetSystemTimes(&ftIdle, &ftKernel, &ftUser)) return 0;

    uint64_t idle = FileTimeToU64(ftIdle);
    uint64_t kernel = FileTimeToU64(ftKernel);
    uint64_t user = FileTimeToU64(ftUser);

    int pct = 0;
    if (prevKernel != 0 || prevUser != 0) {
        uint64_t dIdle = idle - prevIdle;
        uint64_t dTotal = (kernel - prevKernel) + (user - prevUser);
        if (dTotal > 0) {
            pct = static_cast<int>(((dTotal - dIdle) * 100ULL) / dTotal);
            if (pct < 0) pct = 0;
            if (pct > 100) pct = 100;
        }
    }
    prevIdle = idle;
    prevKernel = kernel;
    prevUser = user;
    return pct;
}

double ReadScalarCounter(PDH_HCOUNTER counter) {
    if (!counter) return 0.0;
    PDH_FMT_COUNTERVALUE val{};
    if (PdhGetFormattedCounterValue(counter, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
                                    nullptr, &val) == ERROR_SUCCESS) {
        return val.doubleValue < 0.0 ? 0.0 : val.doubleValue;
    }
    return 0.0;
}

double SumWildcardCounter(PDH_HCOUNTER counter) {
    if (!counter) return 0.0;
    DWORD bufSize = 0;
    DWORD itemCount = 0;
    PDH_STATUS st = PdhGetFormattedCounterArrayW(
        counter, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &bufSize, &itemCount, nullptr);
    if (st != static_cast<PDH_STATUS>(PDH_MORE_DATA) || bufSize == 0) return 0.0;

    std::vector<uint8_t> buf(bufSize);
    auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
    if (PdhGetFormattedCounterArrayW(
            counter, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &bufSize, &itemCount, items) != ERROR_SUCCESS) {
        return 0.0;
    }

    double total = 0.0;
    for (DWORD i = 0; i < itemCount; ++i) {
        if (items[i].FmtValue.CStatus == ERROR_SUCCESS && items[i].FmtValue.doubleValue > 0.0) {
            total += items[i].FmtValue.doubleValue;
        }
    }
    return total;
}

std::wstring FormatLuidTag(LUID luid) {
    wchar_t buf[64] = {};
    wsprintfW(buf, L"luid_0x%08x_0x%08x",
              static_cast<unsigned int>(luid.HighPart),
              static_cast<unsigned int>(luid.LowPart));
    return buf;
}

// Sums utilization per engine (3D, Copy, VideoDecode, etc.) for each LUID and takes the max,
// matching Windows Task Manager behavior.
void FillGpuUsageFromPdh(std::vector<GpuInfo>& gpus) {
    if (!g_cGpuEng || gpus.empty()) return;

    DWORD bufSize = 0;
    DWORD itemCount = 0;
    PDH_STATUS st = PdhGetFormattedCounterArrayW(
        g_cGpuEng, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &bufSize, &itemCount, nullptr);
    if (st != static_cast<PDH_STATUS>(PDH_MORE_DATA) || bufSize == 0) return;

    std::vector<uint8_t> buf(bufSize);
    auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
    if (PdhGetFormattedCounterArrayW(
            g_cGpuEng, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &bufSize, &itemCount, items) != ERROR_SUCCESS) {
        return;
    }

    // [gpuIndex][engtype] -> sum of utilization for that engine
    std::vector<std::map<std::wstring, double>> perGpuEngine(gpus.size());
    std::vector<std::wstring> luidTags(gpus.size());
    for (size_t g = 0; g < gpus.size(); ++g) {
        luidTags[g] = FormatLuidTag(gpus[g].luid);
    }

    for (DWORD i = 0; i < itemCount; ++i) {
        if (items[i].FmtValue.CStatus != ERROR_SUCCESS) continue;
        double val = items[i].FmtValue.doubleValue;
        if (val <= 0.0 || !items[i].szName) continue;

        std::wstring inst = ToLowerAscii(items[i].szName);
        for (size_t g = 0; g < gpus.size(); ++g) {
            if (inst.find(luidTags[g]) != std::wstring::npos) {
                std::wstring eng = L"3d";
                size_t pos = inst.find(L"engtype_");
                if (pos != std::wstring::npos) {
                    eng = inst.substr(pos + 8);
                }
                perGpuEngine[g][eng] += val;
                break;
            }
        }
    }

    for (size_t g = 0; g < gpus.size(); ++g) {
        double maxEng = 0.0;
        for (const auto& kv : perGpuEngine[g]) {
            if (kv.second > maxEng) maxEng = kv.second;
        }
        int pct = static_cast<int>(maxEng + 0.5);
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
        gpus[g].usagePct = pct;
    }
}

std::vector<GpuInfo> QueryDxgiGpus() {
    std::vector<GpuInfo> out;
    IDXGIFactory1* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || !factory) {
        return out;
    }

    IDXGIAdapter1* adapter = nullptr;
    for (UINT idx = 0; factory->EnumAdapters1(idx, &adapter) != DXGI_ERROR_NOT_FOUND; ++idx) {
        DXGI_ADAPTER_DESC1 desc{};
        if (SUCCEEDED(adapter->GetDesc1(&desc))) {
            if (!(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
                GpuInfo info{};
                info.present = true;
                info.index = static_cast<int>(out.size());
                info.name = desc.Description;
                info.luid = desc.AdapterLuid;
                info.vramTotalMb = desc.DedicatedVideoMemory / (1024ULL * 1024ULL);

                IDXGIAdapter3* adapter3 = nullptr;
                if (SUCCEEDED(adapter->QueryInterface(__uuidof(IDXGIAdapter3),
                                                    reinterpret_cast<void**>(&adapter3))) && adapter3) {
                    DXGI_QUERY_VIDEO_MEMORY_INFO memInfo{};
                    if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(
                            0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memInfo))) {
                        info.vramUsedMb = memInfo.CurrentUsage / (1024ULL * 1024ULL);
                    }
                    adapter3->Release();
                }

                out.push_back(info);
            }
        }
        adapter->Release();
        if (out.size() >= 2) break;  // GPU 0 and GPU 1
    }

    factory->Release();
    return out;
}

void SampleProcesses(std::vector<ProcessGroup>& groups, int& totalCount) {
    groups.clear();
    totalCount = 0;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return;

    std::unordered_map<std::wstring, size_t> indexByName;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snapshot, &entry)) {
        do {
            DWORD pid = entry.th32ProcessID;
            if (pid == 0) continue;
            ++totalCount;

            uint64_t ramKb = 0;
            HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (proc) {
                PROCESS_MEMORY_COUNTERS pmc{};
                pmc.cb = sizeof(pmc);
                if (GetProcessMemoryInfo(proc, &pmc, sizeof(pmc))) {
                    ramKb = pmc.WorkingSetSize / 1024ULL;
                }
                CloseHandle(proc);
            }

            DWORD sessionId = 0;
            ProcessIdToSessionId(pid, &sessionId);

            std::wstring exeName = entry.szExeFile;
            std::wstring lower = ToLowerAscii(exeName);

            auto it = indexByName.find(lower);
            if (it == indexByName.end()) {
                ProcessGroup grp{};
                grp.name = exeName;
                grp.lowerName = lower;
                grp.totalRamKb = ramKb;
                grp.instances.push_back({pid, sessionId, ramKb});
                indexByName[lower] = groups.size();
                groups.push_back(std::move(grp));
            } else {
                ProcessGroup& grp = groups[it->second];
                grp.totalRamKb += ramKb;
                grp.instances.push_back({pid, sessionId, ramKb});
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);

    std::sort(groups.begin(), groups.end(), [](const ProcessGroup& a, const ProcessGroup& b) {
        if (a.totalRamKb != b.totalRamKb) return a.totalRamKb > b.totalRamKb;
        return a.lowerName < b.lowerName;
    });
    for (ProcessGroup& grp : groups) {
        std::sort(grp.instances.begin(), grp.instances.end(),
                  [](const ProcessInstance& a, const ProcessInstance& b) {
                      return a.ramKb > b.ramKb;
                  });
    }
}

}  // namespace

void InitMonitor() {
    if (g_pdhReady) return;
    if (PdhOpenQueryW(nullptr, 0, &g_query) != ERROR_SUCCESS) {
        g_query = nullptr;
        return;
    }

    PdhAddEnglishCounterW(g_query, L"\\PhysicalDisk(_Total)\\% Disk Time", 0, &g_cDiskTime);
    PdhAddEnglishCounterW(g_query, L"\\PhysicalDisk(_Total)\\Disk Read Bytes/sec", 0, &g_cDiskRead);
    PdhAddEnglishCounterW(g_query, L"\\PhysicalDisk(_Total)\\Disk Write Bytes/sec", 0, &g_cDiskWrite);
    PdhAddEnglishCounterW(g_query, L"\\Network Interface(*)\\Bytes Received/sec", 0, &g_cNetRecv);
    PdhAddEnglishCounterW(g_query, L"\\Network Interface(*)\\Bytes Sent/sec", 0, &g_cNetSent);
    PdhAddEnglishCounterW(g_query, L"\\GPU Engine(*)\\Utilization Percentage", 0, &g_cGpuEng);

    PdhCollectQueryData(g_query);
    g_pdhReady = true;
    g_pdhPrimed = false;
}

void ShutdownMonitor() {
    if (g_query) {
        PdhCloseQuery(g_query);
        g_query = nullptr;
    }
    g_cDiskTime = nullptr;
    g_cDiskRead = nullptr;
    g_cDiskWrite = nullptr;
    g_cNetRecv = nullptr;
    g_cNetSent = nullptr;
    g_cGpuEng = nullptr;
    g_pdhReady = false;
    g_pdhPrimed = false;
}

MonitorSnapshot SampleMonitor(bool includeProcesses) {
    MonitorSnapshot snap{};

    snap.cpuPct = SampleCpuPct();

    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        snap.ramTotalMb = mem.ullTotalPhys / (1024ULL * 1024ULL);
        uint64_t availMb = mem.ullAvailPhys / (1024ULL * 1024ULL);
        snap.ramUsedMb = (snap.ramTotalMb > availMb) ? (snap.ramTotalMb - availMb) : 0;
        snap.ramPct = static_cast<int>(mem.dwMemoryLoad);
    }

    snap.gpus = QueryDxgiGpus();

    if (!g_pdhReady) {
        InitMonitor();
    }
    if (g_pdhReady && g_query) {
        PdhCollectQueryData(g_query);
        if (g_pdhPrimed) {
            int diskPct = static_cast<int>(ReadScalarCounter(g_cDiskTime) + 0.5);
            if (diskPct > 100) diskPct = 100;
            snap.diskPct = diskPct;
            snap.diskReadMBs = ReadScalarCounter(g_cDiskRead) / (1024.0 * 1024.0);
            snap.diskWriteMBs = ReadScalarCounter(g_cDiskWrite) / (1024.0 * 1024.0);

            snap.netDownKBs = SumWildcardCounter(g_cNetRecv) / 1024.0;
            snap.netUpKBs = SumWildcardCounter(g_cNetSent) / 1024.0;

            FillGpuUsageFromPdh(snap.gpus);
        }
        g_pdhPrimed = true;
    }

    if (includeProcesses) {
        SampleProcesses(snap.processes, snap.totalProcessCount);
    }

    return snap;
}
