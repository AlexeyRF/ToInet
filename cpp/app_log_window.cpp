#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <algorithm>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

static const wchar_t* kWndClass = L"ToInetAppLogWindowClass";

#define IDC_EDIT_LOGS   101
#define IDC_BTN_CLEAR   102
#define IDC_CHK_BASE    200
#define IDT_TAIL_TIMER  1

enum AppLang { LANG_RU = 0, LANG_EN, LANG_FR };
static AppLang g_lang = LANG_RU;

struct LStr {
    const wchar_t* ru;
    const wchar_t* en;
    const wchar_t* fr;
    const wchar_t* get() const {
        if (g_lang == LANG_FR && fr) return fr;
        if (g_lang == LANG_EN && en) return en;
        return ru;
    }
};

static const LStr T_WIN_TITLE = { L"Логи приложения", L"Application Logs", L"Journaux de l'application" };
static const LStr T_BTN_CLEAR = { L"Очистить", L"Clear", L"Effacer" };

struct LogEntry {
    std::wstring category;
    std::wstring text; // ends with \r\n
};

struct CategoryCheckbox {
    std::wstring name;
    HWND hwnd;
    bool checked;
};

static HWND g_hMainWnd = NULL;
static HWND g_hEditLogs = NULL;
static HWND g_hBtnClear = NULL;
static HWND g_hoveredBtn = NULL;

static HFONT g_hFontUI = NULL;
static HFONT g_hFontMono = NULL;
static HBRUSH g_hBrushBg = NULL;
static HBRUSH g_hBrushEdit = NULL;

static COLORREF g_colBg = RGB(30, 30, 30);       // #1e1e1e
static COLORREF g_colEditBg = RGB(45, 45, 45);   // #2d2d2d
static COLORREF g_colText = RGB(224, 224, 224);  // #e0e0e0

static std::wstring g_rootDir;
static std::wstring g_logPath;
static ULONGLONG g_lastFileOffset = 0;
static std::string g_partialLine;

static std::vector<CategoryCheckbox> g_categories;
static std::vector<LogEntry> g_allLogs;
static std::wstring g_currentCategory = L"Other";
static std::wstring g_lastCleanText;
static ULONGLONG g_lastCleanTick = 0;

static std::wstring Utf8ToUtf16(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    if (size <= 0) return L"";
    std::wstring out(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &out[0], size);
    return out;
}

static bool FileExistsW(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

static bool DirExistsW(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
}

static void InitPathsAndLang() {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::wstring dir = exePath;
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) dir = dir.substr(0, pos);

    std::wstring cand1 = dir;
    std::wstring cand2 = dir + L"\\..";

    if (DirExistsW(cand2 + L"\\logs") || FileExistsW(cand2 + L"\\config.json") || FileExistsW(cand2 + L"\\data\\config.json")) {
        wchar_t full[MAX_PATH];
        GetFullPathNameW(cand2.c_str(), MAX_PATH, full, NULL);
        g_rootDir = full;
    } else {
        g_rootDir = cand1;
    }

    std::wstring logsDir = g_rootDir + L"\\logs";
    CreateDirectoryW(logsDir.c_str(), NULL);
    g_logPath = logsDir + L"\\app.log";

    std::wstring cfgPath = g_rootDir + L"\\data\\config.json";
    if (!FileExistsW(cfgPath)) cfgPath = g_rootDir + L"\\config.json";

    std::ifstream ifs(cfgPath.c_str(), std::ios::binary);
    if (ifs.is_open()) {
        std::ostringstream ss;
        ss << ifs.rdbuf();
        std::string content = ss.str();
        size_t lpos = content.find("\"language\"");
        if (lpos != std::string::npos) {
            size_t colon = content.find(':', lpos);
            if (colon != std::string::npos) {
                size_t q1 = content.find('"', colon + 1);
                size_t q2 = (q1 != std::string::npos) ? content.find('"', q1 + 1) : std::string::npos;
                if (q1 != std::string::npos && q2 != std::string::npos) {
                    std::string val = content.substr(q1 + 1, q2 - q1 - 1);
                    if (val == "en") g_lang = LANG_EN;
                    else if (val == "fr") g_lang = LANG_FR;
                    else g_lang = LANG_RU;
                }
            }
        }
    }
}

