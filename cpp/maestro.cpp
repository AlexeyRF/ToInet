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
#include "toinet/json.hpp"
#include "toinet/utils.hpp"
#include "toinet/config.hpp"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

enum {
    IDC_BTN_TESTER = 101,
    IDC_BTN_RULES,
    IDC_BTN_BRIDGES,
    IDC_BTN_OPERA,
    IDC_BTN_SSH,
    IDC_BTN_VLESS,
    IDC_BTN_TGWS,
    IDC_BTN_AUTOSTART,
    IDC_BTN_CLOSE
};

static HFONT g_fntTitle, g_fntBold, g_fntNorm;
static HBRUSH g_brBg;

static void LaunchBin(const wchar_t* exe) {
    std::wstring p = utils::GetBaseDir() + L"\\bin\\" + exe;
    if (utils::FileExistsW(p)) {
        PROCESS_INFORMATION pi = {};
        utils::StartProcess(p, {}, utils::GetBaseDir(), false, pi);
        if (pi.hProcess) CloseHandle(pi.hProcess);
        if (pi.hThread) CloseHandle(pi.hThread);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
            g_fntTitle = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fntBold = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fntNorm = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_brBg = CreateSolidBrush(RGB(22, 22, 22));

            HWND t = CreateWindowExW(0, L"STATIC", L"ToInet Maestro — Центр настройки (C++)", WS_CHILD | WS_VISIBLE,
                20, 15, 440, 28, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            SendMessageW(t, WM_SETFONT, (WPARAM)g_fntTitle, TRUE);

            struct Item { const wchar_t* label; int id; };
            Item items[] = {
                { L"Тестер стратегий zDPI (ByeDPI)", IDC_BTN_TESTER },
                { L"Редактор правил маршрутизации", IDC_BTN_RULES },
                { L"Редактор мостов Tor", IDC_BTN_BRIDGES },
                { L"Настройки Opera Proxy", IDC_BTN_OPERA },
                { L"Настройки SSH Туннеля", IDC_BTN_SSH },
                { L"Настройки VLESS", IDC_BTN_VLESS },
                { L"Настройки Telegram WS (TGWS)", IDC_BTN_TGWS },
                { L"Настройки автозапуска", IDC_BTN_AUTOSTART }
            };
            int y = 60;
            for (const auto& it : items) {
                HWND b = CreateWindowExW(0, L"BUTTON", it.label, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    20, y, 440, 34, hwnd, (HMENU)(UINT_PTR)it.id, GetModuleHandleW(nullptr), nullptr);
                SendMessageW(b, WM_SETFONT, (WPARAM)g_fntNorm, TRUE);
                y += 42;
            }
            HWND bc = CreateWindowExW(0, L"BUTTON", L"Закрыть", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                340, y + 8, 120, 34, hwnd, (HMENU)IDC_BTN_CLOSE, GetModuleHandleW(nullptr), nullptr);
            SendMessageW(bc, WM_SETFONT, (WPARAM)g_fntBold, TRUE);
            break;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case IDC_BTN_TESTER: LaunchBin(L"byedpi_tester.exe"); break;
                case IDC_BTN_RULES: LaunchBin(L"rules_editor.exe"); break;
                case IDC_BTN_BRIDGES: LaunchBin(L"edit_bridges.exe"); break;
                case IDC_BTN_OPERA: LaunchBin(L"opera_settings.exe"); break;
                case IDC_BTN_SSH: LaunchBin(L"ssh_settings.exe"); break;
                case IDC_BTN_VLESS: LaunchBin(L"vless_settings.exe"); break;
                case IDC_BTN_TGWS: LaunchBin(L"tgws_settings.exe"); break;
                case IDC_BTN_AUTOSTART: LaunchBin(L"autostart_settings.exe"); break;
                case IDC_BTN_CLOSE: DestroyWindow(hwnd); break;
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            SetTextColor((HDC)wParam, RGB(230, 230, 230));
            SetBkColor((HDC)wParam, RGB(22, 22, 22));
            return (LRESULT)g_brBg;
        }
        case WM_ERASEBKGND: {
            RECT rc; GetClientRect(hwnd, &rc);
            FillRect((HDC)wParam, &rc, g_brBg);
            return 1;
        }
        case WM_DESTROY: PostQuitMessage(0); break;
        default: return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nShow) {
    InitCommonControls();
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ToInetMaestroClass";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(22, 22, 22));
    RegisterClassExW(&wc);

    int w = 495, h = 485;
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"ToInet Maestro",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2,
        w, h, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nShow);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
