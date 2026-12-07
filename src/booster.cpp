#include "booster.h"
#include "i18n.h"
#include "nt_native.h"

void PostLogLine(HWND hwnd, const std::wstring& text) {
    if (!hwnd) return;
    auto* copy = new std::wstring(text);
    if (!PostMessageW(hwnd, WM_JOB_LINE, 0, reinterpret_cast<LPARAM>(copy))) {
        delete copy;
    }
}

namespace {

bool IsProtectedProcess(const std::wstring& lowerName) {
    static const wchar_t* const kProtected[] = {
        L"system",
        L"idle",
        L"registry",
        L"memcompression",
        L"smss.exe",
        L"csrss.exe",
        L"wininit.exe",
        L"winlogon.exe",
        L"services.exe",
        L"lsass.exe",
        L"lsaiso.exe",
        L"svchost.exe",
        L"fontdrvhost.exe",
        L"dwm.exe",
        L"conhost.exe",
        L"audiodg.exe",
        L"sppsvc.exe",
        L"trustedinstaller.exe",
        L"ctfmon.exe",
        L"sihost.exe",
        L"taskhostw.exe",
        L"textinputhost.exe",
        L"shellexperiencehost.exe",
        L"startmenuexperiencehost.exe",
        L"runtimebroker.exe",
        L"dllhost.exe",
        L"dashost.exe",
        L"wlanext.exe",
        L"securityhealthservice.exe",
        L"securityhealthsystray.exe",
        L"msmpeng.exe",
        L"nissrv.exe",
        L"wmiprvse.exe",
        L"scarlettplus.exe"
    };

    for (const wchar_t* item : kProtected) {
        if (lowerName == item) return true;
    }

    for (const std::wstring& custom : g_cfg.whitelist) {
        if (ToLowerAscii(custom) == lowerName) return true;
    }
    return false;
}

bool CloseExplorerCleanly() {
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (!tray) return false;

    DWORD explorerPid = 0;
    GetWindowThreadProcessId(tray, &explorerPid);

    // 0x5B4 = internal Windows command to close Explorer without Winlogon auto-respawn.
    PostMessageW(tray, 0x5B4, 0, 0);

    if (explorerPid != 0) {
        HANDLE proc = OpenProcess(SYNCHRONIZE, FALSE, explorerPid);
        if (proc) {
            WaitForSingleObject(proc, 1500);
            CloseHandle(proc);
        }
    } else {
        Sleep(500);
    }
    return true;
}

int KillProcesses(bool includeExplorer,
                  std::vector<std::wstring>& userApps,
                  bool& explorerKilled) {
    explorerKilled = false;

    if (includeExplorer) {
        if (CloseExplorerCleanly()) {
            explorerKilled = true;
        }
    }

    DWORD myPid = GetCurrentProcessId();
    DWORD mySession = 0;
    ProcessIdToSessionId(myPid, &mySession);

    static auto isCritical = reinterpret_cast<nt::PFN_IsProcessCritical>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsProcessCritical"));

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    int killed = 0;

    if (Process32FirstW(snapshot, &entry)) {
        do {
            DWORD pid = entry.th32ProcessID;
            if (pid == 0 || pid == 4 || pid == myPid) continue;

            std::wstring name = ToLowerAscii(entry.szExeFile);
            bool isExplorer = (name == L"explorer.exe");
            if (isExplorer && !includeExplorer) continue;
            if (IsProtectedProcess(name)) continue;

            // Services run in Session 0: never terminate them via TerminateProcess.
            DWORD session = 0;
            if (ProcessIdToSessionId(pid, &session) && session != mySession) continue;

            HANDLE proc = OpenProcess(
                PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE,
                FALSE, pid);
            if (!proc) continue;

            BOOL critical = FALSE;
            if (isCritical && isCritical(proc, &critical) && critical) {
                CloseHandle(proc);
                continue;
            }

            wchar_t path[MAX_PATH * 2] = {};
            DWORD pathLen = MAX_PATH * 2;
            QueryFullProcessImageNameW(proc, 0, path, &pathLen);

            if (TerminateProcess(proc, 0)) {
                ++killed;
                if (isExplorer) explorerKilled = true;
                if (!isExplorer && path[0] && IsUserAppPath(path)) {
                    AppendUnique(userApps, std::wstring(path));
                }
            }
            CloseHandle(proc);
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return killed;
}

int TrimWorkingSets() {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    int trimmed = 0;

    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (entry.th32ProcessID == 0 || entry.th32ProcessID == 4) continue;
            HANDLE proc = OpenProcess(
                PROCESS_QUERY_INFORMATION | PROCESS_SET_QUOTA,
                FALSE, entry.th32ProcessID);
            if (!proc) continue;
            if (EmptyWorkingSet(proc)) ++trimmed;
            CloseHandle(proc);
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return trimmed;
}

const wchar_t* const kServices[] = {
    L"SysMain",            // Superfetch / memory cache
    L"WSearch",            // Windows Search indexing
    L"Spooler",            // Print spooler
    L"wuauserv",           // Windows Update
    L"BITS",               // Background Intelligent Transfer Service
    L"DoSvc",              // Delivery Optimization
    L"DiagTrack",          // Connected User Experiences and Telemetry
    L"dmwappushservice",   // WAP Push message routing
    L"WerSvc",             // Windows Error Reporting
    L"PcaSvc",             // Program Compatibility Assistant
    L"TrkWks",             // Distributed Link Tracking Client
    L"RemoteRegistry",     // Remote Registry
    L"MapsBroker",         // Downloaded Maps Manager
    L"WMPNetworkSvc",      // Windows Media Player Network Sharing
    L"XblAuthManager",     // Xbox Live Auth Manager
    L"XblGameSave",        // Xbox Live Game Save
    L"XboxNetApiSvc",      // Xbox Live Networking Service
    L"XboxGipSvc",         // Xbox Accessory Management Service
    L"PhoneSvc",           // Phone Service
    L"RetailDemo"          // Retail Demo Service
};

int StopNonEssentialServices(std::vector<std::wstring>& stopped) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) return 0;

    int count = 0;
    for (const wchar_t* svcName : kServices) {
        SC_HANDLE svc = OpenServiceW(scm, svcName,
                                     SERVICE_STOP | SERVICE_QUERY_STATUS | SERVICE_START);
        if (!svc) continue;

        SERVICE_STATUS status{};
        if (QueryServiceStatus(svc, &status) && status.dwCurrentState == SERVICE_RUNNING) {
            if (ControlService(svc, SERVICE_CONTROL_STOP, &status)) {
                AppendUnique(stopped, svcName);
                ++count;
                for (int poll = 0; poll < 20; ++poll) {
                    SERVICE_STATUS now{};
                    if (!QueryServiceStatus(svc, &now)) break;
                    if (now.dwCurrentState == SERVICE_STOPPED) break;
                    Sleep(50);
                }
            }
        }
        CloseServiceHandle(svc);
    }

    CloseServiceHandle(scm);
    return count;
}

int StartServicesList(const std::vector<std::wstring>& list) {
    if (list.empty()) return 0;
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) return 0;