static void LayoutControls(int width, int height) {
    if (width <= 0 || height <= 0) return;
    int margin = 10;
    int x = margin;
    int y = margin;
    int rowH = 24;

    HDC hdc = GetDC(g_hMainWnd);
    HFONT oldFont = (HFONT)SelectObject(hdc, g_hFontUI);

    for (size_t i = 0; i < g_categories.size(); ++i) {
        SIZE sz = { 80, 20 };
        GetTextExtentPoint32W(hdc, g_categories[i].name.c_str(), (int)g_categories[i].name.size(), &sz);
        int cbW = sz.cx + 26;
        if (x + cbW > width - margin && x > margin) {
            x = margin;
            y += rowH + 4;
        }
        MoveWindow(g_categories[i].hwnd, x, y, cbW, rowH, TRUE);
        x += cbW + 8;
    }

    SelectObject(hdc, oldFont);
    ReleaseDC(g_hMainWnd, hdc);

    int editTop = y + rowH + 8;
    int btnH = 32;
    int editH = height - editTop - btnH - margin * 2;
    if (editH < 60) editH = 60;

    MoveWindow(g_hEditLogs, margin, editTop, width - margin * 2, editH, TRUE);
    MoveWindow(g_hBtnClear, margin, editTop + editH + 8, width - margin * 2, btnH, TRUE);
}

static bool IsCategoryChecked(const std::wstring& cat) {
    if (cat == L"Other") return true;
    for (const auto& c : g_categories) {
        if (c.name == cat) return c.checked;
    }
    return true;
}

