#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <vector>

namespace utils {

enum class Lang { RU, EN, FR };

std::wstring Utf8ToUtf16(const std::string& s);
std::string Utf16ToUtf8(const std::wstring& w);
std::string TrimA(const std::string& s);
std::string ToLowerA(std::string s);
std::vector<std::string> ShellSplit(const std::string& str);

std::wstring GetBaseDir();
std::wstring GetAppPath();
bool FileExistsW(const std::wstring& path);
bool DirExistsW(const std::wstring& path);
std::string ReadFileUtf8(const std::wstring& path);
bool WriteFileUtf8(const std::wstring& path, const std::string& content);
bool PrepareEncryptedSshPassword(const std::wstring& baseDir, const std::string& utf8Pass, std::wstring& outEncHex, std::wstring& outKeyFile);

void InitLogging();
void Log(const std::string& msg);
void CleanLogs(int maxSizeMb = 2, int keepLastKb = 200);
void CleanDataDirectory();

void SetLanguage(const std::string& langCode);
Lang GetLanguage();
std::wstring T(const wchar_t* ru, const wchar_t* en, const wchar_t* fr = nullptr);

bool CheckPortOpen(const std::string& ip, int port, int timeoutMs = 150);
DWORD FindPidByExeName(const std::wstring& exeNameLower);
bool IsProcessAlive(HANDLE hProc);
bool StartProcess(const std::wstring& exe, const std::vector<std::wstring>& args, const std::wstring& cwd, bool hidden, PROCESS_INFORMATION& outPi, const std::string& logPrefix = "");
void StopProcess(PROCESS_INFORMATION& pi, DWORD waitMs = 1500);
void KillProcessesByName(const std::wstring& exeNameLower);
bool RunHiddenWait(const std::wstring& cmdLine, DWORD timeoutMs = 10000);

bool IsAdmin();
void RelaunchAsAdmin();
void SetDns(const std::string& preset); // "comms", "google", "cloudflare", "auto"
void EnableSystemProxy(int port);
void DisableSystemProxy();
bool SetAutorun(bool enable);
bool IsAutorunEnabled();
void CreateDesktopShortcut();
bool CreateEasyDesktopShortcut();
void OpenProjectFolder();
void OpenBrowserProperties();
void CopyToClipboard(const std::wstring& text);

} // namespace utils
