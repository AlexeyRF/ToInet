#include "ui.hpp"
#include "controller.hpp"
#include "utils.hpp"
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <vector>
#include <string>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace ui {

static const wchar_t* kMainWndClass = L"ToInetMainDashboardClass";
#define WM_TRAYICON     (WM_APP + 10)
#define IDT_STATUS      1

// Tray Menu IDs
enum {
    IDM_OPEN_UI = 1001,
    IDM_TOGGLE_ALL,
    IDM_MODE_INETCPL,
    IDM_MODE_TUN,
    IDM_MODE_EVPN,
    IDM_MODE_EMPTY,
    IDM_TOG_BYEDPI,
    IDM_TOG_TOR,
    IDM_TOG_OPERA,
    IDM_TOG_SSH,
    IDM_TOG_VLESS,
    IDM_TOG_TGWS,
    IDM_TOG_PROXIFIER,
    IDM_DNS_COMMS,
    IDM_DNS_GOOGLE,
    IDM_DNS_CF,
    IDM_DNS_AUTO,
    IDM_SHOW_LOGS,
    IDM_AUTOSTART_GUI,
    IDM_MAESTRO,
    IDM_RULES_EDITOR,
    IDM_CLEAR_CACHE,
    IDM_OPEN_FOLDER,
    IDM_CREATE_SHORTCUT,
    IDM_BROWSER_PROPS,
    IDM_RESTART,
    IDM_EXIT
};

// Main Window Control IDs
enum {
    IDC_NAV_HOME = 2001,
    IDC_NAV_PROV,
    ID_NAV_SETTINGS,
    IDC_BTN_POWER,
    IDC_LBL_STATUS,
    IDC_LBL_MODE,
    IDC_COMBO_MODE,

    // Provider page
    IDC_BD_TOG = 2101, IDC_BD_RST, IDC_BD_SET,
    IDC_TOR_TOG, IDC_TOR_RST, IDC_TOR_SET,
    IDC_OP_TOG, IDC_OP_RST, IDC_OP_SET,
    IDC_SSH_TOG, IDC_SSH_RST, IDC_SSH_SET,
    IDC_VL_TOG, IDC_VL_RST, IDC_VL_SET,
    IDC_TG_TOG, IDC_TG_RST, IDC_TG_SET,

    // Settings page
    IDC_SET_LOGS = 2201,
    IDC_SET_AUTOSTART,
    IDC_SET_RULES,
    IDC_SET_PROGRAMS,
    IDC_SET_MAESTRO,
    IDC_SET_CACHE,
    IDC_SET_FOLDER,
    IDC_SET_SHORTCUT
};

static HWND g_hMainWnd = nullptr;
static NOTIFYICONDATAW g_nid = {};
static HICON g_hIcon = nullptr;
static int g_activeTab = 0;

static HFONT g_fntTitle = nullptr;
static HFONT g_fntBig = nullptr;
static HFONT g_fntBold = nullptr;
static HFONT g_fntNorm = nullptr;

static HBRUSH g_brBg = nullptr;
static HBRUSH g_brSide = nullptr;
static HBRUSH g_brCard = nullptr;
static HWND g_hoveredBtn = nullptr;

static COLORREF g_cBg = RGB(20, 20, 20);
static COLORREF g_cSide = RGB(26, 26, 26);
static COLORREF g_cCard = RGB(34, 34, 34);
static COLORREF g_cText = RGB(224, 224, 224);

static std::vector<HWND> g_page0, g_page1, g_page2;
static HWND g_hBtnPower, g_hLblStatus, g_hComboMode;
static HWND g_hBdTog, g_hTorTog, g_hOpTog, g_hSshTog, g_hVlTog, g_hTgTog;

static void LaunchTool(const wchar_t* exeName) {
    std::wstring path = utils::GetBaseDir() + L"\\bin\\" + exeName;
    if (utils::FileExistsW(path)) {
        PROCESS_INFORMATION pi = {};
        utils::StartProcess(path, {}, utils::GetBaseDir(), false, pi);
        if (pi.hProcess) CloseHandle(pi.hProcess);
        if (pi.hThread) CloseHandle(pi.hThread);
    }
}