    int started = 0;
    for (const std::wstring& name : list) {
        SC_HANDLE svc = OpenServiceW(scm, name.c_str(),
                                     SERVICE_START | SERVICE_QUERY_STATUS);
        if (!svc) continue;
        if (StartServiceW(svc, 0, nullptr) || GetLastError() == ERROR_SERVICE_ALREADY_RUNNING) {
            ++started;
        }
        CloseServiceHandle(svc);
    }

    CloseServiceHandle(scm);
    return started;
}

std::wstring GetActivePowerGuid() {
    GUID* guid = nullptr;
    std::wstring result;
    if (PowerGetActiveScheme(nullptr, &guid) == ERROR_SUCCESS && guid) {
        wchar_t buffer[64] = {};
        if (StringFromGUID2(*guid, buffer, 64) > 0) result = buffer;
        LocalFree(guid);
    }
    return result;
}

bool SetPowerGuid(const std::wstring& value) {
    if (value.empty()) return false;
    GUID guid{};
    if (FAILED(CLSIDFromString(value.c_str(), &guid))) return false;
    return PowerSetActiveScheme(nullptr, &guid) == ERROR_SUCCESS;
}

bool DisableAnimations(int& outPrevMinAnimate) {
    ANIMATIONINFO ai{};
    ai.cbSize = sizeof(ai);
    if (!SystemParametersInfoW(SPI_GETANIMATION, sizeof(ai), &ai, 0)) {
        return false;
    }
    outPrevMinAnimate = ai.iMinAnimate;
    if (ai.iMinAnimate == 0) return true;

    ai.iMinAnimate = 0;
    return SystemParametersInfoW(SPI_SETANIMATION, sizeof(ai), &ai, SPIF_SENDCHANGE) != FALSE;
}

void RestoreAnimations(int prevMinAnimate) {
    ANIMATIONINFO ai{};
    ai.cbSize = sizeof(ai);
    ai.iMinAnimate = prevMinAnimate;
    SystemParametersInfoW(SPI_SETANIMATION, sizeof(ai), &ai, SPIF_SENDCHANGE);
}

int ReopenAppsList(const std::vector<std::wstring>& apps) {
    int opened = 0;
    for (const std::wstring& exe : apps) {
        if (!FileExists(exe)) continue;
        std::wstring dir = DirOf(exe);
        HINSTANCE result = ShellExecuteW(
            nullptr, L"open", exe.c_str(), nullptr,
            dir.empty() ? nullptr : dir.c_str(), SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(result) > 32) ++opened;
    }
    return opened;
}

