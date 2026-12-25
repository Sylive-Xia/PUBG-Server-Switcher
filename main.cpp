// PUBG 区服切换 - by Sylive_Xia  (GUI 版)
// 编译: build.bat (MSVC x64)
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <cstdio>

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// ---------------- 双缓冲 ----------------
struct BackBuffer {
    HDC     dc = nullptr;
    HBITMAP bmp = nullptr;
    HBITMAP old = nullptr;
    int     w = 0, h = 0;
};

static void EnsureBuffer(BackBuffer& bb, HDC ref, int w, int h) {
    if (!bb.dc) bb.dc = CreateCompatibleDC(ref);
    if (w != bb.w || h != bb.h) {
        if (bb.bmp) {
            SelectObject(bb.dc, bb.old);
            DeleteObject(bb.bmp);
        }
        bb.bmp = CreateCompatibleBitmap(ref, w, h);
        bb.old = (HBITMAP)SelectObject(bb.dc, bb.bmp);
        bb.w = w;
        bb.h = h;
    }
}

static void ReleaseBuffer(BackBuffer& bb) {
    if (bb.dc) {
        if (bb.bmp) {
            SelectObject(bb.dc, bb.old);
            DeleteObject(bb.bmp);
        }
        DeleteDC(bb.dc);
        bb.dc = nullptr;
        bb.bmp = nullptr;
    }
}


// ---------------- 主题 ----------------
struct Theme {
    const wchar_t* name;
    bool     dark;
    COLORREF bg;       // 窗体背景
    COLORREF header;   // 自绘标题栏
    COLORREF card;     // 卡片
    COLORREF border;   // 描边
    COLORREF text;     // 主文字
    COLORREF muted;    // 次要文字
    COLORREF accent;   // 撞色 1
    COLORREF accent2;  // 撞色 2
    COLORREF statusBg; // 状态卡
};

static const Theme kThemes[] = {
    // 浅色（前 6）
    { L"晨白 · 蓝橙", false, RGB(250, 250, 248), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(228, 231, 238), RGB(20, 24, 31), RGB(110, 118, 131), RGB(37, 99, 235), RGB(249, 115, 22), RGB(251, 251, 253) },
    { L"薄荷 · 蜜桃", false, RGB(244, 250, 248), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(217, 232, 228), RGB(15, 42, 38), RGB(107, 134, 129), RGB(13, 148, 136), RGB(244, 114, 182), RGB(246, 252, 250) },
    { L"雾紫 · 柠檬", false, RGB(248, 246, 255), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(227, 220, 245), RGB(26, 20, 40), RGB(122, 114, 143), RGB(124, 58, 237), RGB(202, 138, 4), RGB(250, 248, 255) },
    { L"奶油 · 莓红", false, RGB(253, 249, 243), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(239, 228, 214), RGB(43, 33, 24), RGB(138, 122, 106), RGB(225, 29, 72), RGB(14, 165, 233), RGB(255, 250, 244) },
    { L"青瓷 · 赤陶", false, RGB(245, 250, 250), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(215, 230, 228), RGB(18, 48, 51), RGB(108, 138, 141), RGB(14, 116, 144), RGB(194, 65, 12), RGB(247, 252, 252) },
    { L"雪松 · 琥珀", false, RGB(250, 250, 247), RGB(255, 255, 255), RGB(255, 255, 255),
      RGB(226, 227, 216), RGB(31, 42, 26), RGB(119, 128, 106), RGB(77, 124, 15), RGB(217, 119, 6), RGB(251, 251, 246) },
    // 深色（后 6）
    { L"午夜 · 电蓝", true, RGB(14, 19, 28), RGB(21, 27, 40), RGB(24, 32, 49),
      RGB(38, 49, 64), RGB(230, 236, 246), RGB(140, 154, 176), RGB(76, 141, 255), RGB(255, 138, 61), RGB(19, 26, 38) },
    { L"石墨 · 霓虹", true, RGB(16, 16, 20), RGB(23, 23, 28), RGB(27, 27, 34),
      RGB(43, 43, 54), RGB(242, 240, 246), RGB(154, 150, 168), RGB(255, 92, 122), RGB(53, 208, 186), RGB(21, 21, 27) },
    { L"深空 · 紫绿", true, RGB(16, 13, 26), RGB(23, 18, 38), RGB(27, 21, 48),
      RGB(46, 37, 69), RGB(237, 232, 248), RGB(150, 142, 172), RGB(167, 139, 250), RGB(52, 211, 153), RGB(21, 16, 36) },
    { L"深海 · 珊瑚", true, RGB(11, 18, 32), RGB(17, 26, 43), RGB(19, 29, 47),
      RGB(35, 48, 74), RGB(227, 236, 248), RGB(134, 152, 180), RGB(34, 211, 238), RGB(251, 113, 133), RGB(16, 24, 39) },
    { L"墨绿 · 铜金", true, RGB(13, 21, 18), RGB(18, 32, 27), RGB(21, 36, 29),
      RGB(36, 56, 47), RGB(230, 242, 234), RGB(136, 162, 150), RGB(52, 211, 153), RGB(245, 158, 11), RGB(16, 28, 22) },
    { L"深夜 · 紫粉", true, RGB(18, 14, 28), RGB(26, 19, 41), RGB(30, 23, 51),
      RGB(51, 39, 73), RGB(237, 230, 250), RGB(156, 144, 184), RGB(192, 132, 252), RGB(244, 114, 182), RGB(22, 16, 39) },
};
static const int kThemeCount = _countof(kThemes);
static int g_themeIdx = 0;
static const Theme& T() { return kThemes[g_themeIdx]; }

