#pragma once

#include "common.h"

namespace nt {

// NT information classes for memory list purging.
inline constexpr ULONG kSystemMemoryListInformation = 80;

enum SYSTEM_MEMORY_LIST_COMMAND : ULONG {
    MemoryCaptureAccessedBits = 0,
    MemoryCaptureAndResetAccessedBits = 1,
    MemoryEmptyWorkingSets = 2,
    MemoryFlushModifiedList = 3,
    MemoryPurgeStandbyList = 4,
    MemoryPurgeLowPriorityStandbyList = 5
};

using PFN_NtSetSystemInformation = LONG(NTAPI*)(
    ULONG SystemInformationClass,
    PVOID SystemInformation,
    ULONG SystemInformationLength);

using PFN_IsProcessCritical = BOOL(WINAPI*)(HANDLE hProcess, PBOOL Critical);

using PFN_SetProcessInformation = BOOL(WINAPI*)(
    HANDLE hProcess,
    PROCESS_INFORMATION_CLASS ProcessInformationClass,
    LPVOID ProcessInformation,
    DWORD ProcessInformationSize);

// Enables a specific privilege on the current process token.
inline bool EnablePrivilege(const wchar_t* privilegeName) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(),
                          TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        return false;
    }

    LUID luid{};
    bool ok = false;
    if (LookupPrivilegeValueW(nullptr, privilegeName, &luid)) {
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        AdjustTokenPrivileges(token, FALSE, &tp, sizeof(tp), nullptr, nullptr);
        ok = (GetLastError() == ERROR_SUCCESS);
    }

    CloseHandle(token);
    return ok;
}

// Enables all privileges required for advanced process and RAM management.
inline void EnableAllBoosterPrivileges() {
    EnablePrivilege(SE_DEBUG_NAME);
    EnablePrivilege(SE_PROF_SINGLE_PROCESS_NAME);
    EnablePrivilege(SE_INC_BASE_PRIORITY_NAME);
    EnablePrivilege(SE_SHUTDOWN_NAME);
}

// Checks whether the current process is running elevated (Administrator).
inline bool IsProcessElevated() {
    HANDLE token = nullptr;
    bool elevated = false;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION info{};
        DWORD size = 0;
        if (GetTokenInformation(token, TokenElevation, &info, sizeof(info), &size)) {
            elevated = (info.TokenIsElevated != 0);
        }
        CloseHandle(token);
    }
    return elevated;
}

// Executes NT commands to purge the Standby List / Modified List via ntdll.dll.
inline bool PurgeSystemMemoryLists() {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) return false;

    auto fnNtSetSystemInformation = reinterpret_cast<PFN_NtSetSystemInformation>(
        GetProcAddress(ntdll, "NtSetSystemInformation"));
    if (!fnNtSetSystemInformation) return false;

    bool anyOk = false;
    ULONG cmd = MemoryEmptyWorkingSets;
    if (fnNtSetSystemInformation(kSystemMemoryListInformation, &cmd, sizeof(cmd)) >= 0) {
        anyOk = true;
    }

    cmd = MemoryFlushModifiedList;
    if (fnNtSetSystemInformation(kSystemMemoryListInformation, &cmd, sizeof(cmd)) >= 0) {
        anyOk = true;
    }

    cmd = MemoryPurgeStandbyList;
    if (fnNtSetSystemInformation(kSystemMemoryListInformation, &cmd, sizeof(cmd)) >= 0) {
        anyOk = true;
    }

    cmd = MemoryPurgeLowPriorityStandbyList;
    if (fnNtSetSystemInformation(kSystemMemoryListInformation, &cmd, sizeof(cmd)) >= 0) {
        anyOk = true;
    }

    return anyOk;
}

// Disables Power Throttling (Windows 11 EcoQoS) for the target process.
inline void DisablePowerThrottling(HANDLE hProcess) {
    if (!hProcess) return;
    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    if (!kernel32) return;

    struct LocalPowerThrottlingState {
        ULONG Version;
        ULONG ControlMask;
        ULONG StateMask;
    };

    using PFN_SetProcInfo = BOOL(WINAPI*)(HANDLE, ULONG, LPVOID, DWORD);
    auto fnSetProcessInformation = reinterpret_cast<PFN_SetProcInfo>(
        GetProcAddress(kernel32, "SetProcessInformation"));
    if (!fnSetProcessInformation) return;

    // ProcessPowerThrottling = 4, PROCESS_POWER_THROTTLING_CURRENT_VERSION = 1,
    // PROCESS_POWER_THROTTLING_EXECUTION_SPEED = 0x1
    LocalPowerThrottlingState state{};
    state.Version = 1;
    state.ControlMask = 0x1;
    state.StateMask = 0;  // 0 = disable throttling

    fnSetProcessInformation(hProcess, 4, &state, sizeof(state));
}

}  // namespace nt
