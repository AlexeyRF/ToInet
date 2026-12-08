#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <wininet.h>

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "wininet.lib")

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

constexpr wchar_t kRegInternetSettings[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings";
constexpr wchar_t kRegConnections[]      = L"Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\Connections";

struct ProxyState {
    bool autoDetect = false;
    bool useAutoConfig = false;
    std::wstring autoConfigUrl;

    bool proxyEnabled = false;
    bool bypassLocal = true;
    bool sameForAll = true;

    std::wstring httpHost, httpPort;
    std::wstring secHost, secPort;
    std::wstring ftpHost, ftpPort;
    std::wstring socksHost, socksPort;

    std::wstring exceptions; // semicolon-separated, without <local>
};

bool g_dark = true;
bool g_langEn = false;
HFONT g_font = nullptr;
HFONT g_fontBold = nullptr;
HBRUSH g_bgBrush = nullptr;
HBRUSH g_editBrush = nullptr;
ProxyState g_state;
HWND g_mainWnd = nullptr;

// Main window controls
enum {
    ID_CHK_AUTODETECT = 101,
    ID_CHK_AUTOCONFIG,
    ID_EDT_AUTOCONFIG,
    ID_CHK_PROXY,
    ID_EDT_MAIN_HOST,
    ID_EDT_MAIN_PORT,
    ID_BTN_ADVANCED,
    ID_CHK_BYPASS_LOCAL,
    ID_OK,
    ID_CANCEL,

    // Advanced dialog controls
    ID_ADV_HTTP_HOST = 201,
    ID_ADV_HTTP_PORT,
    ID_ADV_SEC_HOST,
    ID_ADV_SEC_PORT,
    ID_ADV_FTP_HOST,
    ID_ADV_FTP_PORT,
    ID_ADV_SOCKS_HOST,
    ID_ADV_SOCKS_PORT,
    ID_ADV_CHK_SAME,
    ID_ADV_EDT_EXCEPT,
    ID_ADV_OK,
    ID_ADV_CANCEL
};

std::wstring Trim(const std::wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return L"";
    size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

void SplitHostPort(const std::wstring& hp, std::wstring& host, std::wstring& port) {
    std::wstring t = Trim(hp);
    if (t.empty()) { host.clear(); port.clear(); return; }
    // Handle IPv6 [::1]:8080 or host:port
    size_t colon = t.rfind(L':');
    size_t rbracket = t.rfind(L']');
    if (colon != std::wstring::npos && (rbracket == std::wstring::npos || colon > rbracket)) {
        host = Trim(t.substr(0, colon));
        port = Trim(t.substr(colon + 1));
    } else {
        host = t;
        port.clear();
    }
}

std::wstring JoinHostPort(const std::wstring& host, const std::wstring& port) {
    std::wstring h = Trim(host);
    std::wstring p = Trim(port);
    if (h.empty()) return L"";
    if (p.empty()) return h;
    return h + L":" + p;
}

std::wstring GetEditText(HWND h) {
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return L"";
    std::wstring s(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(h, s.data(), len + 1);
    s.resize(static_cast<size_t>(len));
    return s;
}

void DetectAppPreferences() {
    wchar_t exePath[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir(exePath);
    size_t p = dir.find_last_of(L"\\/");
    if (p != std::wstring::npos) dir = dir.substr(0, p);

    std::wstring cfgPath = dir + L"\\..\\config.json";
    std::ifstream f(cfgPath);
    if (!f.is_open()) {
        cfgPath = dir + L"\\config.json";
        f.open(cfgPath);
    }
    if (f.is_open()) {
        std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (content.find("\"theme\"") != std::string::npos && content.find("\"light\"") != std::string::npos) {
            g_dark = false;
        }
        if (content.find("\"language\"") != std::string::npos && content.find("\"en\"") != std::string::npos) {
            g_langEn = true;
        }
    }
}

void LoadProxyFromRegistry(ProxyState& st) {
    st = ProxyState{};
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegInternetSettings, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        auto readDword = [&](const wchar_t* name, DWORD defVal) -> DWORD {
            DWORD val = defVal, sz = sizeof(val), type = 0;
            if (RegQueryValueExW(hKey, name, nullptr, &type, reinterpret_cast<LPBYTE>(&val), &sz) == ERROR_SUCCESS && type == REG_DWORD)
                return val;
            return defVal;
        };
        auto readStr = [&](const wchar_t* name) -> std::wstring {
            DWORD sz = 0, type = 0;
            if (RegQueryValueExW(hKey, name, nullptr, &type, nullptr, &sz) == ERROR_SUCCESS && sz > 0 && (type == REG_SZ || type == REG_EXPAND_SZ)) {
                std::wstring buf(sz / sizeof(wchar_t), L'\0');
                if (RegQueryValueExW(hKey, name, nullptr, &type, reinterpret_cast<LPBYTE>(buf.data()), &sz) == ERROR_SUCCESS) {
                    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
                    return buf;
                }
            }
            return L"";
        };

        st.autoDetect = (readDword(L"AutoDetect", 0) != 0);
        st.autoConfigUrl = readStr(L"AutoConfigURL");
        st.useAutoConfig = !st.autoConfigUrl.empty();
        st.proxyEnabled = (readDword(L"ProxyEnable", 0) != 0);

        std::wstring srv = readStr(L"ProxyServer");
        if (!srv.empty()) {
            if (srv.find(L'=') == std::wstring::npos) {
                st.sameForAll = true;
                SplitHostPort(srv, st.httpHost, st.httpPort);
                st.secHost = st.ftpHost = st.socksHost = st.httpHost;
                st.secPort = st.ftpPort = st.socksPort = st.httpPort;
            } else {
                st.sameForAll = false;
                std::wstringstream ss(srv);
                std::wstring item;
                while (std::getline(ss, item, L';')) {
                    size_t eq = item.find(L'=');
                    if (eq == std::wstring::npos) continue;
                    std::wstring proto = Trim(item.substr(0, eq));
                    std::wstring val = Trim(item.substr(eq + 1));
                    for (auto& ch : proto) ch = towlower(ch);
                    if (proto == L"http") SplitHostPort(val, st.httpHost, st.httpPort);
                    else if (proto == L"https") SplitHostPort(val, st.secHost, st.secPort);
                    else if (proto == L"ftp") SplitHostPort(val, st.ftpHost, st.ftpPort);
                    else if (proto == L"socks") SplitHostPort(val, st.socksHost, st.socksPort);
                }
            }
        }

        std::wstring ovr = readStr(L"ProxyOverride");
        st.bypassLocal = false;
        std::vector<std::wstring> excList;
        std::wstringstream ss(ovr);
        std::wstring tok;
        while (std::getline(ss, tok, L';')) {
            std::wstring t = Trim(tok);
            if (t.empty()) continue;
            std::wstring low = t;
            for (auto& ch : low) ch = towlower(ch);
            if (low == L"<local>") st.bypassLocal = true;
            else excList.push_back(t);
        }
        for (size_t i = 0; i < excList.size(); ++i) {
            if (i > 0) st.exceptions += L"; ";
            st.exceptions += excList[i];
        }

        RegCloseKey(hKey);
    }

    // Also inspect DefaultConnectionSettings bitmask for AutoDetect (0x08) if AutoDetect DWORD wasn't set
    HKEY hConn = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegConnections, 0, KEY_READ, &hConn) == ERROR_SUCCESS) {
        DWORD sz = 0, type = 0;
        if (RegQueryValueExW(hConn, L"DefaultConnectionSettings", nullptr, &type, nullptr, &sz) == ERROR_SUCCESS && sz >= 12) {
            std::vector<BYTE> buf(sz);
            if (RegQueryValueExW(hConn, L"DefaultConnectionSettings", nullptr, &type, buf.data(), &sz) == ERROR_SUCCESS) {
                DWORD flags = *reinterpret_cast<DWORD*>(&buf[8]);
                if (flags & 0x08) st.autoDetect = true;
            }
        }
        RegCloseKey(hConn);
    }
}

void SaveProxyToRegistry(const ProxyState& st) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegInternetSettings, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        DWORD autoDet = st.autoDetect ? 1 : 0;
        RegSetValueExW(hKey, L"AutoDetect", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&autoDet), sizeof(autoDet));

        if (st.useAutoConfig && !Trim(st.autoConfigUrl).empty()) {
            std::wstring url = Trim(st.autoConfigUrl);
            RegSetValueExW(hKey, L"AutoConfigURL", 0, REG_SZ, reinterpret_cast<const BYTE*>(url.c_str()),
                           static_cast<DWORD>((url.size() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hKey, L"AutoConfigURL");
        }

        DWORD pe = st.proxyEnabled ? 1 : 0;
        RegSetValueExW(hKey, L"ProxyEnable", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&pe), sizeof(pe));

        std::wstring srv;
        if (st.sameForAll) {
            srv = JoinHostPort(st.httpHost, st.httpPort);
        } else {
            std::vector<std::wstring> parts;
            std::wstring h = JoinHostPort(st.httpHost, st.httpPort);
            std::wstring s = JoinHostPort(st.secHost, st.secPort);
            std::wstring f = JoinHostPort(st.ftpHost, st.ftpPort);
            std::wstring k = JoinHostPort(st.socksHost, st.socksPort);
            if (!h.empty()) parts.push_back(L"http=" + h);
            if (!s.empty()) parts.push_back(L"https=" + s);
            if (!f.empty()) parts.push_back(L"ftp=" + f);
            if (!k.empty()) parts.push_back(L"socks=" + k);
            for (size_t i = 0; i < parts.size(); ++i) {
                if (i > 0) srv += L";";
                srv += parts[i];
            }
        }
        if (!srv.empty()) {
            RegSetValueExW(hKey, L"ProxyServer", 0, REG_SZ, reinterpret_cast<const BYTE*>(srv.c_str()),
                           static_cast<DWORD>((srv.size() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hKey, L"ProxyServer");
        }

        std::wstring ovr = Trim(st.exceptions);
        if (st.bypassLocal) {
            if (!ovr.empty()) ovr += L";";
            ovr += L"<local>";
        }
        if (!ovr.empty()) {
            RegSetValueExW(hKey, L"ProxyOverride", 0, REG_SZ, reinterpret_cast<const BYTE*>(ovr.c_str()),
                           static_cast<DWORD>((ovr.size() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hKey, L"ProxyOverride");
        }
        RegCloseKey(hKey);
    }

    // Update DefaultConnectionSettings flags byte so Windows Settings / inetcpl stay in sync
    HKEY hConn = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegConnections, 0, KEY_READ | KEY_SET_VALUE, &hConn) == ERROR_SUCCESS) {
        DWORD sz = 0, type = 0;
        if (RegQueryValueExW(hConn, L"DefaultConnectionSettings", nullptr, &type, nullptr, &sz) == ERROR_SUCCESS && sz >= 12) {
            std::vector<BYTE> buf(sz);
            if (RegQueryValueExW(hConn, L"DefaultConnectionSettings", nullptr, &type, buf.data(), &sz) == ERROR_SUCCESS) {
                DWORD flags = 0x01; // direct always set
                if (st.proxyEnabled) flags |= 0x02;
                if (st.useAutoConfig && !Trim(st.autoConfigUrl).empty()) flags |= 0x04;
                if (st.autoDetect) flags |= 0x08;
                *reinterpret_cast<DWORD*>(&buf[8]) = flags;
                RegSetValueExW(hConn, L"DefaultConnectionSettings", 0, REG_BINARY, buf.data(), sz);
            }
        }
        RegCloseKey(hConn);
    }

    InternetSetOptionW(nullptr, INTERNET_OPTION_SETTINGS_CHANGED, nullptr, 0);
    InternetSetOptionW(nullptr, INTERNET_OPTION_REFRESH, nullptr, 0);
}

void ApplyDarkTitleBar(HWND hwnd) {
    BOOL dark = g_dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMUTABLE_DARK_MODE */, &dark, sizeof(dark));
}