// ---------------- 时区数据 ----------------
struct Region {
    wchar_t        key;
    const wchar_t* tzid;
    const wchar_t* name;
    const wchar_t* code;
    const wchar_t* city;
    const wchar_t* utc;
    const wchar_t* label;
    const wchar_t* tzname;
};

static const Region kRegions[] = {
    { L'1', L"China Standard Time",            L"北京时区", L"AS", L"北京", L"UTC+8", L"亚服/东南亚 北京 UTC+8", L"亚服/东南亚 北京 UTC+8" },
    { L'2', L"W. Europe Standard Time",        L"欧服",   L"EU",   L"柏林",   L"UTC+1", L"欧服 柏林 UTC+1",     L"欧服 柏林 UTC+1" },
    { L'3', L"Russian Standard Time",          L"俄服",   L"RU",   L"莫斯科", L"UTC+3", L"俄服 莫斯科 UTC+3",   L"俄服 莫斯科 UTC+3" },
    { L'4', L"Pacific Standard Time",          L"美服",   L"AMER", L"洛杉矶", L"UTC-8", L"美服 洛杉矶 UTC-8",   L"美服 洛杉矶 UTC-8" },
    { L'5', L"E. South America Standard Time", L"南美服", L"AMER", L"圣保罗", L"UTC-3", L"南美服 圣保罗 UTC-3", L"南美服 圣保罗 UTC-3" },
};
static const int kRegionCount = _countof(kRegions);

// ---------------- 权限 ----------------
static bool IsElevated() {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return false;
    TOKEN_ELEVATION el = {};
    DWORD sz = sizeof(el);
    BOOL ok = GetTokenInformation(tok, TokenElevation, &el, sizeof(el), &sz);
    CloseHandle(tok);
    return ok && el.TokenIsElevated;
}

static bool EnablePrivilege(LPCWSTR name) {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok)) return false;
    LUID luid = {};
    bool ok = false;
    if (LookupPrivilegeValueW(nullptr, name, &luid)) {
        TOKEN_PRIVILEGES tp = {};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        ok = AdjustTokenPrivileges(tok, FALSE, &tp, sizeof(tp), nullptr, nullptr) && GetLastError() == ERROR_SUCCESS;
    }
    CloseHandle(tok);
    return ok;
}

// ---------------- 时区 ----------------
static const wchar_t* KnownLabel(const std::wstring& id) {
    for (const auto& r : kRegions) if (id == r.tzid) return r.tzname;
    if (id == L"Tokyo Standard Time")        return L"东京 UTC+9";
    if (id == L"Korea Standard Time")        return L"首尔 UTC+9";
    if (id == L"E. Australia Standard Time") return L"布里斯班 UTC+10";
    return nullptr;
}

static std::wstring CurrentTzId() {
    std::wstring id;
    HKEY hk = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SYSTEM\\CurrentControlSet\\Control\\TimeZoneInformation",
                      0, KEY_READ, &hk) == ERROR_SUCCESS) {
        wchar_t buf[128] = {};
        DWORD sz = sizeof(buf) - sizeof(wchar_t), type = 0;
        if (RegQueryValueExW(hk, L"TimeZoneKeyName", nullptr, &type, (LPBYTE)buf, &sz) == ERROR_SUCCESS) id = buf;
        RegCloseKey(hk);
    }
    return id;
}

static std::wstring OffsetText(LONG minutesEast) {
    wchar_t buf[32];
    const wchar_t sign = minutesEast < 0 ? L'-' : L'+';
    LONG m = minutesEast < 0 ? -minutesEast : minutesEast;
    if (m % 60 == 0) swprintf_s(buf, L"UTC%c%ld", sign, m / 60);
    else             swprintf_s(buf, L"UTC%c%ld:%02ld", sign, m / 60, m % 60);
    return buf;
}

static std::wstring CurrentTzLabel() {
    std::wstring id = CurrentTzId();
    if (const wchar_t* l = KnownLabel(id)) return l;
    std::wstring tail = id.empty() ? L"" : (L"  " + id);
    TIME_ZONE_INFORMATION tzi = {};
    DWORD r = GetTimeZoneInformation(&tzi);
    LONG bias = tzi.Bias + (r == TIME_ZONE_ID_DAYLIGHT ? tzi.DaylightBias : tzi.StandardBias);
    return OffsetText(-bias) + tail;
}

static bool SetTzById(const std::wstring& id) {
    std::wstring key = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones\\" + id;
    HKEY hk = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return false;

    BYTE tzi[64] = {};
    DWORD sz = (DWORD)sizeof(tzi), type = 0;
    if (RegQueryValueExW(hk, L"TZI", nullptr, &type, tzi, &sz) != ERROR_SUCCESS || sz < 44) {
        RegCloseKey(hk);
        return false;
    }
    wchar_t stdName[64] = {}, dltName[64] = {};
    DWORD s1 = (DWORD)sizeof(stdName) - 2, s2 = (DWORD)sizeof(dltName) - 2;
    RegQueryValueExW(hk, L"Std", nullptr, &type, (LPBYTE)stdName, &s1);
    RegQueryValueExW(hk, L"Dlt", nullptr, &type, (LPBYTE)dltName, &s2);
    RegCloseKey(hk);

    const LONG* p = (const LONG*)tzi;
    TIME_ZONE_INFORMATION t = {};
    t.Bias         = p[0];
    t.StandardBias = p[1];
    t.DaylightBias = p[2];
    memcpy(&t.StandardDate, tzi + 12, sizeof(SYSTEMTIME));
    memcpy(&t.DaylightDate, tzi + 28, sizeof(SYSTEMTIME));
    wcscpy_s(t.StandardName, stdName);
    wcscpy_s(t.DaylightName, dltName);

    if (!EnablePrivilege(SE_TIME_ZONE_NAME)) return false;
    BOOL ok = SetTimeZoneInformation(&t);
    if (ok) {
        HKEY hk2 = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                          L"SYSTEM\\CurrentControlSet\\Control\\TimeZoneInformation",
                          0, KEY_SET_VALUE, &hk2) == ERROR_SUCCESS) {
            RegSetValueExW(hk2, L"TimeZoneKeyName", 0, REG_SZ,
                           (const BYTE*)id.c_str(),
                           (DWORD)((id.size() + 1) * sizeof(wchar_t)));
            RegCloseKey(hk2);
        }
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                            (LPARAM)L"System\\CurrentControlSet\\Control\\TimeZoneInformation",
                            SMTO_ABORTIFHUNG, 1000, nullptr);
    }
    return ok != FALSE;
}