static void AddCategoryCheckbox(const std::wstring& cat) {
    for (const auto& c : g_categories) {
        if (c.name == cat) return;
    }
    int id = IDC_CHK_BASE + (int)g_categories.size();
    HWND hChk = CreateWindowExW(
        0, L"BUTTON", cat.c_str(),
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        10, 10, 100, 24,
        g_hMainWnd, (HMENU)(UINT_PTR)id, GetModuleHandleW(NULL), NULL
    );
    SendMessageW(hChk, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    SetWindowTheme(hChk, L"", L"");
    SendMessageW(hChk, BM_SETCHECK, BST_CHECKED, 0);
    g_categories.push_back({ cat, hChk, true });

    RECT rc;
    GetClientRect(g_hMainWnd, &rc);
    LayoutControls(rc.right - rc.left, rc.bottom - rc.top);
}

static std::wstring ExtractCategory(const std::wstring& line) {
    size_t i = 0;
    while (i < line.size() && (line[i] == L' ' || line[i] == L'\t')) ++i;
    if (i < line.size() && line[i] == L'[') {
        size_t close = line.find(L']', i + 1);
        if (close != std::wstring::npos && close > i + 1 && close - i <= 40) {
            std::wstring tag = line.substr(i + 1, close - i - 1);
            // Ignore IP:port tags like 127.0.0.1:47117 so they don't clutter provider checkboxes
            bool hasAlpha = false;
            for (wchar_t ch : tag) {
                if ((ch >= L'A' && ch <= L'Z') || (ch >= L'a' && ch <= L'z') || ch >= 0x0400) {
                    hasAlpha = true;
                    break;
                }
            }
            if (hasAlpha) return tag;
        }
    }
    return L"";
}

static void ScrollEditToEnd() {
    int len = GetWindowTextLengthW(g_hEditLogs);
    SendMessageW(g_hEditLogs, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageW(g_hEditLogs, EM_SCROLLCARET, 0, 0);
}

static void AppendToEdit(const std::wstring& text) {
    if (text.empty()) return;
    int len = GetWindowTextLengthW(g_hEditLogs);
    if (len > 400000) {
        // Trim oldest half if buffer grows huge
        SendMessageW(g_hEditLogs, EM_SETSEL, 0, len / 2);
        SendMessageW(g_hEditLogs, EM_REPLACESEL, FALSE, (LPARAM)L"");
        len = GetWindowTextLengthW(g_hEditLogs);
    }
    SendMessageW(g_hEditLogs, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageW(g_hEditLogs, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
    SendMessageW(g_hEditLogs, EM_SCROLLCARET, 0, 0);
}

static void RefreshLogsView() {
    std::wstring combined;
    combined.reserve(32768);
    for (const auto& entry : g_allLogs) {
        if (IsCategoryChecked(entry.category)) {
            combined += entry.text;
        }
    }
    SetWindowTextW(g_hEditLogs, combined.c_str());
    ScrollEditToEnd();
}

static std::wstring TrimCopy(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

static void ProcessLogLine(const std::wstring& rawLine, bool liveAppend) {
    std::wstring clean = TrimCopy(rawLine);
    if (clean.empty()) return;

    if (liveAppend) {
        ULONGLONG now = GetTickCount64();
        if (clean == g_lastCleanText && (now - g_lastCleanTick) < 500) {
            return;
        }
        g_lastCleanText = clean;
        g_lastCleanTick = now;
    }

    std::wstring cat = ExtractCategory(clean);
    if (!cat.empty()) {
        g_currentCategory = cat;
        AddCategoryCheckbox(cat);
    } else {
        cat = g_currentCategory;
    }

    std::wstring formatted = clean + L"\r\n";
    g_allLogs.push_back({ cat, formatted });

    if (liveAppend && IsCategoryChecked(cat)) {
        AppendToEdit(formatted);
    }
}

static void PollLogFile(bool initialLoad) {
    HANDLE hFile = CreateFileW(
        g_logPath.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (hFile == INVALID_HANDLE_VALUE) return;

    LARGE_INTEGER liSize;
    if (!GetFileSizeEx(hFile, &liSize)) {
        CloseHandle(hFile);
        return;
    }
    ULONGLONG fileSize = (ULONGLONG)liSize.QuadPart;

    if (fileSize < g_lastFileOffset) {
        // Log file was cleared or rotated externally
        g_lastFileOffset = 0;
        g_partialLine.clear();
        g_allLogs.clear();
        SetWindowTextW(g_hEditLogs, L"");
        initialLoad = true;
    }

    if (fileSize == g_lastFileOffset) {
        CloseHandle(hFile);
        return;
    }

    LARGE_INTEGER liOffset;
    liOffset.QuadPart = (LONGLONG)g_lastFileOffset;
    SetFilePointerEx(hFile, liOffset, NULL, FILE_BEGIN);

    ULONGLONG toRead = fileSize - g_lastFileOffset;
    if (toRead > 4 * 1024 * 1024) {
        // Skip very old tail on huge files
        liOffset.QuadPart = (LONGLONG)(fileSize - 512 * 1024);
        SetFilePointerEx(hFile, liOffset, NULL, FILE_BEGIN);
        toRead = 512 * 1024;
    }

    std::string buf((size_t)toRead, '\0');
    DWORD bytesRead = 0;
    if (ReadFile(hFile, &buf[0], (DWORD)toRead, &bytesRead, NULL) && bytesRead > 0) {
        buf.resize(bytesRead);
        g_lastFileOffset = fileSize;
        g_partialLine += buf;

        size_t start = 0;
        size_t nl = std::string::npos;
        while ((nl = g_partialLine.find('\n', start)) != std::string::npos) {
            std::string lineUtf8 = g_partialLine.substr(start, nl - start);
            if (!lineUtf8.empty() && lineUtf8.back() == '\r') lineUtf8.pop_back();
            ProcessLogLine(Utf8ToUtf16(lineUtf8), !initialLoad);
            start = nl + 1;
        }
        g_partialLine = g_partialLine.substr(start);
        if (initialLoad) {
            RefreshLogsView();
        }
    }

    CloseHandle(hFile);
}

static void ClearLogs() {
    g_allLogs.clear();
    g_partialLine.clear();
    g_lastFileOffset = 0;
    SetWindowTextW(g_hEditLogs, L"");

    HANDLE hFile = CreateFileW(
        g_logPath.c_str(), GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (hFile != INVALID_HANDLE_VALUE) {
        CloseHandle(hFile);
    }
}

static void DrawCustomButton(LPDRAWITEMSTRUCT dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool hovered = (dis->hwndItem == g_hoveredBtn);
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF bgCol = RGB(0, 95, 184); // #005FB8
    if (pressed) bgCol = RGB(0, 75, 150);
    else if (hovered) bgCol = RGB(0, 120, 212); // #0078D4

    HBRUSH hBrush = CreateSolidBrush(bgCol);
    HPEN hPen = CreatePen(PS_SOLID, 1, bgCol);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    wchar_t text[128] = { 0 };
    GetWindowTextW(dis->hwndItem, text, 128);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    HFONT oldFont = (HFONT)SelectObject(hdc, g_hFontUI);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

static LRESULT CALLBACK BtnSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    if (msg == WM_MOUSEMOVE) {
        if (g_hoveredBtn != hwnd) {
            g_hoveredBtn = hwnd;
            InvalidateRect(hwnd, NULL, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (g_hoveredBtn == hwnd) {
            g_hoveredBtn = NULL;
            InvalidateRect(hwnd, NULL, FALSE);
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hMainWnd = hwnd;
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

            g_hFontUI = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFontMono = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");

            g_hBrushBg = CreateSolidBrush(g_colBg);
            g_hBrushEdit = CreateSolidBrush(g_colEditBg);

            const wchar_t* preCats[] = { L"LOG", L"TOR Manager", L"zDPI", L"OperaProxy", L"TGWS", L"MODE" };
            for (const wchar_t* c : preCats) {
                AddCategoryCheckbox(c);
            }

            g_hEditLogs = CreateWindowExW(
                0, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                10, 45, 660, 360,
                hwnd, (HMENU)IDC_EDIT_LOGS, GetModuleHandleW(NULL), NULL
            );
            SetWindowTheme(g_hEditLogs, L"DarkMode_Explorer", NULL);
            SendMessageW(g_hEditLogs, WM_SETFONT, (WPARAM)g_hFontMono, TRUE);
            SendMessageW(g_hEditLogs, EM_SETLIMITTEXT, 0, 0);

            g_hBtnClear = CreateWindowExW(
                0, L"BUTTON", T_BTN_CLEAR.get(),
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                10, 415, 660, 32,
                hwnd, (HMENU)IDC_BTN_CLEAR, GetModuleHandleW(NULL), NULL
            );
            SetWindowSubclass(g_hBtnClear, BtnSubclassProc, 1, 0);

            RECT rc;
            GetClientRect(hwnd, &rc);
            LayoutControls(rc.right - rc.left, rc.bottom - rc.top);

            PollLogFile(true);
            SetTimer(hwnd, IDT_TAIL_TIMER, 250, NULL);
            break;
        }
        case WM_SIZE: {
            LayoutControls(LOWORD(lParam), HIWORD(lParam));
            break;
        }
        case WM_TIMER: {
            if (wParam == IDT_TAIL_TIMER) {
                PollLogFile(false);
            }
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_BTN_CLEAR) {
                ClearLogs();
            } else if (id >= IDC_CHK_BASE && id < IDC_CHK_BASE + (int)g_categories.size()) {
                size_t idx = (size_t)(id - IDC_CHK_BASE);
                bool isChecked = (SendMessageW(g_categories[idx].hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED);
                if (g_categories[idx].checked != isChecked) {
                    g_categories[idx].checked = isChecked;
                    RefreshLogsView();
                }
            }
            break;
        }
        case WM_DRAWITEM: {
            LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
            if (dis->CtlID == IDC_BTN_CLEAR) {
                DrawCustomButton(dis);
                return TRUE;
            }
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = (HDC)wParam;
            HWND hCtrl = (HWND)lParam;
            SetTextColor(hdc, g_colText);
            if (hCtrl == g_hEditLogs) {
                SetBkColor(hdc, g_colEditBg);
                return (LRESULT)g_hBrushEdit;
            }
            SetBkColor(hdc, g_colBg);
            return (LRESULT)g_hBrushBg;
        }
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_colText);
            SetBkColor(hdc, g_colEditBg);
            return (LRESULT)g_hBrushEdit;
        }
        case WM_ERASEBKGND: {
            HDC hdc = (HDC)wParam;
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_hBrushBg);
            return 1;
        }
        case WM_DESTROY: {
            KillTimer(hwnd, IDT_TAIL_TIMER);
            if (g_hFontUI) DeleteObject(g_hFontUI);
            if (g_hFontMono) DeleteObject(g_hFontMono);
            if (g_hBrushBg) DeleteObject(g_hBrushBg);
            if (g_hBrushEdit) DeleteObject(g_hBrushEdit);
            PostQuitMessage(0);
            break;
        }
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    HWND existing = FindWindowW(kWndClass, NULL);
    if (existing) {
        ShowWindow(existing, SW_RESTORE);
        SetForegroundWindow(existing);
        return 0;
    }

    InitCommonControls();
    InitPathsAndLang();

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = kWndClass;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(g_colBg);

    std::wstring iconPath = g_rootDir + L"\\icon.ico";
    if (FileExistsW(iconPath)) {
        wc.hIcon = (HICON)LoadImageW(NULL, iconPath.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE);
        wc.hIconSm = (HICON)LoadImageW(NULL, iconPath.c_str(), IMAGE_ICON, 16, 16, LR_LOADFROMFILE);
    }

    RegisterClassExW(&wc);

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = 720;
    int winH = 520;
    int posX = (screenW - winW) / 2;
    int posY = (screenH - winH) / 2;

    HWND hwnd = CreateWindowExW(
        0, kWndClass, T_WIN_TITLE.get(),
        WS_OVERLAPPEDWINDOW,
        posX, posY, winW, winH,
        NULL, NULL, hInstance, NULL
    );
    if (!hwnd) return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
