#include "utils.hpp"
#include "config.hpp"
#include "controller.hpp"
#include "ui.hpp"
#include <shellapi.h>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int) {
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\ToInetMAX_CPP_SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"ToInetMainDashboardClass", nullptr);
        if (existing) {
            ShowWindow(existing, SW_RESTORE);
            ShowWindow(existing, SW_SHOW);
            SetForegroundWindow(existing);
        }
        return 0;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    bool easyMode = false;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; i < argc; ++i) {
        if (_wcsicmp(argv[i], L"-easy") == 0 || _wcsicmp(argv[i], L"--easy") == 0) {
            easyMode = true;
            break;
        }
    }
    if (argv) LocalFree(argv);

    utils::InitLogging();
    auto& sc = controller::ServiceController::Instance();
    sc.Init(easyMode);

    if (!ui::InitTrayAndMainWindow(hInstance, easyMode)) {
        WSACleanup();
        if (hMutex) CloseHandle(hMutex);
        return 1;
    }

    if (sc.config.getBool("auto_connect_last_mode", false)) {
        sc.ToggleAll();
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    ui::CleanupTray();
    WSACleanup();
    if (hMutex) CloseHandle(hMutex);
    return (int)msg.wParam;
}