static bool SetTzByTzutil(const std::wstring& id) {
    std::wstring cmd = L"tzutil /s \"" + id + L"\"";
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return false;
    WaitForSingleObject(pi.hProcess, 5000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code == 0;
}

// ---------------- 进程 / 文件 ----------------
static bool FindProcess(const wchar_t* exe) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe = { sizeof(pe) };
    bool found = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exe) == 0) { found = true; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static bool KillProcess(const wchar_t* exe) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe = { sizeof(pe) };
    bool any = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exe) == 0) {
                HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                if (h) { TerminateProcess(h, 1); CloseHandle(h); any = true; }
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return any;
}

static bool RemoveDirRecursive(const std::wstring& dir) {
    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring n = fd.cFileName;
            if (n == L"." || n == L"..") continue;
            std::wstring child = dir + L"\\" + n;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) RemoveDirectoryW(child.c_str());
                else RemoveDirRecursive(child);
            } else {
                SetFileAttributesW(child.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(child.c_str());
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return RemoveDirectoryW(dir.c_str()) != FALSE;
}

static bool Exists(const std::wstring& p) {
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

static std::wstring SavedDir() {
    wchar_t buf[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) {
            std::wstring s = p;
            CoTaskMemFree(p);
            return s + L"\\TslGame\\Saved";
        }
        return L"";
    }
    return std::wstring(buf) + L"\\TslGame\\Saved";
}

static const wchar_t* kCacheDirs[] = { L"CohCache", L"Dists", L"Logs", L"Crashes", L"IntegrityCheck" };

static bool CleanCache(const std::wstring& saved, HWND owner, std::wstring& log) {
    log.clear();
    if (FindProcess(L"TslGame.exe")) {
        std::wstring msg = L"检测到 PUBG 正在运行，清缓存前必须先关闭它。\n\n现在结束游戏进程吗？";
        if (MessageBoxW(owner, msg.c_str(), L"游戏正在运行", MB_YESNO | MB_ICONWARNING) != IDYES) {
            log = L"已取消，没有修改任何设置。";
            return false;
        }
        KillProcess(L"TslGame.exe");
        KillProcess(L"TslGame_BE.exe");
        KillProcess(L"BattlEye.exe");
        Sleep(3000);
    }

    if (!Exists(saved)) {
        log = L"找不到目录：" + saved + L"\r\n请先启动一次游戏，让它生成缓存目录。";
        return false;
    }

    std::wstring done, fail;
    for (const wchar_t* d : kCacheDirs) {
        std::wstring p = saved + L"\\" + d;
        if (!Exists(p)) continue;
        RemoveDirRecursive(p);
        if (Exists(p)) fail += (fail.empty() ? L"" : L" / ") + std::wstring(d);
        else           done += (done.empty() ? L"" : L" / ") + std::wstring(d);
    }

    log = L"清理：" + (done.empty() ? std::wstring(L"无") : done) + L"\r\n";
    log += L"保留：Config / Demos / 着色器缓存";
    if (!fail.empty()) log += L"\r\n失败：" + fail;
    return true;
}

// ---------------- 布局 ----------------
static const int kClientW = 460;
static const int kClientH = 636;

static const int kTitleH   = 46;
static const int kInfoTop  = 62;
static const int kListTop  = 180;
static const int kRowH     = 44;
static const int kRowGap   = 8;
static const int kStatusTop = 496;
static const int kStatusH  = 88;
static const int kFooterY  = 598;

#define TIMER_CLOCK 1

static const int kBtnOrder[] = { 1, 2, 3, 4, 0, -1 };
static const int kRowCount = _countof(kBtnOrder);

static HWND  g_hMain, g_hPanel;
static HFONT g_font, g_fontSmall, g_fontBold, g_fontBig, g_fontBar;
static HBRUSH g_bgBrush;
static BackBuffer g_mainBuf;
static HICON  g_icon;
static int    g_hot = -1;
static int    g_pressed = -1;
static bool   g_tracking = false;
static bool   g_busy = false;
static bool   g_shotMode = false, g_panelShot = false, g_clickTest = false;
static std::wstring g_shotPath;
static std::wstring g_statusText = L"点任意一行即可切换：先清缓存，再改时区";

// ---------------- 主题存取 ----------------
static void SaveTheme(int idx) {
    HKEY hk = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\SyliveXia\\PubgSwitch", 0, nullptr,
                        0, KEY_SET_VALUE, nullptr, &hk, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(hk, L"Theme", 0, REG_DWORD, (const BYTE*)&idx, sizeof(idx));
        RegCloseKey(hk);
    }
}

static int LoadTheme() {
    HKEY hk = nullptr;
    int idx = 0;
    DWORD sz = sizeof(idx), type = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\SyliveXia\\PubgSwitch", 0, KEY_READ, &hk) == ERROR_SUCCESS) {
        if (RegQueryValueExW(hk, L"Theme", nullptr, &type, (LPBYTE)&idx, &sz) != ERROR_SUCCESS) idx = 0;
        RegCloseKey(hk);
    }
    if (idx < 0 || idx >= kThemeCount) idx = 0;
    return idx;
}

