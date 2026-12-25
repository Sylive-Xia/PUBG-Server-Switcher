// PUBG 区服切换 - by Sylive_Xia
// 编译: build.bat (MSVC x64)
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <conio.h>
#include <string>
#include <cstdio>

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")

// ---------------- 控制台输出 ----------------
static HANDLE g_out = INVALID_HANDLE_VALUE;
static bool   g_console = false;

static void Out(const std::wstring& s) {
    if (g_console) {
        DWORD w = 0;
        WriteConsoleW(g_out, s.c_str(), (DWORD)s.size(), &w, nullptr);
    } else {
        // 重定向到文件/管道时用系统 ANSI 代码页，cmd 里 type 不会乱码
        UINT cp = GetACP();
        int n = WideCharToMultiByte(cp, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
        std::string a(n > 0 ? n : 0, '\0');
        if (n > 0) WideCharToMultiByte(cp, 0, s.c_str(), (int)s.size(), &a[0], n, nullptr, nullptr);
        DWORD w = 0;
        WriteFile(g_out, a.data(), (DWORD)a.size(), &w, nullptr);
    }
}
static void Line(const std::wstring& s = L"") { Out(s + L"\r\n"); }

static void ClearScreen() {
    if (!g_console) return;
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(g_out, &csbi)) return;
    DWORD cells = csbi.dwSize.X * (DWORD)csbi.dwSize.Y, n = 0;
    COORD home = { 0, 0 };
    FillConsoleOutputCharacterW(g_out, L' ', cells, home, &n);
    FillConsoleOutputAttribute(g_out, csbi.wAttributes, cells, home, &n);
    SetConsoleCursorPosition(g_out, home);
}

enum Color { C_DEF = 7, C_BORDER = 3, C_OK = 10, C_WARN = 14, C_ERR = 12, C_DIM = 8 };
static void SetColor(int c) { if (g_console) SetConsoleTextAttribute(g_out, (WORD)c); }

static wchar_t ReadKey() {
    if (g_console) return (wchar_t)_getwch();
    char c = 0; DWORD n = 0;
    if (ReadFile(GetStdHandle(STD_INPUT_HANDLE), &c, 1, &n, nullptr) && n == 1) return (wchar_t)(unsigned char)c;
    return 0;
}

static void PauseAny() {
    Line();
    Out(L"按任意键继续...");
    ReadKey();
}

// 按显示宽度补空格（中文占 2 格）
static std::wstring PadTo(const std::wstring& s, int cells) {
    int w = 0;
    for (wchar_t ch : s) w += (ch > 0x2E80) ? 2 : 1;
    std::wstring r = s;
    for (int i = w; i < cells; ++i) r += L' ';
    return r;
}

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
struct Region {
    wchar_t        key;
    const wchar_t* tzid;
    const wchar_t* name;
    const wchar_t* code;
    const wchar_t* city;
    const wchar_t* utc;
    const wchar_t* label;   // 中文锚点，如 北京 UTC+8
};

static const Region kRegions[] = {
    { L'1', L"China Standard Time",            L"亚服",   L"AS",   L"北京",   L"UTC+8", L"亚服 北京 UTC+8" },
    { L'2', L"Singapore Standard Time",        L"东南亚", L"SEA",  L"新加坡", L"UTC+8", L"东南亚 新加坡 UTC+8" },
    { L'3', L"W. Europe Standard Time",        L"欧服",   L"EU",   L"柏林",   L"UTC+1", L"欧服 柏林 UTC+1" },
    { L'4', L"Russian Standard Time",          L"俄服",   L"RU",   L"莫斯科", L"UTC+3", L"俄服 莫斯科 UTC+3" },
    { L'5', L"Pacific Standard Time",          L"美服",   L"AMER", L"洛杉矶", L"UTC-8", L"美服 洛杉矶 UTC-8" },
    { L'6', L"E. South America Standard Time", L"南美服", L"AMER", L"圣保罗", L"UTC-3", L"南美服 圣保罗 UTC-3" },
};
static const int kRegionCount = _countof(kRegions);