HWND MakeCtrl(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND ctrl = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    if (g_dark && (wcscmp(cls, L"Button") == 0 || wcscmp(cls, L"BUTTON") == 0)) {
        SetWindowTheme(ctrl, L"DarkMode_Explorer", nullptr);
    }
    return ctrl;
}

void MakeGroupBox(HWND parent, const wchar_t* title, int x, int y, int w, int h) {
    if (g_dark) {
        MakeCtrl(parent, L"BUTTON", L"", BS_GROUPBOX, x, y, w, h, 0);
        HDC hdc = GetDC(parent);
        HFONT oldF = reinterpret_cast<HFONT>(SelectObject(hdc, g_font));
        SIZE sz{};
        GetTextExtentPoint32W(hdc, title, static_cast<int>(wcslen(title)), &sz);
        SelectObject(hdc, oldF);
        ReleaseDC(parent, hdc);
        MakeCtrl(parent, L"STATIC", title, 0, x + 10, y - 1, sz.cx + 8, 16, 0);
    } else {
        MakeCtrl(parent, L"BUTTON", title, BS_GROUPBOX, x, y, w, h, 0);
    }
}

HWND MakeEdit(HWND parent, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND ctrl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | style,
                                x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                GetModuleHandleW(nullptr), nullptr);
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    if (g_dark) {
        SetWindowTheme(ctrl, L"DarkMode_CFD", nullptr);
    }
    return ctrl;
}

