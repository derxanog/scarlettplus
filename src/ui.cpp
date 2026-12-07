#include "ui.h"
#include "booster.h"
#include "i18n.h"
#include "monitor.h"

#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cwchar>
#include <unordered_set>

namespace {

struct ThemePalette {
    COLORREF bg;
    COLORREF surface;
    COLORREF surfaceGradBot;
    COLORREF surfaceHi;
    COLORREF sunken;
    COLORREF titleTop;
    COLORREF titleBot;
    COLORREF titleText;
    COLORREF frameBorder;
    COLORREF border;
    COLORREF bevelLight;
    COLORREF bevelDark;
    COLORREF text;
    COLORREF muted;
    COLORREF dim;
    COLORREF accent;
    COLORREF green;
    COLORREF orange;
    COLORREF purple;
    COLORREF cyan;
    COLORREF closeRedTop;
    COLORREF closeRedBot;
};

constexpr ThemePalette kThemeLight = {
    RGB(228, 230, 235),  // bg (XP Silver / Light Gray)
    RGB(246, 247, 250),  // surface
    RGB(232, 235, 241),  // surfaceGradBot
    RGB(255, 255, 255),  // surfaceHi
    RGB(255, 255, 255),  // sunken
    RGB(178, 186, 200),  // titleTop (XP Silver gradient)
    RGB(122, 132, 150),  // titleBot
    RGB(20, 24, 32),     // titleText
    RGB(96, 104, 120),   // frameBorder
    RGB(168, 174, 186),  // border
    RGB(255, 255, 255),  // bevelLight
    RGB(145, 152, 166),  // bevelDark
    RGB(24, 26, 32),     // text
    RGB(78, 84, 96),     // muted
    RGB(118, 124, 136),  // dim
    RGB(44, 106, 200),   // accent (XP Blue)
    RGB(42, 164, 92),    // green
    RGB(214, 122, 30),   // orange
    RGB(122, 92, 188),   // purple
    RGB(38, 138, 186),   // cyan
    RGB(232, 104, 88),   // closeRedTop
    RGB(190, 44, 36)     // closeRedBot
};

constexpr ThemePalette kThemeDark = {
    RGB(42, 44, 49),     // bg (XP Zune / Dark Gray)
    RGB(56, 59, 66),     // surface
    RGB(46, 49, 55),     // surfaceGradBot
    RGB(66, 70, 78),     // surfaceHi
    RGB(30, 32, 36),     // sunken
    RGB(76, 80, 90),     // titleTop
    RGB(48, 51, 58),     // titleBot
    RGB(240, 242, 246),  // titleText
    RGB(26, 28, 32),     // frameBorder
    RGB(86, 91, 102),    // border
    RGB(94, 99, 110),    // bevelLight
    RGB(28, 30, 34),     // bevelDark
    RGB(238, 240, 244),  // text
    RGB(174, 180, 190),  // muted
    RGB(126, 132, 142),  // dim
    RGB(98, 154, 238),   // accent
    RGB(78, 198, 134),   // green
    RGB(235, 156, 56),   // orange
    RGB(168, 144, 220),  // purple
    RGB(96, 182, 222),   // cyan
    RGB(216, 84, 74),    // closeRedTop
    RGB(164, 38, 32)     // closeRedBot
};

bool IsSystemDarkTheme() {
    HKEY key = nullptr;
    DWORD value = 1;  // 1 = light (default), 0 = dark
    DWORD size = sizeof(value);
    if (RegOpenKeyExW(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            0, KEY_READ, &key) == ERROR_SUCCESS) {
        RegQueryValueExW(key, L"AppsUseLightTheme", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(&value), &size);
        RegCloseKey(key);
    }
    return value == 0;
}

const ThemePalette& T() {
    return g_cfg.darkTheme ? kThemeDark : kThemeLight;
}

constexpr UINT_PTR TIMER_ANIM = 1;
constexpr UINT_PTR TIMER_TELEMETRY = 2;

enum AppStatus : uint8_t {
    STATUS_READY = 0,
    STATUS_RUNNING,
    STATUS_WARNING,
    STATUS_ERROR
};

enum ControlId {
    ID_NONE = 0,
    ID_MIN,
    ID_CLOSE,
    ID_TAB_MAIN,
    ID_TAB_MONITOR,
    ID_TAB_SETTINGS,
    ID_BOOST,
    ID_REVERT,
    ID_SCARLETT,
    ID_REOPEN,
    ID_MON_REFRESH,
    ID_BROWSE,
    ID_SAVE,
    ID_CANCEL,
    ID_CHK_EXPLORER,
    ID_CHK_POWER,
    ID_CHK_SERVICES,
    ID_CHK_TRIM,
    ID_CHK_ANIM,
    ID_CHK_AUTOBOOST,
    ID_CHK_REOPEN,
    ID_CHK_HIGHPRIO,
    ID_LANG_EN,
    ID_LANG_ES,
    ID_LANG_PT_BR,
    ID_LANG_FR
};

struct UiItem {
    int id;
    RECT rc;
    bool enabled;
};

struct ProcRowHit {
    RECT rc;
    std::wstring lowerName;
};

HWND g_hwnd = nullptr;
HWND g_pathEdit = nullptr;
int g_view = 0;  // 0 = Dashboard, 1 = Monitor, 2 = Settings
int g_hot = ID_NONE;
bool g_busy = false;
bool g_elevated = false;
bool g_boostActive = false;
bool g_canReopen = false;
int g_dots = 0;
DWORD g_dpi = 96;

SystemTelemetry g_tel{};
MonitorSnapshot g_mon{};
std::unordered_set<std::wstring> g_expandedProcs;
std::vector<ProcRowHit> g_procHits;
int g_procScroll = 0;
int g_procMaxScroll = 0;

std::vector<std::wstring> g_log;
std::vector<UiItem> g_items;
AppStatus g_status = STATUS_READY;

HFONT g_fH1 = nullptr;
HFONT g_fCardTitle = nullptr;
HFONT g_fBody = nullptr;
HFONT g_fSmall = nullptr;
HFONT g_fLabel = nullptr;
HFONT g_fBtn = nullptr;
HFONT g_fMono = nullptr;
HBRUSH g_editBrush = nullptr;

HICON g_icoApp = nullptr;
HICON g_icoBoost = nullptr;
HICON g_icoRevert = nullptr;
HICON g_icoPlay = nullptr;
HICON g_icoReopen = nullptr;
HICON g_icoRefresh = nullptr;

Language ActiveLang() {
    return (g_view == 2) ? g_edit.language : g_cfg.language;
}

const wchar_t* L(i18n::StrId id) {
    return i18n::Tr(ActiveLang(), id);
}

const wchar_t* StatusText() {
    switch (g_status) {
    case STATUS_RUNNING: return L(i18n::STR_STATUS_RUNNING);
    case STATUS_WARNING: return L(i18n::STR_STATUS_WARNING);
    case STATUS_ERROR:   return L(i18n::STR_STATUS_ERROR);
    default:             return L(i18n::STR_STATUS_READY);
    }
}

int S(int value) {
    return MulDiv(value, static_cast<int>(g_dpi), 96);
}

std::wstring FmtFixed1(double v) {
    wchar_t buf[32] = {};
    swprintf(buf, 32, L"%.1f", v);
    return buf;
}

std::wstring FmtNetSpeed(double kbs) {
    if (kbs >= 1024.0) return FmtFixed1(kbs / 1024.0) + L" MB/s";
    return FmtFixed1(kbs) + L" KB/s";
}

std::wstring FmtRamKb(uint64_t kb) {
    if (kb >= 1024ULL * 1024ULL) {
        return FmtFixed1(static_cast<double>(kb) / (1024.0 * 1024.0)) + L" GB";
    }
    return FmtFixed1(static_cast<double>(kb) / 1024.0) + L" MB";
}

void AddLog(const std::wstring& text) {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t stamp[16] = {};
    wsprintfW(stamp, L"%02d:%02d", st.wHour, st.wMinute);
    g_log.push_back(std::wstring(stamp) + L"  " + text);
    if (g_log.size() > 200) g_log.erase(g_log.begin());
    if (g_hwnd) InvalidateRect(g_hwnd, nullptr, FALSE);
}

void RefreshSnapshotFlags() {
    BoostState st = LoadState();
    g_state = st;
    g_boostActive = st.active;
    g_canReopen = !st.apps.empty();
}

void UpdateEditBrush() {
    if (g_editBrush) {
        DeleteObject(g_editBrush);
        g_editBrush = nullptr;
    }
    g_editBrush = CreateSolidBrush(T().sunken);
}

void LayoutUi() {
    g_items.clear();

    auto add = [&](int id, int l, int t, int r, int b, bool enabled) {
        UiItem it{};
        it.id = id;
        it.enabled = enabled;
        it.rc = {S(l), S(t), S(r), S(b)};
        g_items.push_back(it);
    };

    // XP-style title bar controls
    add(ID_MIN, kDesignW - 76, 8, kDesignW - 46, 32, true);
    add(ID_CLOSE, kDesignW - 40, 8, kDesignW - 10, 32, true);

    // Classic XP tabs (above the main content panel)
    add(ID_TAB_MAIN, 20, 48, 126, 76, true);
    add(ID_TAB_MONITOR, 130, 48, 240, 76, true);
    add(ID_TAB_SETTINGS, 244, 48, 376, 76, !g_busy);

    if (g_view == 0) {
        bool idle = !g_busy;
        add(ID_BOOST, 30, 152, 558, 242, idle);
        add(ID_REVERT, 30, 254, 558, 344, idle && (g_boostActive || g_canReopen));
        add(ID_SCARLETT, 30, 356, 558, 446, idle);
        add(ID_REOPEN, 30, 464, 246, 506, idle && g_canReopen);
    } else if (g_view == 1) {
        add(ID_MON_REFRESH, kDesignW - 140, 326, kDesignW - 30, 354, true);
    } else {
        add(ID_BROWSE, 718, 178, 908, 212, true);
        add(ID_CHK_EXPLORER, 30, 232, 620, 260, true);
        add(ID_CHK_POWER, 30, 266, 620, 294, true);
        add(ID_CHK_SERVICES, 30, 300, 620, 328, true);
        add(ID_CHK_TRIM, 30, 334, 620, 362, true);
        add(ID_CHK_ANIM, 30, 368, 620, 396, true);
        add(ID_CHK_AUTOBOOST, 30, 402, 620, 430, true);
        add(ID_CHK_REOPEN, 30, 436, 620, 464, true);
        add(ID_CHK_HIGHPRIO, 30, 470, 620, 498, true);

        // Language selector options (right column)
        add(ID_LANG_EN, 654, 270, 894, 302, true);
        add(ID_LANG_ES, 654, 308, 894, 340, true);
        add(ID_LANG_PT_BR, 654, 346, 894, 378, true);
        add(ID_LANG_FR, 654, 384, 894, 416, true);

        add(ID_SAVE, 30, 518, 186, 558, true);
        add(ID_CANCEL, 198, 518, 354, 558, true);
    }

    if (g_pathEdit) {
        if (g_view == 2) {
            MoveWindow(g_pathEdit, S(38), S(182), S(666), S(26), TRUE);
            ShowWindow(g_pathEdit, SW_SHOW);
        } else {
            ShowWindow(g_pathEdit, SW_HIDE);
        }
    }
}

RECT RectOf(int id) {
    for (const UiItem& it : g_items) {
        if (it.id == id) return it.rc;
    }
    return {0, 0, 0, 0};
}

bool ItemEnabled(int id) {
    for (const UiItem& it : g_items) {
        if (it.id == id) return it.enabled;
    }
    return false;
}

int HitTest(int x, int y) {
    POINT pt{x, y};
    for (const UiItem& it : g_items) {
        if (!it.enabled) continue;
        if (PtInRect(&it.rc, pt)) return it.id;
    }
    return ID_NONE;
}

HFONT MakeFont(int px, int weight, const wchar_t* face) {
    return CreateFontW(-S(px), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

void DestroyFonts() {
    auto delFont = [](HFONT& f) {
        if (f) {
            DeleteObject(f);
            f = nullptr;
        }
    };
    delFont(g_fH1);
    delFont(g_fCardTitle);
    delFont(g_fBody);
    delFont(g_fSmall);
    delFont(g_fLabel);
    delFont(g_fBtn);
    delFont(g_fMono);
    if (g_editBrush) {
        DeleteObject(g_editBrush);
        g_editBrush = nullptr;
    }
}

void DestroyIcons() {
    auto delIco = [](HICON& ic) {
        if (ic) {
            DestroyIcon(ic);
            ic = nullptr;
        }
    };
    delIco(g_icoApp);
    delIco(g_icoBoost);
    delIco(g_icoRevert);
    delIco(g_icoPlay);
    delIco(g_icoReopen);
    delIco(g_icoRefresh);
}

void LoadUiIcons() {
    DestroyIcons();
    HINSTANCE inst = GetModuleHandleW(nullptr);
    auto loadSz = [&](int resId, int px) -> HICON {
        return static_cast<HICON>(LoadImageW(
            inst, MAKEINTRESOURCEW(resId), IMAGE_ICON, S(px), S(px), LR_DEFAULTCOLOR));
    };
    g_icoApp = loadSz(101, 20);
    g_icoBoost = loadSz(102, 24);
    g_icoRevert = loadSz(103, 24);
    g_icoPlay = loadSz(104, 22);
    g_icoReopen = loadSz(105, 16);
    g_icoRefresh = loadSz(106, 15);
}

void CreateFonts() {
    DestroyFonts();
    g_fH1 = MakeFont(22, FW_BOLD, L"Tahoma");
    g_fCardTitle = MakeFont(14, FW_BOLD, L"Tahoma");
    g_fBody = MakeFont(12, FW_NORMAL, L"Tahoma");
    g_fSmall = MakeFont(11, FW_NORMAL, L"Tahoma");
    g_fLabel = MakeFont(11, FW_BOLD, L"Tahoma");
    g_fBtn = MakeFont(12, FW_BOLD, L"Tahoma");
    g_fMono = MakeFont(11, FW_NORMAL, L"Consolas");
    UpdateEditBrush();
    if (g_pathEdit) {
        SendMessageW(g_pathEdit, WM_SETFONT, reinterpret_cast<WPARAM>(g_fBody), TRUE);
    }
}

Gdiplus::Color ToGp(COLORREF c, BYTE a = 255) {
    return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

void AddRoundRectPath(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r) {
    float d = r * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;
    if (d <= 0.5f) {
        path.AddRectangle(Gdiplus::RectF(x, y, w, h));
        return;
    }
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void FillGradRound(HDC dc, const RECT& rc, int radius, COLORREF topCol, COLORREF botCol) {
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    Gdiplus::GraphicsPath path;
    AddRoundRectPath(path,
                     static_cast<float>(rc.left),
                     static_cast<float>(rc.top),
                     static_cast<float>(rc.right - rc.left),
                     static_cast<float>(rc.bottom - rc.top),
                     static_cast<float>(radius));
    Gdiplus::LinearGradientBrush brush(
        Gdiplus::PointF(static_cast<float>(rc.left), static_cast<float>(rc.top)),
        Gdiplus::PointF(static_cast<float>(rc.left), static_cast<float>(rc.bottom)),
        ToGp(topCol), ToGp(botCol));
    g.FillPath(&brush, &path);
}

void FillRound(HDC dc, const RECT& rc, int radius, COLORREF color) {
    FillGradRound(dc, rc, radius, color, color);
}

void StrokeRound(HDC dc, const RECT& rc, int radius, COLORREF color, int width = 1) {
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    Gdiplus::GraphicsPath path;
    AddRoundRectPath(path,
                     static_cast<float>(rc.left) + 0.5f,
                     static_cast<float>(rc.top) + 0.5f,
                     static_cast<float>(rc.right - rc.left) - 1.0f,
                     static_cast<float>(rc.bottom - rc.top) - 1.0f,
                     static_cast<float>(radius));
    Gdiplus::Pen pen(ToGp(color), static_cast<float>(width));
    g.DrawPath(&pen, &path);
}

void DrawBevelPanel(HDC dc, const RECT& rc, int radius, bool sunken) {
    const ThemePalette& t = T();
    FillRound(dc, rc, radius, sunken ? t.sunken : t.surface);
    StrokeRound(dc, rc, radius, t.border);
    RECT inner{rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1};
    StrokeRound(dc, inner, (std::max)(1, radius - 1), sunken ? t.bevelDark : t.bevelLight);
}

void DrawXpButtonBg(HDC dc, const RECT& rc, int radius, bool hot, COLORREF accent) {
    const ThemePalette& t = T();
    FillGradRound(dc, rc, radius,
                  hot ? t.surfaceHi : t.surface,
                  hot ? t.surface : t.surfaceGradBot);
    StrokeRound(dc, rc, radius, hot ? accent : t.border);
    RECT inner{rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1};
    StrokeRound(dc, inner, (std::max)(1, radius - 1), t.bevelLight);
}

void StrokeLine(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width = 1) {
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen pen(ToGp(color), static_cast<float>(width));
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&pen, static_cast<float>(x1), static_cast<float>(y1),
               static_cast<float>(x2), static_cast<float>(y2));
}

void DrawLabel(HDC dc, const wchar_t* text, int len, const RECT& rc,
               COLORREF color, HFONT font, UINT flags) {
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    HFONT old = static_cast<HFONT>(SelectObject(dc, font));
    RECT copy = rc;
    DrawTextW(dc, text, len, &copy, flags);
    SelectObject(dc, old);
}

void DrawLabel(HDC dc, const wchar_t* text, const RECT& rc,
               COLORREF color, HFONT font, UINT flags) {
    DrawLabel(dc, text, -1, rc, color, font, flags);
}

void DrawLabel(HDC dc, const std::wstring& text, const RECT& rc,
               COLORREF color, HFONT font, UINT flags) {
    DrawLabel(dc, text.c_str(), static_cast<int>(text.size()), rc, color, font, flags);
}

void DrawCenteredIcon(HDC dc, HICON icon, const RECT& rc, int pxSize) {
    if (!icon) return;
    const int sz = S(pxSize);
    const int x = rc.left + ((rc.right - rc.left) - sz) / 2;
    const int y = rc.top + ((rc.bottom - rc.top) - sz) / 2;
    DrawIconEx(dc, x, y, icon, sz, sz, 0, nullptr, DI_NORMAL);
}

void DrawProgressBar(HDC dc, const RECT& rc, int pct, COLORREF fillCol) {
    const ThemePalette& t = T();
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    FillRound(dc, rc, S(3), t.sunken);
    StrokeRound(dc, rc, S(3), t.border);
    if (pct > 0) {
        int pad = S(2);
        int innerW = (rc.right - rc.left) - pad * 2;
        int w = (innerW * pct) / 100;
        if (w < S(6) && innerW >= S(6)) w = S(6);
        RECT fill{rc.left + pad, rc.top + pad,
                  (std::min)(rc.left + pad + w, rc.right - pad), rc.bottom - pad};
        FillGradRound(dc, fill, S(2), fillCol, fillCol);
    }
}

void PaintTitleBarAndTabs(HDC dc) {
    const ThemePalette& t = T();

    // XP-style title bar with metallic gradient
    RECT titleBar{0, 0, S(kDesignW), S(40)};
    FillGradRound(dc, titleBar, 0, t.titleTop, t.titleBot);
    StrokeLine(dc, 0, S(40), S(kDesignW), S(40), t.frameBorder);

    RECT mark{S(12), S(10), S(32), S(30)};
    DrawCenteredIcon(dc, g_icoApp, mark, 20);

    RECT title{S(40), S(8), S(360), S(32)};
    DrawLabel(dc, L"Scarlett Plus  •  0.1.4 • Derxan", title, t.titleText, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // XP minimize button
    RECT btnMin = RectOf(ID_MIN);
    DrawXpButtonBg(dc, btnMin, S(4), g_hot == ID_MIN, t.accent);
    int cxMin = (btnMin.left + btnMin.right) / 2;
    int cyMin = (btnMin.top + btnMin.bottom) / 2 + S(3);
    StrokeLine(dc, cxMin - S(4), cyMin, cxMin + S(4), cyMin, t.text, S(2));

    // Classic XP red close button
    RECT btnClose = RectOf(ID_CLOSE);
    FillGradRound(dc, btnClose, S(4),
                  g_hot == ID_CLOSE ? RGB(245, 118, 100) : t.closeRedTop,
                  t.closeRedBot);
    StrokeRound(dc, btnClose, S(4), RGB(130, 30, 26));
    int cxC = (btnClose.left + btnClose.right) / 2;
    int cyC = (btnClose.top + btnClose.bottom) / 2;
    StrokeLine(dc, cxC - S(4), cyC - S(4), cxC + S(4), cyC + S(4), RGB(255, 255, 255), S(2));
    StrokeLine(dc, cxC + S(4), cyC - S(4), cxC - S(4), cyC + S(4), RGB(255, 255, 255), S(2));

    // XP content panel (classic TabControl body)
    RECT bodyPanel{S(16), S(75), S(kDesignW - 16), S(kDesignH - 16)};
    DrawBevelPanel(dc, bodyPanel, S(4), false);

    auto paintXpTab = [&](int id, const wchar_t* label, bool active) {
        RECT rc = RectOf(id);
        bool hot = ItemEnabled(id) && g_hot == id;
        if (active) {
            RECT activeRc{rc.left, rc.top - S(2), rc.right, rc.bottom + S(2)};
            FillGradRound(dc, activeRc, S(4), t.surfaceHi, t.surface);
            StrokeRound(dc, activeRc, S(4), t.border);
            StrokeLine(dc, activeRc.left + S(2), activeRc.top + S(1),
                       activeRc.right - S(2), activeRc.top + S(1), t.accent, S(2));
            // Connects the active tab seamlessly to the panel below
            StrokeLine(dc, activeRc.left + S(1), S(75), activeRc.right - S(1), S(75), t.surface, S(3));
        } else {
            FillGradRound(dc, rc, S(4), hot ? t.surface : t.surfaceGradBot, t.bg);
            StrokeRound(dc, rc, S(4), t.border);
        }
        DrawLabel(dc, label, rc, active ? t.text : t.muted,
                  active ? g_fBtn : g_fBody, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    };

    paintXpTab(ID_TAB_MAIN, L(i18n::STR_TAB_MAIN), g_view == 0);
    paintXpTab(ID_TAB_MONITOR, L(i18n::STR_TAB_MONITOR), g_view == 1);
    paintXpTab(ID_TAB_SETTINGS, L(i18n::STR_TAB_SETTINGS), g_view == 2);

    // Status pill in the tab bar area
    RECT pill{S(kDesignW - 180), S(49), S(kDesignW - 20), S(71)};
    COLORREF color;
    if (g_busy) {
        static const wchar_t* const dots[] = {L"", L".", L"..", L"..."};
        std::wstring label = std::wstring(L(i18n::STR_PILL_APPLYING)) + dots[g_dots];
        color = t.accent;
        FillRound(dc, pill, S(4), t.surface);
        StrokeRound(dc, pill, S(4), color);
        DrawLabel(dc, label, pill, color, g_fLabel, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        const wchar_t* label = g_boostActive ? L(i18n::STR_PILL_MAX_MODE)
                                             : L(i18n::STR_PILL_STANDARD);
        color = g_boostActive ? t.orange : t.green;
        FillRound(dc, pill, S(4), t.surface);
        StrokeRound(dc, pill, S(4), color);
        DrawLabel(dc, label, pill, color, g_fLabel, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void PaintCard(HDC dc, int id, COLORREF accent, const wchar_t* title,
               const wchar_t* subtitle) {
    const ThemePalette& t = T();
    RECT rc = RectOf(id);
    if (rc.right <= rc.left) return;

    bool enabled = ItemEnabled(id);
    bool hot = enabled && g_hot == id;

    DrawXpButtonBg(dc, rc, S(6), hot, accent);

    int size = S(44);
    RECT chip{rc.left + S(16), rc.top + ((rc.bottom - rc.top) - size) / 2,
              rc.left + S(16) + size, rc.top + ((rc.bottom - rc.top) - size) / 2 + size};
    DrawBevelPanel(dc, chip, S(6), true);

    HICON icon = (id == ID_BOOST) ? g_icoBoost
                 : (id == ID_REVERT) ? g_icoRevert
                 : (id == ID_SCARLETT) ? g_icoPlay : nullptr;
    DrawCenteredIcon(dc, icon, chip, (id == ID_SCARLETT) ? 22 : 24);

    int textLeft = chip.right + S(14);
    RECT titleRc{textLeft, rc.top + S(20), rc.right - S(36), rc.top + S(44)};
    DrawLabel(dc, title, titleRc, enabled ? t.text : t.dim, g_fCardTitle,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT subRc{textLeft, rc.top + S(46), rc.right - S(36), rc.top + S(68)};
    DrawLabel(dc, subtitle, subRc, enabled ? t.muted : t.dim, g_fSmall,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    RECT arrowRc{rc.right - S(32), rc.top, rc.right - S(10), rc.bottom};
    DrawLabel(dc, L"›", arrowRc, hot ? accent : t.dim, g_fH1,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void PaintSmallButton(HDC dc, int id, const wchar_t* label, COLORREF accent) {
    const ThemePalette& t = T();
    RECT rc = RectOf(id);
    if (rc.right <= rc.left) return;
    bool enabled = ItemEnabled(id);
    bool hot = enabled && g_hot == id;

    DrawXpButtonBg(dc, rc, S(5), hot, accent);

    HICON icon = (id == ID_REOPEN) ? g_icoReopen
                 : (id == ID_MON_REFRESH) ? g_icoRefresh : nullptr;
    if (icon) {
        RECT icoRc{rc.left + S(10), rc.top, rc.left + S(30), rc.bottom};
        DrawCenteredIcon(dc, icon, icoRc, (id == ID_REOPEN) ? 16 : 15);
        RECT txtRc{rc.left + S(26), rc.top, rc.right - S(6), rc.bottom};
        DrawLabel(dc, label, txtRc, enabled ? t.text : t.dim, g_fBtn,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        DrawLabel(dc, label, rc, enabled ? t.text : t.dim, g_fBtn,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void PaintLogPanel(HDC dc) {
    const ThemePalette& t = T();
    RECT rc{S(578), S(152), S(kDesignW - 30), S(558)};
    DrawBevelPanel(dc, rc, S(5), true);

    RECT head{rc.left + S(14), rc.top + S(10), rc.right - S(14), rc.top + S(30)};
    DrawLabel(dc, L(i18n::STR_LOG_HEADER), head, t.muted, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    StrokeLine(dc, rc.left + S(12), rc.top + S(34), rc.right - S(12), rc.top + S(34), t.border);

    int x = rc.left + S(14);
    int y = rc.top + S(44);
    int lineHeight = S(17);
    int maxWidth = rc.right - S(12) - x;
    int capacity = (rc.bottom - S(10) - y) / lineHeight;
    if (capacity < 1) return;

    if (g_log.empty()) {
        RECT emptyRc{x, y, x + maxWidth, y + lineHeight};
        DrawLabel(dc, L(i18n::STR_LOG_EMPTY), emptyRc, t.dim, g_fMono,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        return;
    }

    int start = static_cast<int>(g_log.size()) > capacity
                    ? static_cast<int>(g_log.size()) - capacity
                    : 0;
    HRGN clip = CreateRectRgn(rc.left + S(4), y - S(2), rc.right - S(4), rc.bottom - S(4));
    SelectClipRgn(dc, clip);

    for (int i = start; i < static_cast<int>(g_log.size()); ++i) {
        RECT lineRc{x, y, x + maxWidth, y + lineHeight};
        bool last = (i == static_cast<int>(g_log.size()) - 1);
        DrawLabel(dc, g_log[i], lineRc, last ? t.text : t.muted, g_fMono,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        y += lineHeight;
    }

    SelectClipRgn(dc, nullptr);
    DeleteObject(clip);
}

void PaintMainView(HDC dc) {
    const ThemePalette& t = T();
    RECT head{S(30), S(90), S(700), S(118)};
    DrawLabel(dc, L(i18n::STR_MAIN_TITLE), head, t.text, g_fH1,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT sub{S(30), S(120), S(900), S(142)};
    std::wstring telText =
        std::wstring(L(i18n::STR_TEL_FREE_RAM)) + std::to_wstring(g_tel.availRamMb) + L" / " +
        std::to_wstring(g_tel.totalRamMb) + L" MB (" +
        std::to_wstring(g_tel.ramLoadPct) + L(i18n::STR_TEL_IN_USE) + L")   •   " +
        L(i18n::STR_TEL_CPU) + std::to_wstring(g_tel.cpuLoadPct) + L"%   •   " +
        L(i18n::STR_TEL_PROCESSES) + std::to_wstring(g_tel.processCount);
    DrawLabel(dc, telText, sub, t.muted, g_fBody, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    PaintCard(dc, ID_BOOST, t.orange, L(i18n::STR_CARD_BOOST_TITLE),
              L(i18n::STR_CARD_BOOST_SUB));
    PaintCard(dc, ID_REVERT, t.accent, L(i18n::STR_CARD_REVERT_TITLE),
              L(i18n::STR_CARD_REVERT_SUB));
    PaintCard(dc, ID_SCARLETT, t.green, L(i18n::STR_CARD_SCARLETT_TITLE),
              g_cfg.scarlettPath.empty() ? L(i18n::STR_CARD_SCARLETT_NONE)
                                         : g_cfg.scarlettPath.c_str());

    PaintSmallButton(dc, ID_REOPEN, L(i18n::STR_BTN_REOPEN), t.accent);
    PaintLogPanel(dc);

    RECT foot{S(30), S(568), S(640), S(592)};
    std::wstring footText = std::wstring(StatusText()) + L"  •  v" + kAppVersion + L"  •  " +
                            L(g_elevated ? i18n::STR_ELEV_ADMIN : i18n::STR_ELEV_USER);
    DrawLabel(dc, footText, foot, t.dim, g_fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

void PaintMetricCard(HDC dc, const RECT& rc, const std::wstring& title,
                     const std::wstring& bigVal, const std::wstring& subVal,
                     int pct, COLORREF accent) {
    const ThemePalette& t = T();
    DrawBevelPanel(dc, rc, S(5), false);

    RECT tRc{rc.left + S(12), rc.top + S(10), rc.right - S(74), rc.top + S(28)};
    DrawLabel(dc, title, tRc, t.muted, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    RECT vRc{rc.right - S(80), rc.top + S(8), rc.right - S(12), rc.top + S(32)};
    DrawLabel(dc, bigVal, vRc, accent, g_fCardTitle,
              DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    RECT sRc{rc.left + S(12), rc.top + S(34), rc.right - S(12), rc.top + S(54)};
    DrawLabel(dc, subVal, sRc, t.text, g_fSmall,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    if (pct >= 0) {
        RECT bar{rc.left + S(12), rc.bottom - S(18), rc.right - S(12), rc.bottom - S(10)};
        DrawProgressBar(dc, bar, pct, accent);
    }
}

void PaintMonitorView(HDC dc) {
    const ThemePalette& t = T();
    RECT head{S(30), S(88), S(600), S(114)};
    DrawLabel(dc, L(i18n::STR_MON_TITLE), head, t.text, g_fCardTitle,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT sub{S(30), S(112), S(880), S(130)};
    DrawLabel(dc, L(i18n::STR_MON_SUB),
              sub, t.muted, g_fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int gap = S(10);
    const int cardW = (S(kDesignW - 60) - gap * 2) / 3;
    const int cardH = S(82);
    const int y0 = S(138);
    const int y1 = y0 + cardH + gap;

    auto cardRect = [&](int col, int row) -> RECT {
        int l = S(30) + col * (cardW + gap);
        int tTop = (row == 0) ? y0 : y1;
        return {l, tTop, l + cardW, tTop + cardH};
    };

    PaintMetricCard(dc, cardRect(0, 0), L(i18n::STR_MON_CPU),
                    std::to_wstring(g_mon.cpuPct) + L"%",
                    std::wstring(L(i18n::STR_MON_ACTIVE_PROCS)) +
                        std::to_wstring(g_mon.totalProcessCount),
                    g_mon.cpuPct, t.accent);

    std::wstring ramSub = FmtFixed1(static_cast<double>(g_mon.ramUsedMb) / 1024.0) + L" / " +
                          FmtFixed1(static_cast<double>(g_mon.ramTotalMb) / 1024.0) + L" GB";
    PaintMetricCard(dc, cardRect(1, 0), L(i18n::STR_MON_RAM),
                    std::to_wstring(g_mon.ramPct) + L"%",
                    ramSub, g_mon.ramPct, t.green);

    std::wstring diskSub = std::wstring(L(i18n::STR_MON_DISK_READ_PREFIX)) +
                           FmtFixed1(g_mon.diskReadMBs) + L" MB/s   •   " +
                           L(i18n::STR_MON_DISK_WRITE_PREFIX) +
                           FmtFixed1(g_mon.diskWriteMBs) + L" MB/s";
    PaintMetricCard(dc, cardRect(2, 0), L(i18n::STR_MON_DISK),
                    std::to_wstring(g_mon.diskPct) + L"%",
                    diskSub, g_mon.diskPct, t.orange);

    double mbpsDown = (g_mon.netDownKBs * 8.0) / 1024.0;
    std::wstring netSub = L"↓ " + FmtNetSpeed(g_mon.netDownKBs) +
                          L"   •   ↑ " + FmtNetSpeed(g_mon.netUpKBs);
    PaintMetricCard(dc, cardRect(0, 1), L(i18n::STR_MON_NETWORK),
                    FmtFixed1(mbpsDown) + L" Mbps",
                    netSub, -1, t.cyan);

    if (!g_mon.gpus.empty()) {
        const GpuInfo& g0 = g_mon.gpus[0];
        std::wstring g0Sub = L"VRAM: " + std::to_wstring(g0.vramUsedMb) + L" / " +
                             std::to_wstring(g0.vramTotalMb) + L" MB";
        PaintMetricCard(dc, cardRect(1, 1), L"GPU 0 • " + g0.name,
                        std::to_wstring(g0.usagePct) + L"%",
                        g0Sub, g0.usagePct, t.purple);
    } else {
        PaintMetricCard(dc, cardRect(1, 1), L"GPU 0", L"—",
                        L(i18n::STR_MON_NO_GPU0), -1, t.dim);
    }

    if (g_mon.gpus.size() >= 2) {
        const GpuInfo& g1 = g_mon.gpus[1];
        std::wstring g1Sub = L"VRAM: " + std::to_wstring(g1.vramUsedMb) + L" / " +
                             std::to_wstring(g1.vramTotalMb) + L" MB";
        PaintMetricCard(dc, cardRect(2, 1), L"GPU 1 • " + g1.name,
                        std::to_wstring(g1.usagePct) + L"%",
                        g1Sub, g1.usagePct, t.purple);
    } else {
        PaintMetricCard(dc, cardRect(2, 1), L"GPU 1", L"—",
                        L(i18n::STR_MON_NO_GPU1), -1, t.dim);
    }

    RECT listTitle{S(30), S(328), S(620), S(352)};
    std::wstring listTitleText =
        std::wstring(L(i18n::STR_MON_OPEN_PROCS)) + L" (" +
        std::to_wstring(g_mon.totalProcessCount) + L")  •  " +
        L(i18n::STR_MON_CLICK_EXPAND);
    DrawLabel(dc, listTitleText, listTitle, t.muted, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    PaintSmallButton(dc, ID_MON_REFRESH, L(i18n::STR_MON_REFRESH), t.accent);

    RECT box{S(30), S(360), S(kDesignW - 30), S(590)};
    DrawBevelPanel(dc, box, S(5), true);

    RECT hdr{box.left + S(12), box.top + S(6), box.right - S(12), box.top + S(26)};
    DrawLabel(dc, L(i18n::STR_MON_COL_PROC), hdr, t.dim, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawLabel(dc, L(i18n::STR_MON_COL_RAM), hdr, t.dim, g_fLabel,
              DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    StrokeLine(dc, box.left + S(10), box.top + S(28), box.right - S(10), box.top + S(28), t.border);

    g_procHits.clear();
    const int listTop = box.top + S(32);
    const int listBottom = box.bottom - S(6);
    const int rowH = S(24);

    int totalRows = 0;
    for (const ProcessGroup& grp : g_mon.processes) {
        ++totalRows;
        if (g_expandedProcs.count(grp.lowerName)) {
            totalRows += static_cast<int>(grp.instances.size());
        }
    }
    int visibleH = listBottom - listTop;
    int totalH = totalRows * rowH;
    g_procMaxScroll = (totalH > visibleH) ? (totalH - visibleH) : 0;
    if (g_procScroll > g_procMaxScroll) g_procScroll = g_procMaxScroll;
    if (g_procScroll < 0) g_procScroll = 0;

    HRGN clip = CreateRectRgn(box.left + S(4), listTop, box.right - S(4), listBottom);
    SelectClipRgn(dc, clip);

    int y = listTop - g_procScroll;
    for (const ProcessGroup& grp : g_mon.processes) {
        const bool expanded = g_expandedProcs.count(grp.lowerName) > 0;
        RECT rowRc{box.left + S(8), y, box.right - S(12), y + rowH};

        if (rowRc.bottom > listTop && rowRc.top < listBottom) {
            if (expanded) {
                FillRound(dc, rowRc, S(4), t.surface);
            }
            std::wstring arrow = expanded ? L"▾  " : L"▸  ";
            std::wstring label = arrow + grp.name + L"  (" +
                                 std::to_wstring(grp.instances.size()) + L")";
            RECT nameRc{rowRc.left + S(8), rowRc.top, rowRc.right - S(120), rowRc.bottom};
            DrawLabel(dc, label, nameRc, t.text, g_fBody,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

            RECT ramRc{rowRc.right - S(115), rowRc.top, rowRc.right - S(8), rowRc.bottom};
            DrawLabel(dc, FmtRamKb(grp.totalRamKb), ramRc, t.accent, g_fMono,
                      DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            RECT hitRc = rowRc;
            if (hitRc.top < listTop) hitRc.top = listTop;
            if (hitRc.bottom > listBottom) hitRc.bottom = listBottom;
            if (hitRc.bottom > hitRc.top) {
                g_procHits.push_back({hitRc, grp.lowerName});
            }
        }
        y += rowH;

        if (expanded) {
            for (const ProcessInstance& inst : grp.instances) {
                RECT subRc{box.left + S(30), y, box.right - S(12), y + rowH};
                if (subRc.bottom > listTop && subRc.top < listBottom) {
                    std::wstring detail = L"PID " + std::to_wstring(inst.pid) +
                                          L"   •   " + L(i18n::STR_MON_SESSION) + L" " +
                                          std::to_wstring(inst.sessionId);
                    RECT dRc{subRc.left + S(8), subRc.top, subRc.right - S(120), subRc.bottom};
                    DrawLabel(dc, detail, dRc, t.muted, g_fMono,
                              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    RECT rRc{subRc.right - S(115), subRc.top, subRc.right - S(8), subRc.bottom};
                    DrawLabel(dc, FmtRamKb(inst.ramKb), rRc, t.muted, g_fMono,
                              DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                }
                y += rowH;
            }
        }
    }

    SelectClipRgn(dc, nullptr);
    DeleteObject(clip);
}

void PaintCheck(HDC dc, int id, const wchar_t* label, bool checked) {
    const ThemePalette& t = T();
    RECT rc = RectOf(id);
    if (rc.right <= rc.left) return;

    int box = S(18);
    int top = rc.top + ((rc.bottom - rc.top) - box) / 2;
    RECT boxRc{rc.left, top, rc.left + box, top + box};

    bool hot = g_hot == id;
    DrawBevelPanel(dc, boxRc, S(3), true);
    if (hot) StrokeRound(dc, boxRc, S(3), t.accent);

    if (checked) {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen pen(ToGp(t.accent), static_cast<float>(S(2)));
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        Gdiplus::PointF pts[3] = {
            {static_cast<float>(boxRc.left + S(4)), static_cast<float>(boxRc.top + S(9))},
            {static_cast<float>(boxRc.left + S(8)), static_cast<float>(boxRc.top + S(13))},
            {static_cast<float>(boxRc.left + S(14)), static_cast<float>(boxRc.top + S(5))}
        };
        g.DrawLines(&pen, pts, 3);
    }

    RECT textRc{boxRc.right + S(12), rc.top, rc.right, rc.bottom};
    DrawLabel(dc, label, textRc, checked ? t.text : t.muted, g_fBody,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

void PaintLangOption(HDC dc, int id, const wchar_t* label, bool selected) {
    const ThemePalette& t = T();
    RECT rc = RectOf(id);
    if (rc.right <= rc.left) return;

    bool hot = g_hot == id;
    if (selected) {
        FillGradRound(dc, rc, S(4), t.surfaceHi, t.surface);
        StrokeRound(dc, rc, S(4), t.accent);
    } else {
        DrawXpButtonBg(dc, rc, S(4), hot, t.accent);
    }

    // Crisp radio indicator
    const int d = S(14);
    const float rx = static_cast<float>(rc.left + S(10));
    const float ry = static_cast<float>(rc.top + ((rc.bottom - rc.top) - d) / 2);
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::SolidBrush bgBrush(ToGp(t.sunken));
        g.FillEllipse(&bgBrush, rx, ry, static_cast<float>(d), static_cast<float>(d));
        Gdiplus::Pen ringPen(ToGp(selected ? t.accent : t.border), 1.5f);
        g.DrawEllipse(&ringPen, rx, ry, static_cast<float>(d), static_cast<float>(d));
        if (selected) {
            const float pad = static_cast<float>(S(3));
            const float inner = static_cast<float>(d) - pad * 2.0f;
            Gdiplus::SolidBrush dotBrush(ToGp(t.accent));
            g.FillEllipse(&dotBrush, rx + pad, ry + pad, inner, inner);
        }
    }

    RECT textRc{rc.left + S(32), rc.top, rc.right - S(8), rc.bottom};
    DrawLabel(dc, label, textRc, selected ? t.text : t.muted,
              selected ? g_fBtn : g_fBody,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

void PaintSettingsView(HDC dc) {
    const ThemePalette& t = T();
    RECT head{S(30), S(90), S(700), S(118)};
    DrawLabel(dc, L(i18n::STR_SET_TITLE), head, t.text, g_fH1,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT sub{S(30), S(118), S(860), S(140)};
    DrawLabel(dc, L(i18n::STR_SET_SUB),
              sub, t.muted, g_fBody, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT label{S(30), S(152), S(700), S(172)};
    DrawLabel(dc, L(i18n::STR_SET_PATH_LABEL), label, t.muted, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT field{S(30), S(178), S(708), S(212)};
    DrawBevelPanel(dc, field, S(4), true);

    PaintSmallButton(dc, ID_BROWSE, L(i18n::STR_SET_BROWSE), t.accent);

    PaintCheck(dc, ID_CHK_EXPLORER, L(i18n::STR_SET_CHK_EXPLORER), g_edit.closeExplorer);
    PaintCheck(dc, ID_CHK_POWER, L(i18n::STR_SET_CHK_POWER), g_edit.powerPlan);
    PaintCheck(dc, ID_CHK_SERVICES, L(i18n::STR_SET_CHK_SERVICES), g_edit.stopServices);
    PaintCheck(dc, ID_CHK_TRIM, L(i18n::STR_SET_CHK_TRIM), g_edit.trimMemory);
    PaintCheck(dc, ID_CHK_ANIM, L(i18n::STR_SET_CHK_ANIM), g_edit.disableAnimations);
    PaintCheck(dc, ID_CHK_AUTOBOOST, L(i18n::STR_SET_CHK_AUTOBOOST), g_edit.autoBoost);
    PaintCheck(dc, ID_CHK_REOPEN, L(i18n::STR_SET_CHK_REOPEN), g_edit.reopenApps);
    PaintCheck(dc, ID_CHK_HIGHPRIO, L(i18n::STR_SET_CHK_HIGHPRIO), g_edit.highPriorityScarlett);

    // Language selector panel on the right
    RECT langBox{S(640), S(232), S(908), S(426)};
    DrawBevelPanel(dc, langBox, S(5), true);

    RECT langLbl{S(654), S(242), S(894), S(264)};
    DrawLabel(dc, L(i18n::STR_SET_LANG_LABEL), langLbl, t.muted, g_fLabel,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    PaintLangOption(dc, ID_LANG_EN, i18n::kLangNativeNames[0], g_edit.language == Language::En);
    PaintLangOption(dc, ID_LANG_ES, i18n::kLangNativeNames[1], g_edit.language == Language::Es);
    PaintLangOption(dc, ID_LANG_PT_BR, i18n::kLangNativeNames[2], g_edit.language == Language::PtBr);
    PaintLangOption(dc, ID_LANG_FR, i18n::kLangNativeNames[3], g_edit.language == Language::Fr);

    RECT langNote{S(640), S(434), S(908), S(454)};
    DrawLabel(dc, L(i18n::STR_SET_LANG_NOTE), langNote, t.dim, g_fSmall,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    PaintSmallButton(dc, ID_SAVE, L(i18n::STR_SET_SAVE), t.accent);
    PaintSmallButton(dc, ID_CANCEL, L(i18n::STR_SET_CANCEL), t.muted);

    RECT foot{S(30), S(568), S(900), S(592)};
    DrawLabel(dc, L(i18n::STR_SET_WHITELIST_HINT),
              foot, t.dim, g_fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

void PaintWindow(HDC dc, const RECT& client) {
    const ThemePalette& t = T();
    HBRUSH background = CreateSolidBrush(t.bg);
    FillRect(dc, &client, background);
    DeleteObject(background);

    // Classic XP window border frame
    StrokeRound(dc, client, 0, t.frameBorder, S(2));

    PaintTitleBarAndTabs(dc);
    if (g_view == 0) {
        PaintMainView(dc);
    } else if (g_view == 1) {
        PaintMonitorView(dc);
    } else {
        PaintSettingsView(dc);
    }
}

void StartJob(int type) {
    if (g_busy) return;
    g_busy = true;
    g_status = STATUS_RUNNING;
    SetTimer(g_hwnd, TIMER_ANIM, 400, nullptr);

    auto* job = new JobParam{g_hwnd, type};
    HANDLE thread = CreateThread(nullptr, 0, JobThread, job, 0, nullptr);
    if (thread) {
        CloseHandle(thread);
    } else {
        delete job;
        g_busy = false;
        g_status = STATUS_ERROR;
        AddLog(L(i18n::STR_LOG_JOB_ERR));
    }
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

void BrowseScript() {
    wchar_t file[MAX_PATH * 2] = {};
    if (!g_edit.scarlettPath.empty()) {
        const size_t maxChars = (sizeof(file) / sizeof(file[0])) - 1;
        const size_t count = (std::min)(g_edit.scarlettPath.size(), maxChars);
        for (size_t i = 0; i < count; ++i) {
            file[i] = g_edit.scarlettPath[i];
        }
        file[count] = L'\0';
    }

    std::wstring filter;
    filter += L(i18n::STR_FILTER_SCRIPTS);
    filter.push_back(L'\0');
    filter += L"*.cmd;*.bat;*.exe";
    filter.push_back(L'\0');
    filter += L(i18n::STR_FILTER_ALL_FILES);
    filter.push_back(L'\0');
    filter += L"*.*";
    filter.push_back(L'\0');
    filter.push_back(L'\0');

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFile = file;
    ofn.nMaxFile = static_cast<DWORD>(sizeof(file) / sizeof(file[0]));
    ofn.lpstrFilter = filter.c_str();
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn)) {
        g_edit.scarlettPath = file;
        SetWindowTextW(g_pathEdit, g_edit.scarlettPath.c_str());
        InvalidateRect(g_hwnd, nullptr, FALSE);
    }
}

void OnButton(int id) {
    switch (id) {
    case ID_MIN:
        ShowWindow(g_hwnd, SW_MINIMIZE);
        return;
    case ID_CLOSE:
        PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
        return;
    case ID_TAB_MAIN:
        g_view = 0;
        g_tel = SampleTelemetry();
        break;
    case ID_TAB_MONITOR:
        g_view = 1;
        g_mon = SampleMonitor(true);
        break;
    case ID_TAB_SETTINGS:
        g_edit = g_cfg;
        g_view = 2;
        SetWindowTextW(g_pathEdit, g_edit.scarlettPath.c_str());
        break;
    case ID_MON_REFRESH:
        g_mon = SampleMonitor(true);
        break;
    case ID_BOOST:
        if (MessageBoxW(g_hwnd, L(i18n::STR_DLG_BOOST_CONFIRM),
                        kAppName, MB_OKCANCEL | MB_ICONWARNING | MB_DEFBUTTON2) != IDOK) {
            return;
        }
        g_view = 0;
        StartJob(JOB_BOOST);
        break;
    case ID_REVERT:
        g_view = 0;
        StartJob(JOB_REVERT);
        break;
    case ID_SCARLETT:
        g_view = 0;
        StartJob(JOB_SCARLETT);
        break;
    case ID_REOPEN:
        StartJob(JOB_REOPEN);
        break;
    case ID_BROWSE:
        BrowseScript();
        return;
    case ID_SAVE: {
        wchar_t buffer[1024] = {};
        GetWindowTextW(g_pathEdit, buffer, 1024);
        g_edit.scarlettPath = TrimStr(buffer);
        g_cfg = g_edit;
        SaveConfig();
        g_view = 0;
        AddLog(i18n::Tr(i18n::STR_LOG_SAVED));
        break;
    }
    case ID_CANCEL:
        g_edit = g_cfg;
        g_view = 0;
        break;
    case ID_CHK_EXPLORER:
        g_edit.closeExplorer = !g_edit.closeExplorer;
        break;
    case ID_CHK_POWER:
        g_edit.powerPlan = !g_edit.powerPlan;
        break;
    case ID_CHK_SERVICES:
        g_edit.stopServices = !g_edit.stopServices;
        break;
    case ID_CHK_TRIM:
        g_edit.trimMemory = !g_edit.trimMemory;
        break;
    case ID_CHK_ANIM:
        g_edit.disableAnimations = !g_edit.disableAnimations;
        break;
    case ID_CHK_AUTOBOOST:
        g_edit.autoBoost = !g_edit.autoBoost;
        break;
    case ID_CHK_REOPEN:
        g_edit.reopenApps = !g_edit.reopenApps;
        break;
    case ID_CHK_HIGHPRIO:
        g_edit.highPriorityScarlett = !g_edit.highPriorityScarlett;
        break;
    case ID_LANG_EN:
        g_edit.language = Language::En;
        break;
    case ID_LANG_ES:
        g_edit.language = Language::Es;
        break;
    case ID_LANG_PT_BR:
        g_edit.language = Language::PtBr;
        break;
    case ID_LANG_FR:
        g_edit.language = Language::Fr;
        break;
    default:
        return;
    }

    LayoutUi();
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

void SetHot(int id) {
    if (g_hot == id) return;
    g_hot = id;
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

}  // namespace

void InitUiState(DWORD initialDpi, bool elevated) {
    g_dpi = (initialDpi < 96) ? 96 : initialDpi;
    g_elevated = elevated;
    g_cfg.darkTheme = IsSystemDarkTheme();
    g_tel = SampleTelemetry();
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_hwnd = hwnd;
        CreateFonts();
        LoadUiIcons();

        g_pathEdit = CreateWindowExW(
            0, L"EDIT", L"",
            WS_CHILD | ES_AUTOHSCROLL,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(100),
            GetModuleHandleW(nullptr), nullptr);
        SendMessageW(g_pathEdit, WM_SETFONT, reinterpret_cast<WPARAM>(g_fBody), TRUE);
        SendMessageW(g_pathEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                     MAKELPARAM(S(8), S(8)));

        RefreshSnapshotFlags();
        LayoutUi();
        SetTimer(hwnd, TIMER_TELEMETRY, 1500, nullptr);

        AddLog(std::wstring(L"Scarlett Plus v") + kAppVersion +
               i18n::Tr(i18n::STR_LOG_STARTED_SUFFIX));
        if (!g_elevated) {
            AddLog(i18n::Tr(i18n::STR_LOG_NO_ADMIN));
        }
        return 0;
    }

    case WM_SIZE:
        LayoutUi();
        return 0;

    case WM_SETTINGCHANGE: {
        if (lp && wcscmp(reinterpret_cast<const wchar_t*>(lp), L"ImmersiveColorSet") == 0) {
            bool sysDark = IsSystemDarkTheme();
            if (g_cfg.darkTheme != sysDark) {
                g_cfg.darkTheme = sysDark;
                UpdateEditBrush();
                if (g_pathEdit) InvalidateRect(g_pathEdit, nullptr, TRUE);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        return 0;
    }

    case WM_DPICHANGED: {
        g_dpi = HIWORD(wp);
        if (g_dpi < 96) g_dpi = 96;
        CreateFonts();
        LoadUiIcons();
        const auto* suggested = reinterpret_cast<const RECT*>(lp);
        SetWindowPos(hwnd, nullptr,
                     suggested->left, suggested->top,
                     suggested->right - suggested->left,
                     suggested->bottom - suggested->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        LayoutUi();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT client{};
        GetClientRect(hwnd, &client);

        if (client.right > 0 && client.bottom > 0) {
            HDC memDc = CreateCompatibleDC(dc);
            HBITMAP bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
            if (bitmap) {
                HGDIOBJ oldBitmap = SelectObject(memDc, bitmap);
                PaintWindow(memDc, client);
                BitBlt(dc, 0, 0, client.right, client.bottom, memDc, 0, 0, SRCCOPY);
                SelectObject(memDc, oldBitmap);
                DeleteObject(bitmap);
            }
            DeleteDC(memDc);
        }

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd, 0};
        TrackMouseEvent(&track);
        SetHot(HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
        return 0;
    }

    case WM_MOUSELEAVE:
        SetHot(ID_NONE);
        return 0;

    case WM_LBUTTONDOWN: {
        int id = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (id != ID_NONE) {
            SetCapture(hwnd);
            g_hot = id;
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        if (GetCapture() == hwnd) ReleaseCapture();
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);
        int id = HitTest(x, y);
        if (id != ID_NONE) {
            OnButton(id);
            return 0;
        }
        if (g_view == 1) {
            POINT pt{x, y};
            for (const ProcRowHit& hit : g_procHits) {
                if (PtInRect(&hit.rc, pt)) {
                    if (g_expandedProcs.count(hit.lowerName)) {
                        g_expandedProcs.erase(hit.lowerName);
                    } else {
                        g_expandedProcs.insert(hit.lowerName);
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                    break;
                }
            }
        }
        return 0;
    }

    case WM_MOUSEWHEEL: {
        if (g_view == 1) {
            int delta = GET_WHEEL_DELTA_WPARAM(wp);
            g_procScroll -= (delta / WHEEL_DELTA) * S(48);
            if (g_procScroll < 0) g_procScroll = 0;
            if (g_procScroll > g_procMaxScroll) g_procScroll = g_procMaxScroll;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && g_view == 2) OnButton(ID_CANCEL);
        return 0;

    case WM_JOB_LINE: {
        auto* text = reinterpret_cast<std::wstring*>(lp);
        if (text) {
            AddLog(*text);
            delete text;
        }
        return 0;
    }

    case WM_JOB_DONE:
        g_busy = false;
        g_status = (lp == 0) ? STATUS_WARNING : STATUS_READY;
        g_dots = 0;
        KillTimer(hwnd, TIMER_ANIM);
        RefreshSnapshotFlags();
        g_tel = SampleTelemetry();
        LayoutUi();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_TIMER:
        if (wp == TIMER_ANIM) {
            g_dots = (g_dots + 1) % 4;
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (wp == TIMER_TELEMETRY && !IsIconic(hwnd)) {
            if (g_view == 0) {
                g_tel = SampleTelemetry();
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (g_view == 1) {
                g_mon = SampleMonitor(true);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        return 0;

    case WM_CTLCOLOREDIT: {
        const ThemePalette& t = T();
        HDC dc = reinterpret_cast<HDC>(wp);
        SetTextColor(dc, t.text);
        SetBkColor(dc, t.sunken);
        return reinterpret_cast<LRESULT>(g_editBrush);
    }

    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcW(hwnd, msg, wp, lp);
        if (hit == HTCLIENT) {
            POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd, &pt);
            if (pt.y < S(40) && HitTest(pt.x, pt.y) == ID_NONE) return HTCAPTION;
        }
        return hit;
    }

    case WM_CLOSE:
        if (g_busy) {
            MessageBoxW(hwnd, L(i18n::STR_DLG_WAIT_OP), kAppName,
                        MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ANIM);
        KillTimer(hwnd, TIMER_TELEMETRY);
        ShutdownMonitor();
        DestroyIcons();
        DestroyFonts();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
