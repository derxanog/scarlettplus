// =====================================================================
//  Scarlett Plus v0.1.4
//  Native Win32 utility (C++20) that frees RAM/CPU/GPU resources before
//  a Scarlett session and restores the system afterward.
//
//  No .NET, no external runtime, 0% GPU/VRAM when idle.
// =====================================================================

#include "common.h"
#include "i18n.h"
#include "nt_native.h"
#include "ui.h"
#include <objidl.h>
#include <gdiplus.h>

#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "dxgi.lib")
#endif

Config g_cfg;
Config g_edit;
BoostState g_state;
std::wstring g_exeDir;
std::wstring g_cfgFile;
std::wstring g_stateFile;

namespace {

std::wstring IniGetCompat(const wchar_t* section, const wchar_t* key,
                          const wchar_t* legacySection, const wchar_t* legacyKey,
                          const wchar_t* fallback, const std::wstring& file) {
    static constexpr const wchar_t* kMissing = L"__SCARLETT_MISSING__";
    std::wstring val = IniGet(section, key, kMissing, file);
    if (val != kMissing) return val;
    if (legacySection && legacyKey) {
        return IniGet(legacySection, legacyKey, fallback, file);
    }
    return fallback;
}

}  // namespace

void InitPaths() {
    wchar_t buffer[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    std::wstring exe(buffer);
    size_t sep = exe.find_last_of(L"\\/");
    g_exeDir = (sep == std::wstring::npos) ? std::wstring(L".") : exe.substr(0, sep);
    g_cfgFile = g_exeDir + L"\\scarlett-plus.ini";
    g_stateFile = g_exeDir + L"\\scarlett-plus.state.ini";
}

void LoadConfig() {
    g_cfg.scarlettPath = IniGetCompat(
        L"scarlett", L"path", L"scarlett", L"caminho", kDefaultScarlettPath, g_cfgFile);
    if (g_cfg.scarlettPath == L"Altere para o arquivo que queira que seja executado") {
        g_cfg.scarlettPath = kDefaultScarlettPath;
    }

    g_cfg.closeExplorer =
        IniGetCompat(L"mode", L"close_explorer", L"modo", L"fechar_explorer", L"1", g_cfgFile) != L"0";
    g_cfg.powerPlan =
        IniGetCompat(L"mode", L"power_plan", L"modo", L"plano_energia", L"1", g_cfgFile) != L"0";
    g_cfg.stopServices =
        IniGetCompat(L"mode", L"stop_services", L"modo", L"pausar_servicos", L"1", g_cfgFile) != L"0";
    g_cfg.trimMemory =
        IniGetCompat(L"mode", L"trim_memory", L"modo", L"liberar_memoria", L"1", g_cfgFile) != L"0";
    g_cfg.disableAnimations =
        IniGetCompat(L"mode", L"disable_animations", L"modo", L"desativar_animacoes", L"1", g_cfgFile) != L"0";
    g_cfg.autoBoost =
        IniGetCompat(L"mode", L"auto_boost", L"modo", L"boost_automatico", L"0", g_cfgFile) != L"0";
    g_cfg.reopenApps =
        IniGetCompat(L"mode", L"reopen_apps", L"modo", L"reabrir_aplicativos", L"0", g_cfgFile) != L"0";
    g_cfg.highPriorityScarlett =
        IniGetCompat(L"mode", L"high_priority_scarlett", L"modo", L"alta_prioridade_scarlett", L"1", g_cfgFile) != L"0";
    g_cfg.darkTheme =
        IniGetCompat(L"theme", L"dark", L"tema", L"escuro", L"0", g_cfgFile) == L"1";
    g_cfg.language = i18n::ParseLanguageCode(
        IniGet(L"language", L"code", L"en", g_cfgFile));
    g_cfg.whitelist = SplitList(
        IniGetCompat(L"protected", L"whitelist", L"protegidos", L"whitelist", L"", g_cfgFile));
    g_edit = g_cfg;
}

void SaveConfig() {
    IniSet(L"scarlett", L"path", g_cfg.scarlettPath, g_cfgFile);
    IniSet(L"mode", L"close_explorer", g_cfg.closeExplorer ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"power_plan", g_cfg.powerPlan ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"stop_services", g_cfg.stopServices ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"trim_memory", g_cfg.trimMemory ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"disable_animations", g_cfg.disableAnimations ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"auto_boost", g_cfg.autoBoost ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"reopen_apps", g_cfg.reopenApps ? L"1" : L"0", g_cfgFile);
    IniSet(L"mode", L"high_priority_scarlett", g_cfg.highPriorityScarlett ? L"1" : L"0", g_cfgFile);
    IniSet(L"theme", L"dark", g_cfg.darkTheme ? L"1" : L"0", g_cfgFile);
    IniSet(L"language", L"code", i18n::LanguageCodeOf(g_cfg.language), g_cfgFile);
    IniSet(L"protected", L"whitelist", JoinList(g_cfg.whitelist), g_cfgFile);
}

BoostState LoadState() {
    BoostState st;
    st.active = IniGetCompat(L"state", L"active", L"estado", L"ativo", L"0", g_stateFile) == L"1";
    st.explorerClosed =
        IniGetCompat(L"state", L"explorer", L"estado", L"explorer", L"0", g_stateFile) == L"1";
    st.animationsDisabled =
        IniGetCompat(L"state", L"animations", L"estado", L"animacoes", L"0", g_stateFile) == L"1";
    st.prevMinAnimate =
        (IniGetCompat(L"state", L"prev_min_animate", L"estado", L"prev_min_animate", L"1", g_stateFile) != L"0")
            ? 1
            : 0;
    st.powerGuid = IniGetCompat(L"state", L"power", L"estado", L"power", L"", g_stateFile);
    st.services = SplitList(
        IniGetCompat(L"state", L"services", L"estado", L"servicos", L"", g_stateFile));
    st.apps = SplitList(
        IniGetCompat(L"state", L"apps", L"estado", L"apps", L"", g_stateFile));
    return st;
}

void SaveState(const BoostState& st) {
    IniSet(L"state", L"active", st.active ? L"1" : L"0", g_stateFile);
    IniSet(L"state", L"explorer", st.explorerClosed ? L"1" : L"0", g_stateFile);
    IniSet(L"state", L"animations", st.animationsDisabled ? L"1" : L"0", g_stateFile);
    IniSet(L"state", L"prev_min_animate", st.prevMinAnimate ? L"1" : L"0", g_stateFile);
    IniSet(L"state", L"power", st.powerGuid, g_stateFile);
    IniSet(L"state", L"services", JoinList(st.services), g_stateFile);
    IniSet(L"state", L"apps", JoinList(st.apps), g_stateFile);
}

namespace {

void EnableBestDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using PFN_SetDpiCtx = BOOL(WINAPI*)(HANDLE);
        auto fnSetCtx = reinterpret_cast<PFN_SetDpiCtx>(
            GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = (HANDLE)-4
        if (fnSetCtx && fnSetCtx(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) {
            return;
        }
    }
    SetProcessDPIAware();
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    HANDLE singleMutex = CreateMutexW(nullptr, TRUE, L"Local\\ScarlettPlus_SingleInstance");
    if (singleMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"ScarlettPlusWindow", nullptr);
        if (existing) {
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        CloseHandle(singleMutex);
        return 0;
    }

    EnableBestDpiAwareness();

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    HDC screen = GetDC(nullptr);
    DWORD dpi = static_cast<DWORD>(GetDeviceCaps(screen, LOGPIXELSX));
    ReleaseDC(nullptr, screen);
    if (dpi < 96) dpi = 96;

    InitPaths();
    LoadConfig();
    nt::EnableAllBoosterPrivileges();
    const bool elevated = nt::IsProcessElevated();
    InitUiState(dpi, elevated);

    const int width = MulDiv(kDesignW, static_cast<int>(dpi), 96);
    const int height = MulDiv(kDesignH, static_cast<int>(dpi), 96);

    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int x = work.left + ((work.right - work.left) - width) / 2;
    const int y = work.top + ((work.bottom - work.top) - height) / 2;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DROPSHADOW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    HICON appIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    wc.hIcon = appIcon ? appIcon : LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = appIcon ? appIcon : LoadIconW(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"ScarlettPlusWindow";
    if (!RegisterClassExW(&wc)) {
        if (singleMutex) CloseHandle(singleMutex);
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        WS_EX_APPWINDOW, L"ScarlettPlusWindow", kAppName, WS_POPUP,
        x, y, width, height, nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        if (singleMutex) CloseHandle(singleMutex);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (gdiplusToken) Gdiplus::GdiplusShutdown(gdiplusToken);
    if (singleMutex) CloseHandle(singleMutex);
    return static_cast<int>(msg.wParam);
}