uint64_t FileTimeToUInt64(const FILETIME& ft) {
    return (static_cast<uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

}  // namespace

void DoBoost(HWND hwnd) {
    using namespace i18n;
    PostLogLine(hwnd, Tr(STR_BOOST_START));

    MEMORYSTATUSEX before{};
    before.dwLength = sizeof(before);
    GlobalMemoryStatusEx(&before);

    // Preserve original state if Boost is triggered more than once.
    BoostState st = LoadState();
    const bool alreadyActive = st.active;
    st.active = true;

    if (g_cfg.powerPlan) {
        if (!alreadyActive || st.powerGuid.empty()) {
            st.powerGuid = GetActivePowerGuid();
        }
        bool ok = SetPowerGuid(kPlanUltimate);
        if (!ok) ok = SetPowerGuid(kPlanHigh);
        PostLogLine(hwnd, Tr(ok ? STR_BOOST_POWER_OK : STR_BOOST_POWER_FAIL));
    }

    if (g_cfg.disableAnimations) {
        int prevAnim = 1;
        if (DisableAnimations(prevAnim)) {
            if (!alreadyActive) st.prevMinAnimate = prevAnim;
            st.animationsDisabled = true;
            PostLogLine(hwnd, Tr(STR_BOOST_ANIM_OFF));
        }
    }

    if (g_cfg.stopServices) {
        int count = StopNonEssentialServices(st.services);
        PostLogLine(hwnd, std::wstring(Tr(STR_BOOST_SERVICES_PAUSED)) +
                              std::to_wstring(count) + L".");
    }

    bool explorerKilled = false;
    int killed = KillProcesses(g_cfg.closeExplorer, st.apps, explorerKilled);
    if (explorerKilled) st.explorerClosed = true;
    PostLogLine(hwnd, std::wstring(Tr(STR_BOOST_PROCS_KILLED)) +
                          std::to_wstring(killed) + L".");

    if (g_cfg.trimMemory) {
        int trimmed = TrimWorkingSets();
        bool purged = nt::PurgeSystemMemoryLists();
        PostLogLine(hwnd, std::wstring(Tr(STR_BOOST_WS_TRIMMED_1)) +
                              std::to_wstring(trimmed) +
                              Tr(STR_BOOST_WS_TRIMMED_2) +
                              (purged ? Tr(STR_BOOST_WS_PURGED) : L"."));
    }

    SaveState(st);

    // Shrink the utility's own RAM footprint after Boost completes.
    EmptyWorkingSet(GetCurrentProcess());

    MEMORYSTATUSEX after{};
    after.dwLength = sizeof(after);
    GlobalMemoryStatusEx(&after);
    unsigned long long freed =
        (after.ullAvailPhys > before.ullAvailPhys)
            ? (after.ullAvailPhys - before.ullAvailPhys)
            : 0;
    PostLogLine(hwnd, std::wstring(Tr(STR_BOOST_AVAIL_RAM)) +
                          std::to_wstring(after.ullAvailPhys / (1024ULL * 1024ULL)) +
                          L" MB (+" + std::to_wstring(freed / (1024ULL * 1024ULL)) +
                          L" MB).");
    PostLogLine(hwnd, Tr(STR_BOOST_ACTIVE));
}

void DoRevert(HWND hwnd) {
    using namespace i18n;
    BoostState st = LoadState();
    if (!st.active && st.powerGuid.empty() && st.services.empty() &&
        st.apps.empty() && !st.explorerClosed && !st.animationsDisabled) {
        PostLogLine(hwnd, Tr(STR_REVERT_NOTHING));
        return;
    }

    PostLogLine(hwnd, Tr(STR_REVERT_START));

    if (!st.powerGuid.empty()) {
        PostLogLine(hwnd, Tr(SetPowerGuid(st.powerGuid)
                                 ? STR_REVERT_POWER_OK
                                 : STR_REVERT_POWER_FAIL));
    }

    if (st.animationsDisabled) {
        RestoreAnimations(st.prevMinAnimate);
        PostLogLine(hwnd, Tr(STR_REVERT_ANIM_ON));
    }

    if (!st.services.empty()) {
        int started = StartServicesList(st.services);
        PostLogLine(hwnd, std::wstring(Tr(STR_REVERT_SERVICES_1)) +
                              std::to_wstring(started) + L"/" +
                              std::to_wstring(st.services.size()) + L".");
    }

    if (st.explorerClosed) {
        ShellExecuteW(nullptr, L"open", L"explorer.exe", nullptr, nullptr, SW_SHOWNORMAL);
        PostLogLine(hwnd, Tr(STR_REVERT_EXPLORER));
    }

    if (g_cfg.reopenApps && !st.apps.empty()) {
        int opened = ReopenAppsList(st.apps);
        PostLogLine(hwnd, std::wstring(Tr(STR_REVERT_APPS)) +
                              std::to_wstring(opened) + L".");
        st.apps.clear();
    }

    st.active = false;
    st.explorerClosed = false;
    st.animationsDisabled = false;
    st.powerGuid.clear();
    st.services.clear();
    SaveState(st);  // Keeps the app list in case the user clicks "Reopen apps".
    PostLogLine(hwnd, Tr(STR_REVERT_DONE));
}

void DoReopen(HWND hwnd) {
    using namespace i18n;
    BoostState st = LoadState();
    if (st.apps.empty()) {
        PostLogLine(hwnd, Tr(STR_REOPEN_NONE));
        return;
    }
    int opened = ReopenAppsList(st.apps);
    st.apps.clear();
    SaveState(st);
    PostLogLine(hwnd, std::wstring(Tr(STR_REVERT_APPS)) +
                          std::to_wstring(opened) + L".");
}

bool LaunchScarlett(HWND hwnd) {
    using namespace i18n;
    if (g_cfg.scarlettPath.empty()) {
        PostLogLine(hwnd, Tr(STR_SCARLETT_NO_PATH));
        return false;
    }
    if (!FileExists(g_cfg.scarlettPath)) {
        PostLogLine(hwnd, std::wstring(Tr(STR_SCARLETT_NOT_FOUND)) + g_cfg.scarlettPath);
        return false;
    }

    std::wstring dir = DirOf(g_cfg.scarlettPath);
    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.hwnd = hwnd;
    sei.lpVerb = L"open";
    sei.lpFile = g_cfg.scarlettPath.c_str();
    sei.lpDirectory = dir.empty() ? nullptr : dir.c_str();
    sei.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&sei)) {
        PostLogLine(hwnd, Tr(STR_SCARLETT_FAIL));
        return false;
    }

    if (sei.hProcess) {
        if (g_cfg.highPriorityScarlett) {
            SetPriorityClass(sei.hProcess, HIGH_PRIORITY_CLASS);
            nt::DisablePowerThrottling(sei.hProcess);
        }
        CloseHandle(sei.hProcess);
    }

    PostLogLine(hwnd, std::wstring(Tr(STR_SCARLETT_STARTED)) +
                          FileNameOf(g_cfg.scarlettPath) +
                          (g_cfg.highPriorityScarlett ? Tr(STR_SCARLETT_HIGH_PRIO) : L""));
    return true;
}