static const wchar_t* KnownLabel(const std::wstring& id) {
    for (const auto& r : kRegions) if (id == r.tzid) return r.label;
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
        // SetTimeZoneInformation 不会更新 TimeZoneKeyName，手动补上，菜单才能显示城市名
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

// 兜底：调用 tzutil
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

// ---------------- 进程 ----------------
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

// ---------------- 文件 ----------------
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

// ---------------- 界面 ----------------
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

static void DrawMenu() {
    ClearScreen();
    std::wstring bar(50, L'=');
    std::wstring thin(50, L'-');

    SetColor(C_BORDER); Line(bar); SetColor(C_DEF);
    Line(L"  本机时间: " + TimeText());
    Line(L"  当前时区: " + CurrentTzLabel());
    SetColor(C_DIM); Line(thin); SetColor(C_DEF);

    for (int i = 0; i < kRegionCount; ++i) {
        const Region& r = kRegions[i];
        Line(L"  " + PadTo(std::wstring(1, r.key), 3)
             + PadTo(r.name, 8) + PadTo(r.code, 6) + PadTo(r.city, 8) + r.utc);
    }
    Line(L"  0  只清缓存，不改时区");
    SetColor(C_DIM); Line(thin); SetColor(C_DEF);

    SetColor(C_DIM);
    Line(L"  官方 PC 区服: AS / SEA / AMER / EU / RU");
    Line(L"  用法: 先开加速器选好区服，再运行本程序");
    SetColor(C_BORDER); Line(bar); SetColor(C_DEF);
    Out(L"请输入选项: ");
}

// ---------------- 清理 ----------------
static const wchar_t* kCacheDirs[] = { L"CohCache", L"Dists", L"Logs", L"Crashes", L"IntegrityCheck" };

static bool CleanCache(const std::wstring& saved) {
    Line();
    Line(L"[第 1 步] 检查游戏进程");
    if (FindProcess(L"TslGame.exe")) {
        SetColor(C_WARN);
        Line(L"  检测到 TslGame.exe 正在运行，清缓存前必须先关掉它");
        SetColor(C_DEF);
        Out(L"  现在结束游戏进程吗? Y=结束 N=取消 : ");
        wchar_t k = ReadKey();
        Line(std::wstring(1, k));
        if (k != L'y' && k != L'Y') {
            SetColor(C_WARN);
            Line(L"  已取消，没有修改任何设置。");
            SetColor(C_DEF);
            return false;
        }
        KillProcess(L"TslGame.exe");
        KillProcess(L"TslGame_BE.exe");
        KillProcess(L"BattlEye.exe");
        Line(L"  等待文件解锁...");
        Sleep(3000);
    }

    Line(L"[第 2 步] 清理缓存目录");
    if (!Exists(saved)) {
        SetColor(C_ERR);
        Line(L"  找不到目录: " + saved);
        SetColor(C_DEF);
        Line(L"  请先启动一次游戏，让它生成缓存目录。");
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
    Line(L"  清理: " + (done.empty() ? std::wstring(L"无") : done));
    Line(L"  保留: Config / Demos / 着色器缓存");
    if (!fail.empty()) {
        SetColor(C_ERR);
        Line(L"  失败: " + fail);
        SetColor(C_DEF);
    }
    return true;
}

// ---------------- 主流程 ----------------
int wmain(int argc, wchar_t** argv) {
    (void)argc; (void)argv;
    g_out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    g_console = GetConsoleMode(g_out, &mode) != FALSE;
    SetConsoleTitleW(L"PUBG 区服切换 - by Sylive_Xia");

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

    std::wstring saved = SavedDir();

    for (;;) {
        DrawMenu();
        wchar_t opt = ReadKey();
        Line(std::wstring(1, opt));

        if (opt == 27) return 0;
        if (opt != L'0' && !(opt >= L'1' && opt <= L'6')) {
            SetColor(C_WARN);
            Line(L"  输入无效，请按 0-6。");
            SetColor(C_DEF);
            Sleep(800);
            continue;
        }

        const Region* rg = nullptr;
        for (const auto& r : kRegions) if (r.key == opt) rg = &r;

        if (!CleanCache(saved)) { PauseAny(); continue; }

        if (rg) {
            Line();
            Line(L"[第 3 步] 切换时区");
            bool ok = SetTzById(rg->tzid) || SetTzByTzutil(rg->tzid);
            if (!ok) {
                SetColor(C_ERR);
                Line(L"  [失败] 改时区失败，请确认本程序以管理员身份运行。");
                SetColor(C_DEF);
                PauseAny();
                continue;
            }
            Line(L"  当前时区: " + CurrentTzLabel());
        }

        Line();
        std::wstring bar(50, L'=');
        SetColor(C_BORDER); Line(bar); SetColor(C_DEF);
        if (rg) {
            SetColor(C_OK);
            Line(L"  时区已切换: " + std::wstring(rg->label));
            SetColor(C_DEF);
        }
        Line(L"  缓存已清理完成，直接启动游戏即可");
        Line(L"  加速器记得选同一个区服");
        SetColor(C_BORDER); Line(bar); SetColor(C_DEF);
        PauseAny();
        return 0;
    }
}
