#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")

#define IDR_PAYLOAD_ZIP 101

static bool FileExistsW(const std::wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY));
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR lpCmdLine, int) {
    HRSRC hRes = FindResourceW(hInst, MAKEINTRESOURCEW(IDR_PAYLOAD_ZIP), RT_RCDATA);
    if (!hRes) return 1;
    DWORD resSize = SizeofResource(hInst, hRes);
    HGLOBAL hMem = LoadResource(hInst, hRes);
    if (!hMem) return 1;
    const void* pData = LockResource(hMem);
    if (!pData || resSize == 0) return 1;

    wchar_t localApp[MAX_PATH] = { 0 };
    if (!SHGetSpecialFolderPathW(nullptr, localApp, CSIDL_LOCAL_APPDATA, TRUE)) return 1;

    std::wstring targetDir = std::wstring(localApp) + L"\\ToInet-CPP";
    CreateDirectoryW(targetDir.c_str(), nullptr);

    std::wstring markerFile = targetDir + L"\\.payload_size";
    std::wstring targetExe = targetDir + L"\\ToInet.exe";

    bool needExtract = !FileExistsW(targetExe);
    if (!needExtract && FileExistsW(markerFile)) {
        HANDLE hm = CreateFileW(markerFile.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (hm != INVALID_HANDLE_VALUE) {
            char buf[64] = { 0 };
            DWORD rd = 0;
            ReadFile(hm, buf, sizeof(buf) - 1, &rd, nullptr);
            CloseHandle(hm);
            if ((DWORD)strtoul(buf, nullptr, 10) != resSize) needExtract = true;
        }
    } else if (!FileExistsW(markerFile)) {
        needExtract = true;
    }

    if (needExtract) {
        wchar_t tempDir[MAX_PATH] = { 0 };
        GetTempPathW(MAX_PATH, tempDir);
        std::wstring zipPath = std::wstring(tempDir) + L"toinet_cpp_payload.zip";

        HANDLE hz = CreateFileW(zipPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hz == INVALID_HANDLE_VALUE) return 1;
        DWORD wr = 0;
        WriteFile(hz, pData, resSize, &wr, nullptr);
        CloseHandle(hz);

        std::wstring cmd = L"tar.exe -xf \"" + zipPath + L"\" -C \"" + targetDir + L"\"";
        STARTUPINFOW si = { sizeof(si) };
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi = {};
        if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 60000);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
        DeleteFileW(zipPath.c_str());

        HANDLE hm = CreateFileW(markerFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hm != INVALID_HANDLE_VALUE) {
            std::string s = std::to_string(resSize);
            DWORD w2 = 0;
            WriteFile(hm, s.data(), (DWORD)s.size(), &w2, nullptr);
            CloseHandle(hm);
        }
    }

    if (FileExistsW(targetExe)) {
        ShellExecuteW(nullptr, L"open", targetExe.c_str(), lpCmdLine, targetDir.c_str(), SW_SHOWNORMAL);
    }
    return 0;
}