static void SwitchPage(int idx) {
    g_activeTab = idx;
    for (HWND h : g_page0) ShowWindow(h, idx == 0 ? SW_SHOW : SW_HIDE);
    for (HWND h : g_page1) ShowWindow(h, idx == 1 ? SW_SHOW : SW_HIDE);
    for (HWND h : g_page2) ShowWindow(h, idx == 2 ? SW_SHOW : SW_HIDE);
    InvalidateRect(g_hMainWnd, nullptr, TRUE);
}

void RefreshUiState() {
    if (!g_hMainWnd) return;
    auto& sc = controller::ServiceController::Instance();
    bool on = sc.IsProxyEnabled();

    SetWindowTextW(g_hBtnPower, on ? utils::T(L"ОТКЛЮЧИТЬ", L"DISCONNECT").c_str()
                                   : utils::T(L"ПОДКЛЮЧИТЬ", L"CONNECT").c_str());
    SetWindowTextW(g_hLblStatus, on ? utils::T(L"Статус: Подключено", L"Status: Connected").c_str()
                                    : utils::T(L"Статус: Отключено", L"Status: Disconnected").c_str());

    SetWindowTextW(g_hBdTog, sc.byedpi.IsRunning() ? L"Stop" : L"Start");
    SetWindowTextW(g_hTorTog, sc.tor.IsRunning() ? L"Stop" : L"Start");
    SetWindowTextW(g_hOpTog, sc.opera.IsRunning() ? L"Stop" : L"Start");
    SetWindowTextW(g_hSshTog, sc.ssh.IsRunning() ? L"Stop" : L"Start");
    SetWindowTextW(g_hVlTog, sc.vless.IsRunning() ? L"Stop" : L"Start");
    SetWindowTextW(g_hTgTog, sc.tgws.IsRunning() ? L"Stop" : L"Start");

    std::string mode = sc.GetModeType();
    int sel = 0;
    if (mode == "tun") sel = 1;
    else if (mode == "evpn") sel = 2;
    else if (mode == "empty") sel = 3;
    SendMessageW(g_hComboMode, CB_SETCURSEL, sel, 0);

    InvalidateRect(g_hBtnPower, nullptr, FALSE);
}

void ShowMainWindow() {
    if (!g_hMainWnd) return;
    ShowWindow(g_hMainWnd, SW_RESTORE);
    ShowWindow(g_hMainWnd, SW_SHOW);
    SetForegroundWindow(g_hMainWnd);
    RefreshUiState();
}