static void RebuildBrushes() {
    if (g_bgBrush) DeleteObject(g_bgBrush);
    g_bgBrush = CreateSolidBrush(T().bg);
}

static void ApplyTheme(int idx, bool save) {
    if (idx < 0 || idx >= kThemeCount) return;
    g_themeIdx = idx;
    RebuildBrushes();
    if (save) SaveTheme(idx);
    if (g_hMain) InvalidateRect(g_hMain, nullptr, TRUE);
}

// ---------------- 绘制工具 ----------------
static COLORREF Blend(COLORREF a, COLORREF b, double t) {
    auto mix = [&](int x, int y) { return (int)(x * (1 - t) + y * t + 0.5); };
    return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)), mix(GetBValue(a), GetBValue(b)));
}

static void FillRectC(HDC dc, const RECT& rc, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &rc, b);
    DeleteObject(b);
}

static void RoundRectC(HDC dc, RECT rc, int radius, COLORREF fill, COLORREF border) {
    HBRUSH b = CreateSolidBrush(fill);
    HPEN p = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(p);
}

static void FrameRound(HDC dc, RECT rc, int radius, COLORREF c) {
    HPEN p = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
    HGDIOBJ op = SelectObject(dc, p);
    RoundRect(dc, rc.left, rc.top, rc.right - 1, rc.bottom - 1, radius * 2, radius * 2);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(p);
}

// 把窗口本身裁成圆角（GDI 圆角不会抗锯齿，但外圈是真实透明）
static void ApplyRoundRegion(HWND h, int w, int hgt, int r) {
    HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, hgt + 1, r * 2, r * 2);
    SetWindowRgn(h, rgn, TRUE);
}

static void Hairline(HDC dc, int x1, int y, int x2, COLORREF c) {
    HPEN pen = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, x1, y, nullptr);
    LineTo(dc, x2, y);
    SelectObject(dc, old);
    DeleteObject(pen);
}

// ---------------- 时间 ----------------
static void TimeParts(std::wstring& date, std::wstring& clock) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    static const wchar_t* wd[] = { L"周日", L"周一", L"周二", L"周三", L"周四", L"周五", L"周六" };
    wchar_t d[40], c[16];
    swprintf_s(d, L"%04d/%02d/%02d %s", st.wYear, st.wMonth, st.wDay, wd[st.wDayOfWeek % 7]);
    swprintf_s(c, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    date = d;
    clock = c;
}

static std::wstring TimeText() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    static const wchar_t* wd[] = { L"周日", L"周一", L"周二", L"周三", L"周四", L"周五", L"周六" };
    wchar_t buf[64];
    swprintf_s(buf, L"%04d/%02d/%02d %s %02d:%02d:%02d",
               st.wYear, st.wMonth, st.wDay, wd[st.wDayOfWeek % 7],
               st.wHour, st.wMinute, st.wSecond);
    return buf;
}

// ---------------- 命中区域 ----------------
static RECT ThemeBtnRect() { RECT r = { kClientW - 24 - 84, kFooterY - 4, kClientW - 24, kFooterY + 26 }; return r; }
static RECT MinBtnRect()   { RECT r = { kClientW - 88, 10, kClientW - 56, 38 }; return r; }
static RECT CloseBtnRect() { RECT r = { kClientW - 52, 10, kClientW - 20, 38 }; return r; }

static bool InRect(const RECT& r, int x, int y) {
    return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
}

static int RowAt(int x, int y) {
    if (x < 24 || x > kClientW - 24) return -2;
    for (int i = 0; i < kRowCount; ++i) {
        int top = kListTop + i * (kRowH + kRowGap);
        if (y >= top && y <= top + kRowH) return i;
    }
    return -2;
}

static RECT HitRect(int hit) {
    if (hit >= 0 && hit < kRowCount) {
        int top = kListTop + hit * (kRowH + kRowGap);
        RECT r = { 0, top - 2, kClientW, top + kRowH + 2 };
        return r;
    }
    if (hit == 100) { RECT r = ThemeBtnRect(); InflateRect(&r, 2, 2); return r; }
    if (hit == 101) { RECT r = MinBtnRect();  InflateRect(&r, 2, 2); return r; }
    if (hit == 102) { RECT r = CloseBtnRect(); InflateRect(&r, 2, 2); return r; }
    RECT r = { 0, 0, 0, 0 };
    return r;
}

static int HitTest(int x, int y) {
    if (InRect(CloseBtnRect(), x, y)) return 102;
    if (InRect(MinBtnRect(), x, y)) return 101;
    if (InRect(ThemeBtnRect(), x, y)) return 100;
    int row = RowAt(x, y);
    return (row >= 0) ? row : -1;
}

// ---------------- 动作 ----------------
static void DoAction(int rowIdx) {
    if (g_busy) return;
    int regionIdx = (rowIdx >= 0 && rowIdx < kRowCount) ? kBtnOrder[rowIdx] : -1;

    g_busy = true;
    if (g_hPanel) ShowWindow(g_hPanel, SW_HIDE);
    g_statusText = L"正在处理...";
    InvalidateRect(g_hMain, nullptr, FALSE);
    UpdateWindow(g_hMain);

    std::wstring log;
    bool ok = CleanCache(SavedDir(), g_hMain, log);
    if (ok && regionIdx >= 0) {
        const Region& r = kRegions[regionIdx];
        if (SetTzById(r.tzid) || SetTzByTzutil(r.tzid)) {
            log += L"\r\n【完成】时区已切换到 " + std::wstring(r.label);
        } else {
            log += L"\r\n【失败】改时区失败，请确认以管理员身份运行";
        }
    } else if (ok) {
        log += L"\r\n【完成】仅清理缓存，时区未改动";
    }

    g_statusText = log;
    g_busy = false;
    InvalidateRect(g_hMain, nullptr, FALSE);
}

