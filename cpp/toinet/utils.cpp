#include "utils.hpp"
#include <tlhelp32.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wininet.h>
#include <objbase.h>
#include <shobjidl.h>
#include <wincrypt.h>
#include <fstream>
#include <sstream>
#include <mutex>
#include <thread>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

namespace utils {

static std::mutex g_logMtx;
static std::wstring g_logFile;
static int g_logWriteCount = 0;
static Lang g_lang = Lang::RU;

std::wstring Utf8ToUtf16(const std::string& s) {
    if (s.empty()) return L"";
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    if (sz <= 0) return L"";
    std::wstring out(sz, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], sz);
    return out;
}

std::string Utf16ToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int sz = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (sz <= 0) return "";
    std::string out(sz, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &out[0], sz, nullptr, nullptr);
    return out;
}

std::string TrimA(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (unsigned char)s[a] <= ' ') ++a;
    size_t b = s.size();
    while (b > a && (unsigned char)s[b - 1] <= ' ') --b;
    return s.substr(a, b - a);
}

std::string ToLowerA(std::string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

std::vector<std::string> ShellSplit(const std::string& str) {
    std::vector<std::string> tokens;
    char qChar = ' ';
    bool esc = false, quot = false;
    int lastClose = -999999;
    std::string cur;
    for (int i = 0; i < (int)str.size(); ++i) {
        char c = str[i];
        if (esc) { cur.push_back(c); esc = false; }
        else if (c == '\\' && quot) {
            if (i + 1 < (int)str.size() && str[i + 1] == qChar) esc = true;
            else cur.push_back(c);
        } else if (quot && c == qChar) { quot = false; lastClose = i; }
        else if (!quot && (c == '\'' || c == '"')) { quot = true; qChar = c; }
        else if (!quot && isspace((unsigned char)c)) {
            if (!cur.empty() || lastClose == i - 1) { tokens.push_back(cur); cur.clear(); }
        } else cur.push_back(c);
    }
    if (!cur.empty() || lastClose == (int)str.size() - 1) tokens.push_back(cur);
    return tokens;
}

bool FileExistsW(const std::wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY));
}

bool DirExistsW(const std::wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    return (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY));
}