// === Advanced Dialog ("Параметры прокси-сервера") ===
void UpdateAdvDialogStates(HWND dlg) {
    bool same = (SendDlgItemMessageW(dlg, ID_ADV_CHK_SAME, BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(GetDlgItem(dlg, ID_ADV_SEC_HOST), !same);
    EnableWindow(GetDlgItem(dlg, ID_ADV_SEC_PORT), !same);
    EnableWindow(GetDlgItem(dlg, ID_ADV_FTP_HOST), !same);
    EnableWindow(GetDlgItem(dlg, ID_ADV_FTP_PORT), !same);
    EnableWindow(GetDlgItem(dlg, ID_ADV_SOCKS_HOST), !same);
    EnableWindow(GetDlgItem(dlg, ID_ADV_SOCKS_PORT), !same);

    if (same) {
        std::wstring h = GetEditText(GetDlgItem(dlg, ID_ADV_HTTP_HOST));
        std::wstring p = GetEditText(GetDlgItem(dlg, ID_ADV_HTTP_PORT));
        SetWindowTextW(GetDlgItem(dlg, ID_ADV_SEC_HOST), h.c_str());
        SetWindowTextW(GetDlgItem(dlg, ID_ADV_SEC_PORT), p.c_str());
        SetWindowTextW(GetDlgItem(dlg, ID_ADV_FTP_HOST), h.c_str());
        SetWindowTextW(GetDlgItem(dlg, ID_ADV_FTP_PORT), p.c_str());
        SetWindowTextW(GetDlgItem(dlg, ID_ADV_SOCKS_HOST), h.c_str());
        SetWindowTextW(GetDlgItem(dlg, ID_ADV_SOCKS_PORT), p.c_str());
    }
}

LRESULT CALLBACK AdvDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            ApplyDarkTitleBar(hwnd);
            MakeGroupBox(hwnd, g_langEn ? L"Servers" : L"Серверы", 12, 10, 400, 180);
            MakeCtrl(hwnd, L"STATIC", g_langEn ? L"Type" : L"Тип", 0, 26, 32, 65, 18, 0);
            MakeCtrl(hwnd, L"STATIC", g_langEn ? L"Proxy address to use" : L"Адрес прокси-сервера", 0, 100, 32, 200, 18, 0);
            MakeCtrl(hwnd, L"STATIC", g_langEn ? L"Port" : L"Порт", 0, 322, 32, 70, 18, 0);

            auto addProtoRow = [&](const wchar_t* lbl, int y, int idHost, int idPort,
                                   const std::wstring& host, const std::wstring& port) {
                MakeCtrl(hwnd, L"STATIC", lbl, 0, 26, y + 3, 70, 18, 0);
                MakeEdit(hwnd, host.c_str(), 0, 100, y, 206, 22, idHost);
                MakeCtrl(hwnd, L"STATIC", L":", SS_CENTER, 308, y + 3, 10, 18, 0);
                MakeEdit(hwnd, port.c_str(), ES_NUMBER, 322, y, 72, 22, idPort);
            };

            addProtoRow(L"1. HTTP:",   54,  ID_ADV_HTTP_HOST,  ID_ADV_HTTP_PORT,  g_state.httpHost,  g_state.httpPort);
            addProtoRow(L"2. Secure:", 82,  ID_ADV_SEC_HOST,   ID_ADV_SEC_PORT,   g_state.secHost,   g_state.secPort);
            addProtoRow(L"3. FTP:",    110, ID_ADV_FTP_HOST,   ID_ADV_FTP_PORT,   g_state.ftpHost,   g_state.ftpPort);
            addProtoRow(L"4. Socks:",  138, ID_ADV_SOCKS_HOST, ID_ADV_SOCKS_PORT, g_state.socksHost, g_state.socksPort);

            HWND chkSame = MakeCtrl(hwnd, L"BUTTON",
                                    g_langEn ? L"Use the same proxy server for all protocols" : L"Один прокси-сервер для всех протоколов",
                                    BS_AUTOCHECKBOX | WS_TABSTOP, 100, 166, 296, 20, ID_ADV_CHK_SAME);
            SendMessageW(chkSame, BM_SETCHECK, g_state.sameForAll ? BST_CHECKED : BST_UNCHECKED, 0);

            MakeGroupBox(hwnd, g_langEn ? L"Exceptions" : L"Исключения", 12, 198, 400, 132);
            MakeCtrl(hwnd, L"STATIC",
                     g_langEn ? L"Do not use proxy server for addresses beginning with:" : L"Не использовать прокси-сервер для адресов, начинающихся с:",
                     0, 26, 220, 370, 20, 0);
            MakeEdit(hwnd, g_state.exceptions.c_str(), ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL, 26, 244, 370, 56, ID_ADV_EDT_EXCEPT);
            MakeCtrl(hwnd, L"STATIC",
                     g_langEn ? L"Use semicolons (;) to separate entries." : L"Адреса разделяются точкой с запятой (;).",
                     0, 26, 306, 370, 18, 0);

            MakeCtrl(hwnd, L"BUTTON", L"ОК", BS_DEFPUSHBUTTON | WS_TABSTOP, 232, 342, 86, 26, ID_ADV_OK);
            MakeCtrl(hwnd, L"BUTTON", g_langEn ? L"Cancel" : L"Отмена", WS_TABSTOP, 326, 342, 86, 26, ID_ADV_CANCEL);

            UpdateAdvDialogStates(hwnd);
            return 0;
        }
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            if (g_dark) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetTextColor(hdc, RGB(234, 234, 234));
                SetBkColor(hdc, RGB(32, 32, 32));
                return reinterpret_cast<LRESULT>(g_bgBrush);
            }
            break;
        case WM_CTLCOLOREDIT:
            if (g_dark) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetTextColor(hdc, RGB(234, 234, 234));
                SetBkColor(hdc, RGB(44, 44, 44));
                return reinterpret_cast<LRESULT>(g_editBrush);
            }
            break;
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            if (id == ID_ADV_CHK_SAME && code == BN_CLICKED) {
                UpdateAdvDialogStates(hwnd);
            } else if ((id == ID_ADV_HTTP_HOST || id == ID_ADV_HTTP_PORT) && code == EN_CHANGE) {
                if (SendDlgItemMessageW(hwnd, ID_ADV_CHK_SAME, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                    UpdateAdvDialogStates(hwnd);
                }
            } else if (id == ID_ADV_OK) {
                g_state.sameForAll = (SendDlgItemMessageW(hwnd, ID_ADV_CHK_SAME, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_state.httpHost   = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_HTTP_HOST)));
                g_state.httpPort   = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_HTTP_PORT)));
                g_state.secHost    = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_SEC_HOST)));
                g_state.secPort    = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_SEC_PORT)));
                g_state.ftpHost    = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_FTP_HOST)));
                g_state.ftpPort    = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_FTP_PORT)));
                g_state.socksHost  = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_SOCKS_HOST)));
                g_state.socksPort  = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_SOCKS_PORT)));
                g_state.exceptions = Trim(GetEditText(GetDlgItem(hwnd, ID_ADV_EDT_EXCEPT)));
                DestroyWindow(hwnd);
            } else if (id == ID_ADV_CANCEL) {
                DestroyWindow(hwnd);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            EnableWindow(g_mainWnd, TRUE);
            SetForegroundWindow(g_mainWnd);
            SetWindowTextW(GetDlgItem(g_mainWnd, ID_EDT_MAIN_HOST), g_state.httpHost.c_str());
            SetWindowTextW(GetDlgItem(g_mainWnd, ID_EDT_MAIN_PORT), g_state.httpPort.c_str());
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void OpenAdvancedDialog(HWND owner) {
    // Sync current main host/port into httpHost/httpPort before opening
    g_state.httpHost = Trim(GetEditText(GetDlgItem(owner, ID_EDT_MAIN_HOST)));
    g_state.httpPort = Trim(GetEditText(GetDlgItem(owner, ID_EDT_MAIN_PORT)));
    if (g_state.sameForAll) {
        g_state.secHost = g_state.ftpHost = g_state.socksHost = g_state.httpHost;
        g_state.secPort = g_state.ftpPort = g_state.socksPort = g_state.httpPort;
    }

    RECT rcOwner{};
    GetWindowRect(owner, &rcOwner);
    int w = 440, h = 415;
    int x = rcOwner.left + ((rcOwner.right - rcOwner.left) - w) / 2;
    int y = rcOwner.top + ((rcOwner.bottom - rcOwner.top) - h) / 2;

    EnableWindow(owner, FALSE);
    CreateWindowExW(WS_EX_DLGMODALFRAME, L"ToInetProxyAdvDlg",
                    g_langEn ? L"Proxy Settings" : L"Параметры прокси-сервера",
                    WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                    x, y, w, h, owner, nullptr, GetModuleHandleW(nullptr), nullptr);
}

// === Main Dialog ("Настройка параметров локальной сети") ===
void UpdateMainControlStates(HWND hwnd) {
    bool useScript = (SendDlgItemMessageW(hwnd, ID_CHK_AUTOCONFIG, BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(GetDlgItem(hwnd, ID_EDT_AUTOCONFIG), useScript);

    bool useProxy = (SendDlgItemMessageW(hwnd, ID_CHK_PROXY, BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(GetDlgItem(hwnd, ID_EDT_MAIN_HOST), useProxy);
    EnableWindow(GetDlgItem(hwnd, ID_EDT_MAIN_PORT), useProxy);
    EnableWindow(GetDlgItem(hwnd, ID_BTN_ADVANCED), useProxy);
    EnableWindow(GetDlgItem(hwnd, ID_CHK_BYPASS_LOCAL), useProxy);
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            ApplyDarkTitleBar(hwnd);

            // Group 1: Автоматическая настройка
            MakeGroupBox(hwnd, g_langEn ? L"Automatic configuration" : L"Автоматическая настройка", 14, 12, 412, 134);
            MakeCtrl(hwnd, L"STATIC",
                     g_langEn ? L"Automatic configuration may override manual settings. To ensure the use of manual settings, disable automatic configuration."
                              : L"Чтобы использовать установленные вручную параметры, отключите автоматическую настройку.",
                     0, 26, 32, 386, 32, 0);

            HWND chkAuto = MakeCtrl(hwnd, L"BUTTON",
                                    g_langEn ? L"Automatically detect settings" : L"Автоматическое определение параметров",
                                    BS_AUTOCHECKBOX | WS_TABSTOP, 26, 68, 360, 20, ID_CHK_AUTODETECT);
            SendMessageW(chkAuto, BM_SETCHECK, g_state.autoDetect ? BST_CHECKED : BST_UNCHECKED, 0);

            HWND chkScript = MakeCtrl(hwnd, L"BUTTON",
                                      g_langEn ? L"Use automatic configuration script" : L"Использовать сценарий автоматической настройки",
                                      BS_AUTOCHECKBOX | WS_TABSTOP, 26, 92, 360, 20, ID_CHK_AUTOCONFIG);
            SendMessageW(chkScript, BM_SETCHECK, g_state.useAutoConfig ? BST_CHECKED : BST_UNCHECKED, 0);

            MakeCtrl(hwnd, L"STATIC", g_langEn ? L"Address" : L"Адрес", 0, 46, 118, 52, 18, 0);
            MakeEdit(hwnd, g_state.autoConfigUrl.c_str(), 0, 102, 115, 310, 22, ID_EDT_AUTOCONFIG);

            // Group 2: Прокси-сервер
            MakeGroupBox(hwnd, g_langEn ? L"Proxy server" : L"Прокси-сервер", 14, 156, 412, 136);

            HWND chkProxy = MakeCtrl(hwnd, L"BUTTON",
                                     g_langEn ? L"Use a proxy server for your LAN (These settings will not apply to dial-up or VPN connections)."
                                              : L"Использовать прокси-сервер для локальных подключений (не применяется для коммутируемых или VPN-подключений).",
                                     BS_AUTOCHECKBOX | BS_MULTILINE | WS_TABSTOP, 26, 178, 388, 34, ID_CHK_PROXY);
            SendMessageW(chkProxy, BM_SETCHECK, g_state.proxyEnabled ? BST_CHECKED : BST_UNCHECKED, 0);

            MakeCtrl(hwnd, L"STATIC", g_langEn ? L"Address:" : L"Адрес:", 0, 46, 223, 50, 18, 0);
            MakeEdit(hwnd, g_state.httpHost.c_str(), 0, 98, 220, 116, 22, ID_EDT_MAIN_HOST);
            MakeCtrl(hwnd, L"STATIC", g_langEn ? L"Port:" : L"Порт:", 0, 220, 223, 38, 18, 0);
            MakeEdit(hwnd, g_state.httpPort.c_str(), ES_NUMBER, 256, 220, 52, 22, ID_EDT_MAIN_PORT);
            MakeCtrl(hwnd, L"BUTTON", g_langEn ? L"Advanced" : L"Дополнительно", WS_TABSTOP, 314, 219, 102, 24, ID_BTN_ADVANCED);

            HWND chkBypass = MakeCtrl(hwnd, L"BUTTON",
                                      g_langEn ? L"Bypass proxy server for local addresses" : L"Не использовать прокси-сервер для локальных адресов",
                                      BS_AUTOCHECKBOX | WS_TABSTOP, 46, 256, 360, 20, ID_CHK_BYPASS_LOCAL);
            SendMessageW(chkBypass, BM_SETCHECK, g_state.bypassLocal ? BST_CHECKED : BST_UNCHECKED, 0);

            MakeCtrl(hwnd, L"BUTTON", L"ОК", BS_DEFPUSHBUTTON | WS_TABSTOP, 244, 304, 86, 26, ID_OK);
            MakeCtrl(hwnd, L"BUTTON", g_langEn ? L"Cancel" : L"Отмена", WS_TABSTOP, 340, 304, 86, 26, ID_CANCEL);

            UpdateMainControlStates(hwnd);
            return 0;
        }
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            if (g_dark) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetTextColor(hdc, RGB(234, 234, 234));
                SetBkColor(hdc, RGB(32, 32, 32));
                return reinterpret_cast<LRESULT>(g_bgBrush);
            }
            break;
        case WM_CTLCOLOREDIT:
            if (g_dark) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetTextColor(hdc, RGB(234, 234, 234));
                SetBkColor(hdc, RGB(44, 44, 44));
                return reinterpret_cast<LRESULT>(g_editBrush);
            }
            break;
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_CHK_AUTOCONFIG || id == ID_CHK_PROXY) {
                UpdateMainControlStates(hwnd);
            } else if (id == ID_BTN_ADVANCED) {
                OpenAdvancedDialog(hwnd);
            } else if (id == ID_OK) {
                g_state.autoDetect    = (SendDlgItemMessageW(hwnd, ID_CHK_AUTODETECT, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_state.useAutoConfig = (SendDlgItemMessageW(hwnd, ID_CHK_AUTOCONFIG, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_state.autoConfigUrl = Trim(GetEditText(GetDlgItem(hwnd, ID_EDT_AUTOCONFIG)));
                g_state.proxyEnabled  = (SendDlgItemMessageW(hwnd, ID_CHK_PROXY, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_state.bypassLocal   = (SendDlgItemMessageW(hwnd, ID_CHK_BYPASS_LOCAL, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_state.httpHost      = Trim(GetEditText(GetDlgItem(hwnd, ID_EDT_MAIN_HOST)));
                g_state.httpPort      = Trim(GetEditText(GetDlgItem(hwnd, ID_EDT_MAIN_PORT)));
                if (g_state.sameForAll) {
                    g_state.secHost = g_state.ftpHost = g_state.socksHost = g_state.httpHost;
                    g_state.secPort = g_state.ftpPort = g_state.socksPort = g_state.httpPort;
                }
                SaveProxyToRegistry(g_state);
                DestroyWindow(hwnd);
            } else if (id == ID_CANCEL) {
                DestroyWindow(hwnd);
            }
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    SetProcessDPIAware();
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    DetectAppPreferences();
    LoadProxyFromRegistry(g_state);

    g_font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_bgBrush = CreateSolidBrush(g_dark ? RGB(32, 32, 32) : GetSysColor(COLOR_BTNFACE));
    g_editBrush = CreateSolidBrush(g_dark ? RGB(44, 44, 44) : RGB(255, 255, 255));

    WNDCLASSEXW wcMain{sizeof(wcMain)};
    wcMain.lpfnWndProc = MainWndProc;
    wcMain.hInstance = hInst;
    wcMain.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcMain.hbrBackground = g_bgBrush;
    wcMain.lpszClassName = L"ToInetProxyLanDlg";
    RegisterClassExW(&wcMain);

    WNDCLASSEXW wcAdv{sizeof(wcAdv)};
    wcAdv.lpfnWndProc = AdvDlgProc;
    wcAdv.hInstance = hInst;
    wcAdv.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcAdv.hbrBackground = g_bgBrush;
    wcAdv.lpszClassName = L"ToInetProxyAdvDlg";
    RegisterClassExW(&wcAdv);

    int w = 456, h = 382;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    g_mainWnd = CreateWindowExW(0, L"ToInetProxyLanDlg",
                                g_langEn ? L"Local Area Network (LAN) Settings" : L"Настройка параметров локальной сети",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                sx, sy, w, h, nullptr, nullptr, hInst, nullptr);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessageW(GetActiveWindow(), &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    DeleteObject(g_font);
    DeleteObject(g_bgBrush);
    DeleteObject(g_editBrush);
    return 0;
}