// ---------------- 主题面板 ----------------
static const int kPanelCols = 3;
static const int kPanelPad  = 10;
static const int kPanelGap  = 6;
static const int kPanelRowH = 30;

static int PanelRows() { return (kThemeCount + kPanelCols - 1) / kPanelCols; }
static int PanelW()    { return kClientW - 48; }
static int PanelH()    { return kPanelPad * 2 + PanelRows() * kPanelRowH + (PanelRows() - 1) * kPanelGap; }

static RECT ThemeCellRect(HWND panel, int i) {
    RECT rc;
    GetClientRect(panel, &rc);
    int colW = (rc.right - kPanelPad * (kPanelCols + 1)) / kPanelCols;
    int col = i % kPanelCols, row = i / kPanelCols;
    RECT r;
    r.left   = kPanelPad + col * (colW + kPanelPad);
    r.top    = kPanelPad + row * (kPanelRowH + kPanelGap);
    r.right  = r.left + colW;
    r.bottom = r.top + kPanelRowH;
    return r;
}

static int ThemeHitTest(HWND panel, int x, int y) {
    for (int i = 0; i < kThemeCount; ++i) {
        if (InRect(ThemeCellRect(panel, i), x, y)) return i;
    }
    return -1;
}

static BackBuffer g_panelBuf;
static int g_panelHot = -1;
static int g_panelDown = -1;
static bool g_panelTrack = false;

static LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC win = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        const Theme& th = T();

        EnsureBuffer(g_panelBuf, win, rc.right, rc.bottom);
        HDC dc = g_panelBuf.dc;
        SetBkMode(dc, TRANSPARENT);

        FillRectC(dc, rc, th.card);
        RoundRectC(dc, rc, 15, th.card, th.border);

        for (int i = 0; i < kThemeCount; ++i) {
            RECT r = ThemeCellRect(hwnd, i);
            const Theme& t = kThemes[i];
            bool sel = (i == g_themeIdx);
            bool hot = (i == g_panelHot);

            // 浅色组 / 深色组之间画一条分隔线
            if (i == 6) Hairline(dc, kPanelPad, r.top - 4, rc.right - kPanelPad, th.border);

            COLORREF fill = t.bg;
            if (hot) fill = Blend(t.bg, t.accent, 0.10);
            FillRectC(dc, r, th.card);
            RoundRectC(dc, r, 10, fill, sel ? t.accent : Blend(t.border, t.bg, 0.35));

            RECT s1 = { r.left + 10, r.top + 9, r.left + 20, r.bottom - 9 };
            RECT s2 = { r.left + 22, r.top + 9, r.left + 32, r.bottom - 9 };
            RoundRectC(dc, s1, 3, t.accent, t.accent);
            RoundRectC(dc, s2, 3, t.accent2, t.accent2);

            RECT rt = r;
            rt.left += 38;
            SetTextColor(dc, t.text);
            HGDIOBJ old = SelectObject(dc, g_fontSmall);
            DrawTextW(dc, t.name, -1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(dc, old);
        }
        BitBlt(win, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int hit = ThemeHitTest(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (hit != g_panelHot) { g_panelHot = hit; InvalidateRect(hwnd, nullptr, FALSE); }
        if (!g_panelTrack) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g_panelTrack = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_panelTrack = false;
        if (g_panelHot != -1) { g_panelHot = -1; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;

    case WM_LBUTTONDOWN:
        g_panelDown = ThemeHitTest(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        return 0;

    case WM_LBUTTONUP: {
        int hit = ThemeHitTest(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (hit >= 0 && hit == g_panelDown) {
            ApplyTheme(hit, true);
            ShowWindow(hwnd, SW_HIDE);
        }
        g_panelDown = -1;
        return 0;
    }

    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------- 主绘制 ----------------
static void DrawWindowButton(HDC dc, RECT r, int id, bool hot, bool down) {
    const Theme& th = T();
    bool isClose = (id == 102);
    if (hot || down) {
        COLORREF fill = isClose
            ? Blend(th.header, th.accent2, down ? 0.22 : 0.14)
            : Blend(th.header, th.text, down ? 0.14 : 0.08);
        RoundRectC(dc, r, 6, fill, fill);
    }
    SetBkMode(dc, TRANSPARENT);
    int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;

    if (isClose) {
        SetTextColor(dc, hot ? th.accent2 : th.muted);
        HGDIOBJ old = SelectObject(dc, g_fontSmall);
        DrawTextW(dc, L"✕", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, old);
    } else {
        HPEN pen = CreatePen(PS_SOLID, 1, hot ? th.text : th.muted);
        HGDIOBJ old = SelectObject(dc, pen);
        MoveToEx(dc, cx - 5, cy, nullptr);
        LineTo(dc, cx + 5, cy);
        SelectObject(dc, old);
        DeleteObject(pen);
    }
}

static void DrawRow(HDC dc, int idx, bool hot, bool down) {
    const Theme& th = T();
    int regionIdx = kBtnOrder[idx];
    bool isTool = (regionIdx < 0);

    int top = kListTop + idx * (kRowH + kRowGap);
    RECT r = { 24, top, kClientW - 24, top + kRowH };

    COLORREF fill = th.card;
    if (hot)  fill = Blend(th.card, th.text, th.dark ? 0.10 : 0.03);
    if (down) fill = Blend(th.card, th.text, th.dark ? 0.16 : 0.06);
    if (g_busy) fill = Blend(th.card, th.bg, 0.5);

    RoundRectC(dc, r, 10, fill, th.border);

    RECT bar = { r.left + 12, r.top + 12, r.left + 16, r.bottom - 12 };
    COLORREF barC = isTool ? th.accent2 : th.accent;
    RoundRectC(dc, bar, 2, barC, barC);

    SetBkMode(dc, TRANSPARENT);

    std::wstring name = isTool ? std::wstring(L"只清缓存") : std::wstring(kRegions[regionIdx].name);
    RECT rl = { r.left + 28, r.top, r.right - 210, r.bottom };
    SetTextColor(dc, g_busy ? th.muted : th.text);
    HGDIOBJ old = SelectObject(dc, g_fontBold);
    DrawTextW(dc, name.c_str(), -1, &rl, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    // 右侧三列固定网格：代码胶囊 / 城市 / UTC，保证每行对齐
    const int colUTCW = 62, colCityW = 74, colGap = 12, pillW = 50, pillH = 20;
    int utcRight  = r.right - 16;
    int utcLeft   = utcRight - colUTCW;
    int cityRight = utcLeft - colGap;
    int cityLeft  = cityRight - colCityW;
    int pillRight = cityLeft - colGap;
    int pillLeft  = pillRight - pillW;

    SetBkMode(dc, TRANSPARENT);

    if (isTool) {
        RECT rm = { utcLeft - 40, r.top, utcRight, r.bottom };
        SetTextColor(dc, th.muted);
        HGDIOBJ o2 = SelectObject(dc, g_fontSmall);
        DrawTextW(dc, L"不改时区", -1, &rm, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, o2);
    } else {
        const Region& rg = kRegions[regionIdx];

        // 城市 + UTC 两列
        RECT rc1 = { cityLeft, r.top, cityRight, r.bottom };
        SetTextColor(dc, th.muted);
        HGDIOBJ o2 = SelectObject(dc, g_fontSmall);
        DrawTextW(dc, rg.city, -1, &rc1, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

        RECT rc2 = { utcLeft, r.top, utcRight, r.bottom };
        DrawTextW(dc, rg.utc, -1, &rc2, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, o2);

        // 代码胶囊（固定宽度）
        RECT pr = { pillLeft, (r.top + r.bottom - pillH) / 2,
                    pillRight, (r.top + r.bottom + pillH) / 2 };
        COLORREF pillBg = Blend(th.bg, th.accent, th.dark ? 0.24 : 0.12);
        RoundRectC(dc, pr, pillH / 2, pillBg, pillBg);

        SetTextColor(dc, th.accent);
        o2 = SelectObject(dc, g_fontSmall);
        DrawTextW(dc, rg.code, -1, &pr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, o2);
    }
}

static void DrawAll(HDC dc) {
    const Theme& th = T();
    SetBkMode(dc, TRANSPARENT);

    // 标题栏：底色带一点主色调，顶部再加一条主色细条
    RECT hdr = { 0, 0, kClientW, kTitleH };
    FillRectC(dc, hdr, Blend(th.bg, th.accent, th.dark ? 0.12 : 0.06));
    Hairline(dc, 0, kTitleH - 1, kClientW, th.border);

    if (g_icon) DrawIconEx(dc, 18, (kTitleH - 16) / 2, g_icon, 16, 16, 0, nullptr, DI_NORMAL);

    RECT rt = { 42, 0, kClientW - 200, kTitleH };
    SetTextColor(dc, th.text);
    HGDIOBJ old = SelectObject(dc, g_fontBar);
    DrawTextW(dc, L"PUBG外服神秘小工具", -1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    RECT rb = { kClientW - 210, 0, kClientW - 102, kTitleH };
    SetTextColor(dc, th.muted);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, L"by Sylive_Xia", -1, &rb, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    DrawWindowButton(dc, MinBtnRect(), 101, g_hot == 101, g_pressed == 101);
    DrawWindowButton(dc, CloseBtnRect(), 102, g_hot == 102, g_pressed == 102);

    // 信息区
    std::wstring tdate, tclock;
    TimeParts(tdate, tclock);

    RECT lb = { 24, kInfoTop, 200, kInfoTop + 16 };
    SetTextColor(dc, th.muted);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, L"本机时间", -1, &lb, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    RECT vb = { 24, kInfoTop + 15, 200, kInfoTop + 42 };
    SetTextColor(dc, th.text);
    old = SelectObject(dc, g_fontBig);
    DrawTextW(dc, tclock.c_str(), -1, &vb, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    int clockW = 0;
    {
        SIZE sz = {};
        GetTextExtentPoint32W(dc, tclock.c_str(), (int)tclock.size(), &sz);
        clockW = sz.cx;
    }
    SelectObject(dc, old);

    RECT vd = { 24 + clockW + 12, kInfoTop + 24, kClientW - 24, kInfoTop + 44 };
    SetTextColor(dc, th.muted);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, tdate.c_str(), -1, &vd, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    RECT lb2 = { 24, kInfoTop + 50, 200, kInfoTop + 66 };
    SetTextColor(dc, th.muted);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, L"当前时区", -1, &lb2, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    RECT vb2 = { 24, kInfoTop + 66, kClientW - 24, kInfoTop + 92 };
    SetTextColor(dc, th.accent);
    old = SelectObject(dc, g_fontBold);
    DrawTextW(dc, CurrentTzLabel().c_str(), -1, &vb2, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    // 区服列表
    for (int i = 0; i < kRowCount; ++i) {
        DrawRow(dc, i, g_hot == i && !g_busy, g_pressed == i && !g_busy);
    }

    // 状态卡
    RECT sc = { 24, kStatusTop, kClientW - 24, kStatusTop + kStatusH };
    RoundRectC(dc, sc, 10, th.statusBg, th.border);
    RECT st = { sc.left + 16, sc.top + 12, sc.right - 16, sc.bottom - 12 };
    SetTextColor(dc, th.muted);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, g_statusText.c_str(), -1, &st,
              DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
    SelectObject(dc, old);

    // 页脚
    RECT ft = { 24, kFooterY, kClientW - 24 - 96, kFooterY + 30 };
    SetTextColor(dc, th.muted);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, L"官方 PC 区服：AS / SEA / AMER / EU / RU", -1, &ft,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);

    // 主题按钮
    RECT tb = ThemeBtnRect();
    bool thot = (g_hot == 100), tdown = (g_pressed == 100);
    COLORREF tfill = th.card;
    if (thot)  tfill = Blend(th.card, th.text, th.dark ? 0.10 : 0.03);
    if (tdown) tfill = Blend(th.card, th.text, th.dark ? 0.16 : 0.06);
    RoundRectC(dc, tb, 8, tfill, th.border);

    RECT d1 = { tb.left + 12, tb.top + 9, tb.left + 21, tb.top + 18 };
    RECT d2 = { tb.left + 15, tb.top + 12, tb.left + 24, tb.top + 21 };
    RoundRectC(dc, d2, 3, th.accent2, th.accent2);
    RoundRectC(dc, d1, 3, th.accent, th.accent);

    RECT tt = { tb.left + 30, tb.top, tb.right - 4, tb.bottom };
    SetTextColor(dc, th.text);
    old = SelectObject(dc, g_fontSmall);
    DrawTextW(dc, L"主题", -1, &tt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);
}

// ---------------- 截图（自检用） ----------------
static bool SaveWindowBmp(HWND hwnd, const std::wstring& path) {
    RECT r = {};
    GetWindowRect(hwnd, &r);
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return false;

    HDC sdc = GetWindowDC(hwnd);
    HDC mdc = CreateCompatibleDC(sdc);
    HBITMAP bmp = CreateCompatibleBitmap(sdc, w, h);
    HGDIOBJ old = SelectObject(mdc, bmp);
    if (!PrintWindow(hwnd, mdc, 2)) BitBlt(mdc, 0, 0, w, h, sdc, 0, 0, SRCCOPY);

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    std::vector<BYTE> bits((size_t)w * h * 4);
    GetDIBits(mdc, bmp, 0, h, bits.data(), &bi, DIB_RGB_COLORS);

    SelectObject(mdc, old);
    DeleteObject(bmp);
    DeleteDC(mdc);
    ReleaseDC(hwnd, sdc);

    BITMAPFILEHEADER bf = {};
    bf.bfType = 0x4D42;
    bf.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    bf.bfSize = bf.bfOffBits + (DWORD)bits.size();

    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    WriteFile(f, &bf, sizeof(bf), &wr, nullptr);
    WriteFile(f, &bi.bmiHeader, sizeof(BITMAPINFOHEADER), &wr, nullptr);
    WriteFile(f, bits.data(), (DWORD)bits.size(), &wr, nullptr);
    CloseHandle(f);
    return true;
}

// ---------------- 主窗口 ----------------
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_hMain = hwnd;
        RebuildBrushes();

        NONCLIENTMETRICSW ncm = { sizeof(ncm) };
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
        LOGFONTW lf = ncm.lfMessageFont;
        wcscpy_s(lf.lfFaceName, L"微软雅黑");
        lf.lfHeight = -15; g_font = CreateFontIndirectW(&lf);
        lf.lfHeight = -13; g_fontSmall = CreateFontIndirectW(&lf);
        lf.lfHeight = -15; lf.lfWeight = FW_SEMIBOLD; g_fontBold = CreateFontIndirectW(&lf);
        lf.lfHeight = -20; lf.lfWeight = FW_SEMIBOLD; g_fontBig = CreateFontIndirectW(&lf);
        lf.lfHeight = -14; lf.lfWeight = FW_SEMIBOLD; g_fontBar = CreateFontIndirectW(&lf);

        g_icon = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1),
                                   IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

        g_hPanel = CreateWindowExW(WS_EX_TOOLWINDOW, L"PUBGThemePanel", L"",
                                   WS_POPUP, 0, 0, PanelW(), PanelH(),
                                   hwnd, nullptr, nullptr, nullptr);

        SetTimer(hwnd, TIMER_CLOCK, 1000, nullptr);
        if (g_shotMode) SetTimer(hwnd, 2, 700, nullptr);
        if (g_panelShot || g_clickTest) SetTimer(hwnd, 3, 300, nullptr);
        return 0;
    }

    case WM_TIMER:
        if (wp == TIMER_CLOCK) InvalidateRect(hwnd, nullptr, FALSE);
        if (wp == 3) {
            KillTimer(hwnd, 3);
            PostMessageW(hwnd, WM_APP + 1, 0, 0);
        }
        if (wp == 2) {
            KillTimer(hwnd, 2);
            SaveWindowBmp(hwnd, g_shotPath);
            if (IsWindowVisible(g_hPanel)) SaveWindowBmp(g_hPanel, g_shotPath + L".panel.bmp");
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
        return 0;

    case WM_APP + 1: {   // 打开主题面板
        RECT tb = ThemeBtnRect();
        int ph = PanelH();
        POINT pt = { tb.right - PanelW(), tb.top - 6 - ph };   // 面板与按钮右对齐，避免超出窗口
        ClientToScreen(hwnd, &pt);
        SetWindowPos(g_hPanel, HWND_TOPMOST, pt.x, pt.y, PanelW(), ph, SWP_SHOWWINDOW);
        ApplyRoundRegion(g_hPanel, PanelW(), ph, 16);
        InvalidateRect(g_hPanel, nullptr, TRUE);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        int hit = HitTest(x, y);
        if (hit != g_hot) {
            RECT oldR = HitRect(g_hot), newR = HitRect(hit);
            g_hot = hit;
            InvalidateRect(hwnd, &oldR, FALSE);
            InvalidateRect(hwnd, &newR, FALSE);
        }
        if (!g_tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g_tracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_tracking = false;
        if (g_hot != -1) { g_hot = -1; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;

    case WM_SETCURSOR: {
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(hwnd, &p);
        if (HitTest(p.x, p.y) != -1) {
            SetCursor(LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (y < kTitleH && HitTest(x, y) == -1) {
            ReleaseCapture();
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            return 0;
        }
        g_pressed = HitTest(x, y);
        if (g_pressed >= 0 || g_pressed == 100) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_LBUTTONUP: {
        int hit = HitTest(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        int was = g_pressed;
        g_pressed = -1;

        if (hit == was) {
            if (hit == 102) { PostMessageW(hwnd, WM_CLOSE, 0, 0); return 0; }
            if (hit == 101) { ShowWindow(hwnd, SW_MINIMIZE); return 0; }
            if (hit == 100) { PostMessageW(hwnd, WM_APP + 1, 0, 0); return 0; }
            if (hit >= 0) DoAction(hit);
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC win = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        EnsureBuffer(g_mainBuf, win, rc.right, rc.bottom);
        HDC dc = g_mainBuf.dc;
        FillRectC(dc, rc, T().bg);
        DrawAll(dc);
        FrameRound(dc, rc, 21, T().border);

        BitBlt(win, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_CLOCK);
        ReleaseBuffer(g_mainBuf);
        ReleaseBuffer(g_panelBuf);
        DeleteObject(g_font); DeleteObject(g_fontSmall); DeleteObject(g_fontBold);
        DeleteObject(g_fontBig); DeleteObject(g_fontBar);
        DeleteObject(g_bgBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// 无界面自检
static int SelfTest(int action) {
    std::wstring log;
    bool ok = CleanCache(SavedDir(), nullptr, log);
    if (ok && action >= 0 && action < kRegionCount) {
        const Region& r = kRegions[action];
        bool tz = SetTzById(r.tzid) || SetTzByTzutil(r.tzid);
        log += tz ? (L"\r\n[OK] tz=" + std::wstring(r.tzid))
                  : (L"\r\n[FAIL] tz=" + std::wstring(r.tzid));
    }
    log += L"\r\ncurrent=" + CurrentTzLabel();

    wchar_t path[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, path);
    std::wstring file = std::wstring(path) + L"pubg_switch_test.log";
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        int n = WideCharToMultiByte(CP_ACP, 0, log.c_str(), (int)log.size(), nullptr, 0, nullptr, nullptr);
        std::string a(n, '\0');
        WideCharToMultiByte(CP_ACP, 0, log.c_str(), (int)log.size(), &a[0], n, nullptr, nullptr);
        DWORD w = 0;
        WriteFile(h, a.data(), (DWORD)a.size(), &w, nullptr);
        CloseHandle(h);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR cmdLine, int) {
    if (cmdLine && wcsstr(cmdLine, L"--shot=")) {
        g_shotMode = true;
        g_shotPath = cmdLine + wcslen(L"--shot=");
        if (!g_shotPath.empty() && g_shotPath.front() == L'"') g_shotPath.erase(g_shotPath.begin());
        if (!g_shotPath.empty() && g_shotPath.back() == L'"') g_shotPath.pop_back();
        size_t hp = g_shotPath.find(L"#panel");
        if (hp != std::wstring::npos) { g_panelShot = true; g_shotPath = g_shotPath.substr(0, hp); }
        size_t hc = g_shotPath.find(L"#click");
        if (hc != std::wstring::npos) { g_clickTest = true; g_shotPath = g_shotPath.substr(0, hc); }
    }
    if (cmdLine && wcsstr(cmdLine, L"--theme=")) {
        g_themeIdx = _wtoi(cmdLine + wcslen(L"--theme="));
        if (g_themeIdx < 0 || g_themeIdx >= kThemeCount) g_themeIdx = 0;
    } else {
        g_themeIdx = LoadTheme();
    }
    if (cmdLine && wcsstr(cmdLine, L"--test")) {
        int action = -1;
        const wchar_t* p = wcsstr(cmdLine, L"--action=");
        if (p) action = _wtoi(p + 9);
        return SelfTest(action);
    }

    if (!IsElevated()) {
        wchar_t self[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        SHELLEXECUTEINFOW sei = { sizeof(sei) };
        sei.lpVerb = L"runas";
        sei.lpFile = self;
        sei.nShow  = SW_SHOWNORMAL;
        ShellExecuteExW(&sei);
        return 0;
    }

    SetProcessDPIAware();

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DROPSHADOW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"PUBGServerSwitch";
    RegisterClassExW(&wc);

    WNDCLASSEXW pc = { sizeof(pc) };
    pc.style = CS_DROPSHADOW;
    pc.lpfnWndProc = PanelProc;
    pc.hInstance = hInst;
    pc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    pc.lpszClassName = L"PUBGThemePanel";
    RegisterClassExW(&pc);

    int x = (GetSystemMetrics(SM_CXSCREEN) - kClientW) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - kClientH) / 2;

    HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"PUBG外服神秘小工具",
                                WS_POPUP, x, y, kClientW, kClientH, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    ApplyRoundRegion(hwnd, kClientW, kClientH, 22);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