static void ShowTrayContextMenu() {
    auto& sc = controller::ServiceController::Instance();
    sc.UpdateStatus();

    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, IDM_OPEN_UI, utils::T(L"Открыть интерфейс", L"Open Interface").c_str());
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_TOGGLE_ALL,
        sc.IsProxyEnabled() ? utils::T(L"Отключить всё", L"Disconnect All").c_str()
                            : utils::T(L"Подключить всё", L"Connect All").c_str());

    HMENU hModeMenu = CreatePopupMenu();
    std::string m = sc.GetModeType();
    AppendMenuW(hModeMenu, MF_STRING | (m == "inetcpl" ? MF_CHECKED : 0), IDM_MODE_INETCPL, L"InetCpl (Системный прокси)");
    AppendMenuW(hModeMenu, MF_STRING | (m == "tun" ? MF_CHECKED : 0), IDM_MODE_TUN, L"Sing-box TUN");
    AppendMenuW(hModeMenu, MF_STRING | (m == "evpn" ? MF_CHECKED : 0), IDM_MODE_EVPN, L"EVPN");
    AppendMenuW(hModeMenu, MF_STRING | (m == "empty" ? MF_CHECKED : 0), IDM_MODE_EMPTY, L"EMPTY (Proxifier)");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hModeMenu, utils::T(L"Режим работы", L"Operation Mode").c_str());

    HMENU hProvMenu = CreatePopupMenu();
    AppendMenuW(hProvMenu, MF_STRING | (sc.byedpi.IsRunning() ? MF_CHECKED : 0), IDM_TOG_BYEDPI, L"zDPI (ByeDPI)");
    AppendMenuW(hProvMenu, MF_STRING | (sc.tor.IsRunning() ? MF_CHECKED : 0), IDM_TOG_TOR, L"Tor");
    AppendMenuW(hProvMenu, MF_STRING | (sc.opera.IsRunning() ? MF_CHECKED : 0), IDM_TOG_OPERA, L"Opera Proxy");
    AppendMenuW(hProvMenu, MF_STRING | (sc.ssh.IsRunning() ? MF_CHECKED : 0), IDM_TOG_SSH, L"SSH Tunnel");
    AppendMenuW(hProvMenu, MF_STRING | (sc.vless.IsRunning() ? MF_CHECKED : 0), IDM_TOG_VLESS, L"VLESS");
    AppendMenuW(hProvMenu, MF_STRING | (sc.tgws.IsRunning() ? MF_CHECKED : 0), IDM_TOG_TGWS, L"TGWS Proxy");
    AppendMenuW(hProvMenu, MF_STRING | (sc.modeMgr.IsProxifierRunning() ? MF_CHECKED : 0), IDM_TOG_PROXIFIER, L"Proxifier");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hProvMenu, utils::T(L"Провайдеры", L"Providers").c_str());

    HMENU hSysMenu = CreatePopupMenu();
    AppendMenuW(hSysMenu, MF_STRING, IDM_SHOW_LOGS, utils::T(L"Показать логи приложения", L"Show Application Logs").c_str());
    AppendMenuW(hSysMenu, MF_STRING, IDM_AUTOSTART_GUI, utils::T(L"Настройки автозапуска", L"Autostart Settings").c_str());
    AppendMenuW(hSysMenu, MF_STRING, IDM_RULES_EDITOR, utils::T(L"Редактор правил", L"Rules Editor").c_str());
    AppendMenuW(hSysMenu, MF_STRING, IDM_MAESTRO, L"Maestro");
    AppendMenuW(hSysMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hSysMenu, MF_STRING, IDM_CLEAR_CACHE, utils::T(L"Очистка кеша", L"Clear Cache").c_str());
    AppendMenuW(hSysMenu, MF_STRING, IDM_OPEN_FOLDER, utils::T(L"Открыть папку проекта", L"Open Project Folder").c_str());
    AppendMenuW(hSysMenu, MF_STRING, IDM_CREATE_SHORTCUT, utils::T(L"Создать ярлык", L"Create Shortcut").c_str());
    AppendMenuW(hSysMenu, MF_STRING, IDM_BROWSER_PROPS, utils::T(L"Свойства браузера", L"Browser Properties").c_str());

    HMENU hDnsMenu = CreatePopupMenu();
    AppendMenuW(hDnsMenu, MF_STRING, IDM_DNS_COMMS, L"Comms DNS (8.8.8.8 / 1.1.1.1)");
    AppendMenuW(hDnsMenu, MF_STRING, IDM_DNS_GOOGLE, L"Google DNS");
    AppendMenuW(hDnsMenu, MF_STRING, IDM_DNS_CF, L"Cloudflare DNS");
    AppendMenuW(hDnsMenu, MF_STRING, IDM_DNS_AUTO, L"Auto (DHCP)");
    AppendMenuW(hSysMenu, MF_POPUP, (UINT_PTR)hDnsMenu, L"DNS");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hSysMenu, utils::T(L"Системные опции", L"System Options").c_str());

    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_RESTART, utils::T(L"Перезапустить", L"Restart").c_str());
    AppendMenuW(hMenu, MF_STRING, IDM_EXIT, utils::T(L"Выход", L"Exit").c_str());

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(g_hMainWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_hMainWnd, nullptr);
    DestroyMenu(hMenu);
}