std::wstring GetAppPath() {
    wchar_t buf[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return buf;
}

std::wstring GetBaseDir() {
    static std::wstring cached;
    if (!cached.empty()) return cached;

    wchar_t envBuf[MAX_PATH] = { 0 };
    if (GetEnvironmentVariableW(L"TOINET_BASE_DIR", envBuf, MAX_PATH) > 0) {
        cached = envBuf;
        return cached;
    }

    std::wstring exe = GetAppPath();
    size_t pos = exe.find_last_of(L"\\/");
    std::wstring dir = (pos != std::wstring::npos) ? exe.substr(0, pos) : L".";

    size_t lastSep = dir.find_last_of(L"\\/");
    std::wstring folder = (lastSep != std::wstring::npos) ? dir.substr(lastSep + 1) : dir;
    std::wstring fl = folder;
    for (wchar_t& c : fl) c = (wchar_t)towlower(c);
    if (fl == L"bin" || fl == L"cpp") {
        std::wstring parent = dir.substr(0, lastSep);
        if (DirExistsW(parent + L"\\data") || FileExistsW(parent + L"\\config.json")) {
            dir = parent;
        }
    }
    cached = dir;
    return cached;
}

std::string ReadFileUtf8(const std::wstring& path) {
    std::ifstream ifs(path.c_str(), std::ios::binary);
    if (!ifs.is_open()) return "";
    std::ostringstream ss;
    ss << ifs.rdbuf();
    return ss.str();
}

bool WriteFileUtf8(const std::wstring& path, const std::string& content) {
    std::ofstream ofs(path.c_str(), std::ios::binary);
    if (!ofs.is_open()) return false;
    ofs.write(content.data(), content.size());
    return ofs.good();
}

bool PrepareEncryptedSshPassword(const std::wstring& baseDir, const std::string& utf8Pass, std::wstring& outEncHex, std::wstring& outKeyFile) {
    outEncHex.clear();
    outKeyFile.clear();
    if (utf8Pass.empty()) return false;

    uint8_t keyBytes[32] = {};
    uint8_t idBytes[6] = {};
    HCRYPTPROV hProv = 0;
    if (!CryptAcquireContextW(&hProv, nullptr, nullptr, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        return false;
    }
    BOOL ok1 = CryptGenRandom(hProv, sizeof(keyBytes), keyBytes);
    BOOL ok2 = CryptGenRandom(hProv, sizeof(idBytes), idBytes);
    CryptReleaseContext(hProv, 0);
    if (!ok1 || !ok2) return false;

    static const char kHex[] = "0123456789abcdef";
    auto toHexA = [&](const uint8_t* data, size_t len) -> std::string {
        std::string s;
        s.reserve(len * 2);
        for (size_t i = 0; i < len; ++i) {
            s.push_back(kHex[(data[i] >> 4) & 0xF]);
            s.push_back(kHex[data[i] & 0xF]);
        }
        return s;
    };

    std::wstring dataDir = baseDir + L"\\data";
    std::wstring tempDir = dataDir + L"\\temp";
    CreateDirectoryW(dataDir.c_str(), nullptr);
    CreateDirectoryW(tempDir.c_str(), nullptr);

    std::string idHex = toHexA(idBytes, sizeof(idBytes));
    std::wstring keyPath = tempDir + L"\\.sk_" + Utf8ToUtf16(idHex) + L".key";
    std::string keyHex = toHexA(keyBytes, sizeof(keyBytes));
    if (!WriteFileUtf8(keyPath, keyHex)) {
        return false;
    }

    std::vector<uint8_t> encBytes(utf8Pass.size());
    for (size_t i = 0; i < utf8Pass.size(); ++i) {
        encBytes[i] = static_cast<uint8_t>(utf8Pass[i]) ^ keyBytes[i % sizeof(keyBytes)];
    }

    outEncHex = Utf8ToUtf16(toHexA(encBytes.data(), encBytes.size()));
    outKeyFile = keyPath;
    return true;
}

void InitLogging() {
    std::wstring logsDir = GetBaseDir() + L"\\logs";
    CreateDirectoryW(logsDir.c_str(), nullptr);
    g_logFile = logsDir + L"\\app.log";
    // Only logs for current launch
    WriteFileUtf8(g_logFile, "");
    Log("[LOG] Система логирования инициализирована (C++).");
}

void Log(const std::string& msg) {
    std::lock_guard<std::mutex> lk(g_logMtx);
    if (g_logFile.empty()) {
        std::wstring logsDir = GetBaseDir() + L"\\logs";
        CreateDirectoryW(logsDir.c_str(), nullptr);
        g_logFile = logsDir + L"\\app.log";
    }
    std::ofstream ofs(g_logFile.c_str(), std::ios::app | std::ios::binary);
    if (ofs.is_open()) {
        ofs << msg << "\n";
    }
    if (++g_logWriteCount >= 500) {
        g_logWriteCount = 0;
        CleanLogs();
    }
}

void CleanLogs(int maxSizeMb, int keepLastKb) {
    if (g_logFile.empty() || !FileExistsW(g_logFile)) return;
    HANDLE h = CreateFileW(g_logFile.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER sz;
    GetFileSizeEx(h, &sz);
    CloseHandle(h);
    LONGLONG maxB = (LONGLONG)maxSizeMb * 1024 * 1024;
    LONGLONG keepB = (LONGLONG)keepLastKb * 1024;
    if (sz.QuadPart > maxB) {
        std::string all = ReadFileUtf8(g_logFile);
        if ((LONGLONG)all.size() > keepB) {
            std::string tail = all.substr(all.size() - (size_t)keepB);
            size_t nl = tail.find('\n');
            if (nl != std::string::npos) tail = tail.substr(nl + 1);
            WriteFileUtf8(g_logFile, "--- [LOG AUTO-CLEANED] ---\n" + tail);
        }
    }
}

void CleanDataDirectory() {
    CleanLogs();
    std::wstring dataDir = GetBaseDir() + L"\\data";
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW((dataDir + L"\\*").c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L".." || name == L"config.json" || name == L"geoip" || name == L"geoip6") continue;
        std::wstring full = dataDir + L"\\" + name;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            SHFILEOPSTRUCTW op = {};
            std::wstring from = full + L'\0';
            op.wFunc = FO_DELETE;
            op.pFrom = from.c_str();
            op.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
            SHFileOperationW(&op);
        } else {
            DeleteFileW(full.c_str());
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);
    Log("[LOG] Директория data очищена.");
}

void SetLanguage(const std::string& langCode) {
    std::string l = ToLowerA(langCode);
    if (l == "en") g_lang = Lang::EN;
    else if (l == "fr") g_lang = Lang::FR;
    else if (l == "ru") g_lang = Lang::RU;
    else {
        LANGID lid = GetUserDefaultUILanguage();
        WORD prim = PRIMARYLANGID(lid);
        if (prim == LANG_RUSSIAN) g_lang = Lang::RU;
        else if (prim == LANG_FRENCH) g_lang = Lang::FR;
        else g_lang = Lang::EN;
    }
}

Lang GetLanguage() { return g_lang; }

std::wstring T(const wchar_t* ru, const wchar_t* en, const wchar_t* fr) {
    if (g_lang == Lang::FR && fr && fr[0]) return fr;
    if (g_lang == Lang::EN && en && en[0]) return en;
    return ru ? ru : L"";
}

bool CheckPortOpen(const std::string& ip, int port, int timeoutMs) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;
    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    connect(s, (sockaddr*)&addr, sizeof(addr));
    fd_set ws; FD_ZERO(&ws); FD_SET(s, &ws);
    timeval tv = { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
    int r = select(0, nullptr, &ws, nullptr, &tv);
    bool ok = false;
    if (r > 0) {
        int err = 0; int len = sizeof(err);
        getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&err, &len);
        ok = (err == 0);
    }
    closesocket(s);
    return ok;
}

DWORD FindPidByExeName(const std::wstring& exeNameLower) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe = { sizeof(pe) };
    DWORD found = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            std::wstring n = pe.szExeFile;
            for (wchar_t& c : n) c = (wchar_t)towlower(c);
            if (n == exeNameLower) { found = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

bool IsProcessAlive(HANDLE hProc) {
    if (!hProc) return false;
    return WaitForSingleObject(hProc, 0) == WAIT_TIMEOUT;
}

static std::wstring QuoteArg(const std::wstring& a) {
    if (a.empty()) return L"\"\"";
    bool q = false;
    for (wchar_t c : a) if (c == L' ' || c == L'\t' || c == L'"') { q = true; break; }
    if (!q) return a;
    std::wstring o = L"\"";
    for (wchar_t c : a) { if (c == L'"') o += L"\\\""; else o += c; }
    o += L"\"";
    return o;
}

bool StartProcess(const std::wstring& exe, const std::vector<std::wstring>& args, const std::wstring& cwd, bool hidden, PROCESS_INFORMATION& outPi, const std::string& logPrefix) {
    ZeroMemory(&outPi, sizeof(outPi));
    std::wstring cmd = QuoteArg(exe);
    for (const auto& a : args) cmd += L" " + QuoteArg(a);

    STARTUPINFOW si = { sizeof(si) };
    DWORD flags = 0;
    HANDLE hRead = nullptr, hWrite = nullptr;

    if (hidden) {
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        flags = CREATE_NO_WINDOW;
    }

    if (!logPrefix.empty()) {
        SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
        CreatePipe(&hRead, &hWrite, &sa, 0);
        SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdOutput = hWrite;
        si.hStdError = hWrite;
    }

    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(L'\0');

    BOOL ok = CreateProcessW(
        nullptr, cmdBuf.data(), nullptr, nullptr, !logPrefix.empty(),
        flags, nullptr, cwd.empty() ? nullptr : cwd.c_str(), &si, &outPi
    );

    if (hWrite) CloseHandle(hWrite);
    if (!ok) {
        if (hRead) CloseHandle(hRead);
        return false;
    }

    if (hRead && !logPrefix.empty()) {
        std::thread([hRead, logPrefix]() {
            char buf[2048];
            std::string partial;
            DWORD read = 0;
            while (ReadFile(hRead, buf, sizeof(buf), &read, nullptr) && read > 0) {
                partial.append(buf, read);
                size_t pos = 0, nl;
                while ((nl = partial.find('\n', pos)) != std::string::npos) {
                    std::string line = TrimA(partial.substr(pos, nl - pos));
                    if (!line.empty()) Log(logPrefix + " " + line);
                    pos = nl + 1;
                }
                partial = partial.substr(pos);
            }
            CloseHandle(hRead);
        }).detach();
    }
    return true;
}

void StopProcess(PROCESS_INFORMATION& pi, DWORD waitMs) {
    if (pi.hProcess) {
        TerminateProcess(pi.hProcess, 0);
        WaitForSingleObject(pi.hProcess, waitMs);
        CloseHandle(pi.hProcess);
        pi.hProcess = nullptr;
    }
    if (pi.hThread) {
        CloseHandle(pi.hThread);
        pi.hThread = nullptr;
    }
    pi.dwProcessId = 0;
}

void KillProcessesByName(const std::wstring& exeNameLower) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    PROCESSENTRY32W pe = { sizeof(pe) };
    if (Process32FirstW(snap, &pe)) {
        do {
            std::wstring n = pe.szExeFile;
            for (wchar_t& c : n) c = (wchar_t)towlower(c);
            if (n == exeNameLower) {
                HANDLE hp = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                if (hp) { TerminateProcess(hp, 0); CloseHandle(hp); }
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
}

bool RunHiddenWait(const std::wstring& cmdLine, DWORD timeoutMs) {
    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::vector<wchar_t> buf(cmdLine.begin(), cmdLine.end());
    buf.push_back(L'\0');
    if (!CreateProcessW(nullptr, buf.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        return false;
    }
    WaitForSingleObject(pi.hProcess, timeoutMs);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return code == 0;
}

bool IsAdmin() {
    BOOL admin = FALSE;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    PSID adminGroup = nullptr;
    if (AllocateAndInitializeSid(&ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &admin);
        FreeSid(adminGroup);
    }
    return admin != FALSE;
}

void RelaunchAsAdmin() {
    std::wstring exe = GetAppPath();
    ShellExecuteW(nullptr, L"runas", exe.c_str(), nullptr, GetBaseDir().c_str(), SW_SHOWNORMAL);
}

void SetDns(const std::string& preset) {
    std::string p1, p2;
    if (preset == "comms") { p1 = "83.220.169.155"; p2 = "212.109.195.93"; }
    else if (preset == "google") { p1 = "8.8.8.8"; p2 = "8.8.4.4"; }
    else if (preset == "cloudflare") { p1 = "1.1.1.1"; p2 = "1.0.0.1"; }

    const wchar_t* ifaces[] = { L"Ethernet", L"Wi-Fi", L"Беспроводная сеть", L"Подключение по локальной сети" };
    for (const wchar_t* iface : ifaces) {
        if (preset == "auto" || preset == "reset") {
            RunHiddenWait(std::wstring(L"netsh interface ip set dns name=\"") + iface + L"\" dhcp", 3000);
        } else if (!p1.empty()) {
            RunHiddenWait(std::wstring(L"netsh interface ip set dns name=\"") + iface + L"\" static " + Utf8ToUtf16(p1), 3000);
            RunHiddenWait(std::wstring(L"netsh interface ip add dns name=\"") + iface + L"\" " + Utf8ToUtf16(p2) + L" index=2", 3000);
        }
    }
    Log("[DNS] Применён пресет DNS: " + preset);
}

void EnableSystemProxy(int port) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings", 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        DWORD en = 1;
        RegSetValueExW(hKey, L"ProxyEnable", 0, REG_DWORD, (const BYTE*)&en, sizeof(en));
        std::wstring srv = L"127.0.0.1:" + std::to_wstring(port);
        RegSetValueExW(hKey, L"ProxyServer", 0, REG_SZ, (const BYTE*)srv.c_str(), (DWORD)((srv.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
    InternetSetOptionW(nullptr, INTERNET_OPTION_SETTINGS_CHANGED, nullptr, 0);
    InternetSetOptionW(nullptr, INTERNET_OPTION_REFRESH, nullptr, 0);
}

void DisableSystemProxy() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings", 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        DWORD en = 0;
        RegSetValueExW(hKey, L"ProxyEnable", 0, REG_DWORD, (const BYTE*)&en, sizeof(en));
        RegCloseKey(hKey);
    }
    InternetSetOptionW(nullptr, INTERNET_OPTION_SETTINGS_CHANGED, nullptr, 0);
    InternetSetOptionW(nullptr, INTERNET_OPTION_REFRESH, nullptr, 0);
}

bool SetAutorun(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS)
        return false;
    bool ok = false;
    if (enable) {
        std::wstring val = L"\"" + GetAppPath() + L"\"";
        ok = RegSetValueExW(hKey, L"ToInet", 0, REG_SZ, (const BYTE*)val.c_str(), (DWORD)((val.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    } else {
        LSTATUS st = RegDeleteValueW(hKey, L"ToInet");
        ok = (st == ERROR_SUCCESS || st == ERROR_FILE_NOT_FOUND);
    }
    RegCloseKey(hKey);
    return ok;
}

bool IsAutorunEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;
    DWORD type = 0, cb = 0;
    bool exists = (RegQueryValueExW(hKey, L"ToInet", nullptr, &type, nullptr, &cb) == ERROR_SUCCESS);
    RegCloseKey(hKey);
    return exists;
}

void CreateDesktopShortcut() {
    CoInitialize(nullptr);
    wchar_t desktop[MAX_PATH] = { 0 };
    if (SHGetSpecialFolderPathW(nullptr, desktop, CSIDL_DESKTOPDIRECTORY, FALSE)) {
        IShellLinkW* psl = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl))) {
            psl->SetPath(GetAppPath().c_str());
            psl->SetWorkingDirectory(GetBaseDir().c_str());
            std::wstring ico = GetBaseDir() + L"\\icon.ico";
            if (FileExistsW(ico)) psl->SetIconLocation(ico.c_str(), 0);
            IPersistFile* ppf = nullptr;
            if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf))) {
                std::wstring lnk = std::wstring(desktop) + L"\\ToInet.lnk";
                ppf->Save(lnk.c_str(), TRUE);
                ppf->Release();
            }
            psl->Release();
        }
    }
    CoUninitialize();
}