SystemTelemetry SampleTelemetry() {
    SystemTelemetry tel{};

    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        tel.totalRamMb = mem.ullTotalPhys / (1024ULL * 1024ULL);
        tel.availRamMb = mem.ullAvailPhys / (1024ULL * 1024ULL);
        tel.ramLoadPct = static_cast<int>(mem.dwMemoryLoad);
    }

    static uint64_t s_prevIdle = 0;
    static uint64_t s_prevKernel = 0;
    static uint64_t s_prevUser = 0;
    FILETIME ftIdle{}, ftKernel{}, ftUser{};
    if (GetSystemTimes(&ftIdle, &ftKernel, &ftUser)) {
        uint64_t idle = FileTimeToUInt64(ftIdle);
        uint64_t kernel = FileTimeToUInt64(ftKernel);
        uint64_t user = FileTimeToUInt64(ftUser);

        if (s_prevKernel != 0 || s_prevUser != 0) {
            uint64_t dIdle = idle - s_prevIdle;
            uint64_t dTotal = (kernel - s_prevKernel) + (user - s_prevUser);
            if (dTotal > 0) {
                int pct = static_cast<int>(((dTotal - dIdle) * 100ULL) / dTotal);
                if (pct < 0) pct = 0;
                if (pct > 100) pct = 100;
                tel.cpuLoadPct = pct;
            }
        }
        s_prevIdle = idle;
        s_prevKernel = kernel;
        s_prevUser = user;
    }

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (Process32FirstW(snapshot, &entry)) {
            do {
                ++tel.processCount;
            } while (Process32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }

    return tel;
}

DWORD WINAPI JobThread(LPVOID param) {
    auto* job = static_cast<JobParam*>(param);
    HWND hwnd = job->hwnd;
    bool ok = true;

    if (job->type == JOB_BOOST) {
        DoBoost(hwnd);
    } else if (job->type == JOB_REVERT) {
        DoRevert(hwnd);
    } else if (job->type == JOB_REOPEN) {
        DoReopen(hwnd);
    } else if (job->type == JOB_SCARLETT) {
        if (g_cfg.autoBoost) DoBoost(hwnd);
        ok = LaunchScarlett(hwnd);
    }

    delete job;
    PostMessageW(hwnd, WM_JOB_DONE, 0, static_cast<LPARAM>(ok ? 1 : 0));
    return 0;
}