static LRESULT CALLBACK BtnSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (msg == WM_MOUSEMOVE) {
        if (g_hoveredBtn != hwnd) {
            g_hoveredBtn = hwnd;
            InvalidateRect(hwnd, nullptr, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (g_hoveredBtn == hwnd) {
            g_hoveredBtn = nullptr;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void DrawBtn(LPDRAWITEMSTRUCT dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool hov = (dis->hwndItem == g_hoveredBtn);
    bool prs = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF bg = RGB(45, 45, 45);
    COLORREF brd = RGB(65, 65, 65);
    if (dis->CtlID == IDC_BTN_POWER) {
        bool on = controller::ServiceController::Instance().IsProxyEnabled();
        bg = on ? (hov ? RGB(170, 50, 50) : RGB(140, 40, 40)) : (hov ? RGB(45, 130, 75) : RGB(35, 105, 60));
        brd = on ? RGB(195, 70, 70) : RGB(60, 155, 90);
    } else if (dis->CtlID == IDC_NAV_HOME || dis->CtlID == IDC_NAV_PROV || dis->CtlID == ID_NAV_SETTINGS) {
        int tab = (dis->CtlID == IDC_NAV_HOME) ? 0 : (dis->CtlID == IDC_NAV_PROV ? 1 : 2);
        bg = (g_activeTab == tab) ? RGB(50, 75, 105) : (hov ? RGB(42, 42, 42) : RGB(26, 26, 26));
        brd = bg;
    } else if (hov) {
        bg = RGB(60, 60, 60);
    }
    if (prs) bg = RGB(30, 30, 30);

    HBRUSH hBr = CreateSolidBrush(bg);
    HPEN hPn = CreatePen(PS_SOLID, 1, brd);
    HBRUSH oBr = (HBRUSH)SelectObject(hdc, hBr);
    HPEN oPn = (HPEN)SelectObject(hdc, hPn);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);
    SelectObject(hdc, oBr);
    SelectObject(hdc, oPn);
    DeleteObject(hBr);
    DeleteObject(hPn);

    wchar_t txt[128] = { 0 };
    GetWindowTextW(dis->hwndItem, txt, 128);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(240, 240, 240));
    HFONT oF = (HFONT)SelectObject(hdc, dis->CtlID == IDC_BTN_POWER ? g_fntBig : g_fntBold);
    DrawTextW(hdc, txt, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oF);
}

static HWND MakeBtn(HWND p, int id, const wchar_t* t, int x, int y, int w, int h) {
    HWND b = CreateWindowExW(0, L"BUTTON", t, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        x, y, w, h, p, (HMENU)(UINT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SetWindowSubclass(b, BtnSubclassProc, 1, 0);
    return b;
}

static HWND MakeLbl(HWND p, const wchar_t* t, int x, int y, int w, int h, HFONT f = nullptr, int id = 0) {
    HWND l = CreateWindowExW(0, L"STATIC", t, WS_CHILD | WS_VISIBLE,
        x, y, w, h, p, (HMENU)(UINT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(l, WM_SETFONT, (WPARAM)(f ? f : g_fntNorm), TRUE);
    return l;
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hMainWnd = hwnd;
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

            g_fntTitle = CreateFontW(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fntBig = CreateFontW(-16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fntBold = CreateFontW(-13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fntNorm = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

            g_brBg = CreateSolidBrush(g_cBg);
            g_brSide = CreateSolidBrush(g_cSide);
            g_brCard = CreateSolidBrush(g_cCard);

            // Sidebar (0..180)
            MakeLbl(hwnd, L"ToInet-MAX", 20, 20, 150, 30, g_fntTitle);
            MakeBtn(hwnd, IDC_NAV_HOME, utils::T(L"Главная", L"Home").c_str(), 15, 70, 150, 38);
            MakeBtn(hwnd, IDC_NAV_PROV, utils::T(L"Провайдеры", L"Providers").c_str(), 15, 116, 150, 38);
            MakeBtn(hwnd, ID_NAV_SETTINGS, utils::T(L"Настройки", L"Settings").c_str(), 15, 162, 150, 38);

            // Page 0: Home (x=200..)
            g_hBtnPower = MakeBtn(hwnd, IDC_BTN_POWER, L"ПОДКЛЮЧИТЬ", 320, 120, 240, 70);
            g_hLblStatus = MakeLbl(hwnd, L"Статус: Отключено", 260, 210, 360, 24, g_fntBig, IDC_LBL_STATUS);
            HWND lblM = MakeLbl(hwnd, utils::T(L"Режим работы:", L"Mode:").c_str(), 260, 260, 140, 24, g_fntBold);
            g_hComboMode = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                400, 258, 200, 120, hwnd, (HMENU)IDC_COMBO_MODE, GetModuleHandleW(nullptr), nullptr);
            SendMessageW(g_hComboMode, WM_SETFONT, (WPARAM)g_fntNorm, TRUE);
            SendMessageW(g_hComboMode, CB_ADDSTRING, 0, (LPARAM)L"InetCpl (Системный прокси)");
            SendMessageW(g_hComboMode, CB_ADDSTRING, 0, (LPARAM)L"Sing-box TUN");
            SendMessageW(g_hComboMode, CB_ADDSTRING, 0, (LPARAM)L"EVPN");
            SendMessageW(g_hComboMode, CB_ADDSTRING, 0, (LPARAM)L"EMPTY (Proxifier)");
            g_page0 = { g_hBtnPower, g_hLblStatus, lblM, g_hComboMode };

            // Page 1: Providers
            struct ProvRow { const wchar_t* name; int idTog, idRst, idSet; HWND* pTog; };
            ProvRow rows[] = {
                { L"zDPI (ByeDPI)", IDC_BD_TOG, IDC_BD_RST, IDC_BD_SET, &g_hBdTog },
                { L"Tor (Onion / Bridges)", IDC_TOR_TOG, IDC_TOR_RST, IDC_TOR_SET, &g_hTorTog },
                { L"Opera Proxy (VPN)", IDC_OP_TOG, IDC_OP_RST, IDC_OP_SET, &g_hOpTog },
                { L"SSH Tunnel (SOCKS5)", IDC_SSH_TOG, IDC_SSH_RST, IDC_SSH_SET, &g_hSshTog },
                { L"VLESS (sing-box)", IDC_VL_TOG, IDC_VL_RST, IDC_VL_SET, &g_hVlTog },
                { L"Telegram WS (TGWS)", IDC_TG_TOG, IDC_TG_RST, IDC_TG_SET, &g_hTgTog }
            };
            int y = 40;
            for (const auto& r : rows) {
                HWND l = MakeLbl(hwnd, r.name, 210, y + 6, 220, 24, g_fntBold);
                HWND bt = MakeBtn(hwnd, r.idTog, L"Start", 440, y, 80, 32);
                HWND br = MakeBtn(hwnd, r.idRst, L"Restart", 528, y, 80, 32);
                HWND bs = MakeBtn(hwnd, r.idSet, L"Settings", 616, y, 90, 32);
                *(r.pTog) = bt;
                g_page1.push_back(l); g_page1.push_back(bt); g_page1.push_back(br); g_page1.push_back(bs);
                y += 52;
            }

            // Page 2: Settings & Diagnostics
            struct SetBtn { const wchar_t* label; int id; };
            SetBtn sbtns[] = {
                { L"Показать логи приложения", IDC_SET_LOGS },
                { L"Настройки автозапуска", IDC_SET_AUTOSTART },
                { L"Редактор правил маршрутизации", IDC_SET_RULES },
                { L"Доп. программы", IDC_SET_PROGRAMS },
                { L"Запустить Maestro", IDC_SET_MAESTRO },
                { L"Очистить кеш (data)", IDC_SET_CACHE },
                { L"Открыть папку проекта", IDC_SET_FOLDER },
                { L"Создать ярлык на рабочем столе", IDC_SET_SHORTCUT }
            };
            y = 40;
            for (const auto& sb : sbtns) {
                HWND b = MakeBtn(hwnd, sb.id, sb.label, 220, y, 460, 36);
                g_page2.push_back(b);
                y += 46;
            }

            SwitchPage(0);
            RefreshUiState();
            SetTimer(hwnd, IDT_STATUS, 2000, nullptr);
            break;
        }
        case WM_TIMER: {
            if (wParam == IDT_STATUS) {
                controller::ServiceController::Instance().UpdateStatus();
            }
            break;
        }
        case WM_TRAYICON: {
            if (lParam == WM_LBUTTONUP) {
                ShowMainWindow();
            } else if (lParam == WM_RBUTTONUP) {
                ShowTrayContextMenu();
            }
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            auto& sc = controller::ServiceController::Instance();
            if (id == IDC_NAV_HOME) SwitchPage(0);
            else if (id == IDC_NAV_PROV) SwitchPage(1);
            else if (id == ID_NAV_SETTINGS) SwitchPage(2);
            else if (id == IDC_BTN_POWER || id == IDM_TOGGLE_ALL) sc.ToggleAll();
            else if (id == IDC_COMBO_MODE && HIWORD(wParam) == CBN_SELCHANGE) {
                int sel = (int)SendMessageW(g_hComboMode, CB_GETCURSEL, 0, 0);
                const char* modes[] = { "inetcpl", "tun", "evpn", "empty" };
                if (sel >= 0 && sel < 4) sc.SetModeType(modes[sel]);
            }
            else if (id == IDC_BD_TOG || id == IDM_TOG_BYEDPI) sc.ToggleByeDPI();
            else if (id == IDC_BD_RST) { sc.byedpi.Restart(); sc.UpdateStatus(); }
            else if (id == IDC_BD_SET) LaunchTool(L"byedpi_tester.exe");
            else if (id == IDC_TOR_TOG || id == IDM_TOG_TOR) sc.ToggleTor();
            else if (id == IDC_TOR_RST) { sc.tor.Restart(); sc.UpdateStatus(); }
            else if (id == IDC_TOR_SET) LaunchTool(L"edit_bridges.exe");
            else if (id == IDC_OP_TOG || id == IDM_TOG_OPERA) sc.ToggleOpera();
            else if (id == IDC_OP_RST) { sc.opera.Restart(); sc.UpdateStatus(); }
            else if (id == IDC_OP_SET) LaunchTool(L"opera_settings.exe");
            else if (id == IDC_SSH_TOG || id == IDM_TOG_SSH) sc.ToggleSsh();
            else if (id == IDC_SSH_RST) { sc.ssh.Restart(); sc.UpdateStatus(); }
            else if (id == IDC_SSH_SET) LaunchTool(L"ssh_settings.exe");
            else if (id == IDC_VL_TOG || id == IDM_TOG_VLESS) sc.ToggleVless();
            else if (id == IDC_VL_RST) { sc.vless.Restart(); sc.UpdateStatus(); }
            else if (id == IDC_VL_SET) LaunchTool(L"vless_settings.exe");
            else if (id == IDC_TG_TOG || id == IDM_TOG_TGWS) sc.ToggleTgws();
            else if (id == IDC_TG_RST) { sc.tgws.Restart(); sc.UpdateStatus(); }
            else if (id == IDC_TG_SET) LaunchTool(L"tgws_settings.exe");
            else if (id == IDM_TOG_PROXIFIER) sc.ToggleProxifier();
            else if (id == IDM_OPEN_UI) ShowMainWindow();
            else if (id == IDM_MODE_INETCPL) sc.SetModeType("inetcpl");
            else if (id == IDM_MODE_TUN) sc.SetModeType("tun");
            else if (id == IDM_MODE_EVPN) sc.SetModeType("evpn");
            else if (id == IDM_MODE_EMPTY) sc.SetModeType("empty");
            else if (id == IDM_DNS_COMMS) sc.SetDns("comms");
            else if (id == IDM_DNS_GOOGLE) sc.SetDns("google");
            else if (id == IDM_DNS_CF) sc.SetDns("cloudflare");
            else if (id == IDM_DNS_AUTO) sc.SetDns("auto");
            else if (id == IDM_SHOW_LOGS || id == IDC_SET_LOGS) LaunchTool(L"app_log_window.exe");
            else if (id == IDM_AUTOSTART_GUI || id == IDC_SET_AUTOSTART) LaunchTool(L"autostart_settings.exe");
            else if (id == IDM_RULES_EDITOR || id == IDC_SET_RULES) LaunchTool(L"rules_editor.exe");
            else if (id == IDC_SET_PROGRAMS) LaunchTool(L"programs_settings.exe");
            else if (id == IDM_MAESTRO || id == IDC_SET_MAESTRO) LaunchTool(L"maestro.exe");
            else if (id == IDM_CLEAR_CACHE || id == IDC_SET_CACHE) utils::CleanDataDirectory();
            else if (id == IDM_OPEN_FOLDER || id == IDC_SET_FOLDER) utils::OpenProjectFolder();
            else if (id == IDM_CREATE_SHORTCUT || id == IDC_SET_SHORTCUT) utils::CreateDesktopShortcut();
            else if (id == IDM_BROWSER_PROPS) utils::OpenBrowserProperties();
            else if (id == IDM_RESTART) sc.RestartApp();
            else if (id == IDM_EXIT) sc.ExitApp();
            break;
        }
        case WM_DRAWITEM: {
            DrawBtn((LPDRAWITEMSTRUCT)lParam);
            return TRUE;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_cText);
            SetBkColor(hdc, g_cBg);
            return (LRESULT)g_brBg;
        }
        case WM_ERASEBKGND: {
            HDC hdc = (HDC)wParam;
            RECT rc; GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_brBg);
            RECT side = { 0, 0, 180, rc.bottom };
            FillRect(hdc, &side, g_brSide);
            return 1;
        }
        case WM_CLOSE: {
            if (controller::ServiceController::Instance().IsEasyMode()) {
                controller::ServiceController::Instance().ExitApp();
            } else {
                ShowWindow(hwnd, SW_HIDE);
            }
            return 0;
        }
        case WM_DESTROY: {
            KillTimer(hwnd, IDT_STATUS);
            CleanupTray();
            PostQuitMessage(0);
            break;
        }
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

bool InitTrayAndMainWindow(HINSTANCE hInstance, bool showMainOnStart) {
    InitCommonControls();

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = kMainWndClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(g_cBg);

    std::wstring icoPath = utils::GetBaseDir() + L"\\icon.ico";
    if (utils::FileExistsW(icoPath)) {
        g_hIcon = (HICON)LoadImageW(nullptr, icoPath.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE);
        wc.hIcon = g_hIcon;
        wc.hIconSm = (HICON)LoadImageW(nullptr, icoPath.c_str(), IMAGE_ICON, 16, 16, LR_LOADFROMFILE);
    }
    RegisterClassExW(&wc);

    int w = 760, h = 470;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hwnd = CreateWindowExW(
        0, kMainWndClass, L"ToInet-MAX (C++)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        x, y, w, h, nullptr, nullptr, hInstance, nullptr
    );
    if (!hwnd) return false;

    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = wc.hIconSm ? wc.hIconSm : LoadIconW(nullptr, IDI_APPLICATION);
    wcscpy_s(g_nid.szTip, L"ToInet-MAX (C++)");
    Shell_NotifyIconW(NIM_ADD, &g_nid);

    controller::ServiceController::Instance().SetStatusCallback([]() {
        RefreshUiState();
    });

    if (showMainOnStart) {
        ShowMainWindow();
    }
    return true;
}

void CleanupTray() {
    if (g_nid.hWnd) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_nid.hWnd = nullptr;
    }
}

} // namespace ui