bool CreateEasyDesktopShortcut() {
    bool ok = false;
    CoInitialize(nullptr);
    wchar_t desktop[MAX_PATH] = { 0 };
    if (SHGetSpecialFolderPathW(nullptr, desktop, CSIDL_DESKTOPDIRECTORY, FALSE)) {
        IShellLinkW* psl = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl))) {
            psl->SetPath(GetAppPath().c_str());
            psl->SetArguments(L"-easy");
            psl->SetWorkingDirectory(GetBaseDir().c_str());
            std::wstring ico = GetBaseDir() + L"\\icon.ico";
            if (FileExistsW(ico)) psl->SetIconLocation(ico.c_str(), 0);
            IPersistFile* ppf = nullptr;
            if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf))) {
                std::wstring lnk = std::wstring(desktop) + L"\\ToInet (Easy).lnk";
                if (SUCCEEDED(ppf->Save(lnk.c_str(), TRUE))) ok = true;
                ppf->Release();
            }
            psl->Release();
        }
    }
    CoUninitialize();
    return ok;
}

void OpenProjectFolder() {
    ShellExecuteW(nullptr, L"open", GetBaseDir().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void OpenBrowserProperties() {
    std::wstring exe = GetBaseDir() + L"\\bin\\proxy_settings.exe";
    if (FileExistsW(exe)) {
        ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, GetBaseDir().c_str(), SW_SHOWNORMAL);
    } else {
        ShellExecuteW(nullptr, L"open", L"rundll32.exe", L"shell32.dll,Control_RunDLL inetcpl.cpl,,4", nullptr, SW_SHOWNORMAL);
    }
}

void CopyToClipboard(const std::wstring& text) {
    if (!OpenClipboard(nullptr)) return;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hMem) {
        void* p = GlobalLock(hMem);
        memcpy(p, text.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    }
    CloseClipboard();
}

} // namespace utils
