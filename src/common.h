#pragma once

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commdlg.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <powrprof.h>
#include <objbase.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

inline constexpr const wchar_t* kAppName = L"Scarlett Plus";
inline constexpr const wchar_t* kAppVersion = L"0.1.4";
inline constexpr const wchar_t* kDefaultScarlettPath = L"Change to the file you want to execute";

inline constexpr const wchar_t* kPlanUltimate = L"{e9a42b02-d5df-448d-aa00-03f14749eb61}";
inline constexpr const wchar_t* kPlanHigh = L"{8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c}";

// Internal window messages (worker thread -> UI).
inline constexpr UINT WM_JOB_LINE = WM_APP + 1;
inline constexpr UINT WM_JOB_DONE = WM_APP + 2;

enum class Language : uint8_t {
    En = 0,
    Es = 1,
    PtBr = 2,
    Fr = 3
};

struct Config {
    std::wstring scarlettPath = kDefaultScarlettPath;
    bool closeExplorer = true;
    bool powerPlan = true;
    bool stopServices = true;
    bool trimMemory = true;
    bool disableAnimations = true;
    bool autoBoost = false;
    bool reopenApps = false;
    bool highPriorityScarlett = true;
    bool darkTheme = false;
    Language language = Language::En;
    std::vector<std::wstring> whitelist;  // User-protected .exe names
};

struct BoostState {
    bool active = false;
    bool explorerClosed = false;
    bool animationsDisabled = false;
    int prevMinAnimate = 1;
    std::wstring powerGuid;
    std::vector<std::wstring> services;
    std::vector<std::wstring> apps;
};

struct SystemTelemetry {
    uint64_t totalRamMb = 0;
    uint64_t availRamMb = 0;
    int ramLoadPct = 0;
    int cpuLoadPct = 0;
    int processCount = 0;
};

// ---------------------------------------------------------------------
// Text, path, and UTF-16 LE INI utilities
// ---------------------------------------------------------------------

inline std::wstring ToLowerAscii(std::wstring s) {
    for (wchar_t& c : s) {
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
    }
    return s;
}

inline std::wstring TrimStr(const std::wstring& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == L' ' || s[start] == L'\t')) ++start;
    size_t end = s.size();
    while (end > start && (s[end - 1] == L' ' || s[end - 1] == L'\t')) --end;
    return s.substr(start, end - start);
}

inline std::wstring DirOf(const std::wstring& path) {
    size_t k = path.find_last_of(L"\\/");
    if (k == std::wstring::npos) return {};
    return path.substr(0, k);
}

inline std::wstring FileNameOf(const std::wstring& path) {
    size_t k = path.find_last_of(L"\\/");
    if (k == std::wstring::npos) return path;
    return path.substr(k + 1);
}

inline bool FileExists(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

inline bool IsUserAppPath(const std::wstring& path) {
    wchar_t win[MAX_PATH] = {};
    if (!GetWindowsDirectoryW(win, MAX_PATH)) return true;
    std::wstring prefix = ToLowerAscii(std::wstring(win) + L"\\");
    std::wstring lower = ToLowerAscii(path);
    return lower.compare(0, prefix.size(), prefix) != 0;
}

inline std::wstring JoinList(const std::vector<std::wstring>& items) {
    std::wstring out;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) out += L"|";
        out += items[i];
    }
    return out;
}

inline std::vector<std::wstring> SplitList(const std::wstring& value) {
    std::vector<std::wstring> out;
    size_t pos = 0;
    while (pos <= value.size()) {
        size_t sep = value.find(L'|', pos);
        std::wstring part = (sep == std::wstring::npos)
                                ? value.substr(pos)
                                : value.substr(pos, sep - pos);
        part = TrimStr(part);
        if (!part.empty()) out.push_back(part);
        if (sep == std::wstring::npos) break;
        pos = sep + 1;
    }
    return out;
}

inline void AppendUnique(std::vector<std::wstring>& dst, const std::wstring& item) {
    if (item.empty()) return;
    if (std::find(dst.begin(), dst.end(), item) == dst.end()) {
        dst.push_back(item);
    }
}

// Ensures the INI file exists with a UTF-16 LE BOM to preserve Unicode/accents.
inline void EnsureUnicodeIni(const std::wstring& file) {
    if (FileExists(file)) return;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                           CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        const uint16_t bom = 0xFEFF;
        DWORD written = 0;
        WriteFile(h, &bom, sizeof(bom), &written, nullptr);
        CloseHandle(h);
    }
}

// Reads INI values without 4096-character truncation.
inline std::wstring IniGet(const wchar_t* section, const wchar_t* key,
                           const wchar_t* fallback, const std::wstring& file) {
    std::vector<wchar_t> buffer(32768, L'\0');
    DWORD n = GetPrivateProfileStringW(section, key, fallback, buffer.data(),
                                       static_cast<DWORD>(buffer.size()), file.c_str());
    return std::wstring(buffer.data(), n);
}

inline void IniSet(const wchar_t* section, const wchar_t* key,
                   const std::wstring& value, const std::wstring& file) {
    EnsureUnicodeIni(file);
    WritePrivateProfileStringW(section, key, value.c_str(), file.c_str());
}

// Shared global state (defined in main.cpp).
extern Config g_cfg;
extern Config g_edit;
extern BoostState g_state;
extern std::wstring g_exeDir;
extern std::wstring g_cfgFile;
extern std::wstring g_stateFile;

void InitPaths();
void LoadConfig();
void SaveConfig();
BoostState LoadState();
void SaveState(const BoostState& st);
