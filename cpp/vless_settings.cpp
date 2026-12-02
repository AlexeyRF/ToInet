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

#define IDC_EDIT_URL 101
#define IDC_BTN_SAVE 102
#define IDC_BTN_CANCEL 103

static HWND g_hEditUrl, g_hBtnSave, g_hBtnCancel, g_hovered = nullptr;
static HFONT g_fntBold, g_fntNorm;
static HBRUSH g_brBg, g_brEdit;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
            g_fntBold = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fntNorm = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_brBg = CreateSolidBrush(RGB(24, 24, 24));
            g_brEdit = CreateSolidBrush(RGB(38, 38, 38));

            HWND lbl = CreateWindowExW(0, L"STATIC", L"VLESS URL (vless://...):", WS_CHILD | WS_VISIBLE,
                15, 15, 450, 22, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            SendMessageW(lbl, WM_SETFONT, (WPARAM)g_fntBold, TRUE);

            json::Value cfg = config::LoadConfig();
            std::wstring curUrl = utils::Utf8ToUtf16(cfg.getString("vless_url", ""));
            g_hEditUrl = CreateWindowExW(0, L"EDIT", curUrl.c_str(),
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                15, 42, 490, 28, hwnd, (HMENU)IDC_EDIT_URL, GetModuleHandleW(nullptr), nullptr);
            SetWindowTheme(g_hEditUrl, L"DarkMode_Explorer", nullptr);
            SendMessageW(g_hEditUrl, WM_SETFONT, (WPARAM)g_fntNorm, TRUE);

            g_hBtnSave = CreateWindowExW(0, L"BUTTON", L"Сохранить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                295, 86, 100, 32, hwnd, (HMENU)IDC_BTN_SAVE, GetModuleHandleW(nullptr), nullptr);
            g_hBtnCancel = CreateWindowExW(0, L"BUTTON", L"Отмена", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                405, 86, 100, 32, hwnd, (HMENU)IDC_BTN_CANCEL, GetModuleHandleW(nullptr), nullptr);
            SendMessageW(g_hBtnSave, WM_SETFONT, (WPARAM)g_fntBold, TRUE);
            SendMessageW(g_hBtnCancel, WM_SETFONT, (WPARAM)g_fntNorm, TRUE);
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_BTN_SAVE) {
                int len = GetWindowTextLengthW(g_hEditUrl);
                std::wstring w(len + 1, L'\0');
                GetWindowTextW(g_hEditUrl, &w[0], len + 1);
                w.resize(len);
                json::Value cfg = config::LoadConfig();
                cfg["vless_url"] = utils::TrimA(utils::Utf16ToUtf8(w));
                config::SaveConfig(cfg);
                MessageBoxW(hwnd, L"Настройки VLESS сохранены.", L"VLESS", MB_ICONINFORMATION);
                DestroyWindow(hwnd);
            } else if (id == IDC_BTN_CANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(220, 220, 220));
            SetBkColor(hdc, RGB(24, 24, 24));
            return (LRESULT)g_brBg;
        }
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(255, 255, 255));
            SetBkColor(hdc, RGB(38, 38, 38));
            return (LRESULT)g_brEdit;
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
    wc.lpszClassName = L"ToInetVlessSettingsClass";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(24, 24, 24));
    RegisterClassExW(&wc);

    int w = 535, h = 170;
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Настройки VLESS",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2,
        w, h, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nShow);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
