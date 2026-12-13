#include "managers.hpp"
#include "config.hpp"
#include <shellapi.h>
#include <wininet.h>
#include <sstream>
#include <algorithm>

namespace managers {

static std::wstring ReplaceBackslashes(std::wstring s) {
    for (wchar_t& c : s) if (c == L'\\') c = L'/';
    return s;
}

// ============================================================================
// Pip Proxy Helper
// ============================================================================
static std::wstring GetPipIniPath() {
    wchar_t appData[MAX_PATH] = { 0 };
    GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring dir = std::wstring(appData) + L"\\pip";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\pip.ini";
}

void SetPipProxy(const std::string& proxyUrl) {
    std::wstring ini = GetPipIniPath();
    std::string content = "[global]\nproxy = " + proxyUrl + "\n";
    utils::WriteFileUtf8(ini, content);
    utils::Log("[ByeDPI] Прокси " + proxyUrl + " сохранен в pip.ini");
}

void ClearPipProxy() {
    std::wstring ini = GetPipIniPath();
    if (utils::FileExistsW(ini)) {
        DeleteFileW(ini.c_str());
        utils::Log("[ByeDPI] Удален прокси из pip.ini");
    }
}

// ============================================================================
// ByeDPIManager
// ============================================================================
ByeDPIManager::ByeDPIManager(int defaultPort, const std::string& configKey)
    : defaultPort_(defaultPort), configKey_(configKey) {}

void ByeDPIManager::UpdateConfig(const json::Value& cfg) { config_ = cfg; }

bool ByeDPIManager::IsRunning() {
    if (running_ && utils::IsProcessAlive(pi_.hProcess)) return true;
    running_ = false;
    if (utils::CheckPortOpen("127.0.0.1", defaultPort_, 30)) {
        return utils::FindPidByExeName(L"zdpi.exe") != 0 || utils::FindPidByExeName(L"ciadpi.exe") != 0;
    }
    return false;
}

std::vector<std::wstring> ByeDPIManager::GetParams() {
    bool useCustom = config_.getBool("use_custom_settings", true);
    std::string pStr = useCustom ? config_.getString(configKey_, "") : "";
    if (pStr.empty() && defaultPort_ == 1780) {
        pStr = "-p 1780 -o1 -o25+s -T3 -At -d1+s -O1 -s29+s -t 5 -An -Ku -a5 -s443+s -d80+s -s80+s -d53+s -s53+s -d443+s --fake -1 --fake-sni max.ru";
    }
    auto toks = utils::ShellSplit(pStr);
    bool hasPort = false;
    for (const auto& t : toks) {
        if (t == "-p" || t == "--port" || (t.size() > 2 && t.rfind("-p", 0) == 0 && isdigit((unsigned char)t[2]))) {
            hasPort = true;
            break;
        }
    }
    std::vector<std::wstring> out;
    if (!hasPort) {
        out.push_back(L"-p");
        out.push_back(std::to_wstring(defaultPort_));
    }
    for (const auto& t : toks) out.push_back(utils::Utf8ToUtf16(t));
    return out;
}

bool ByeDPIManager::Start() {
    if (IsRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring exe = base + L"\\byedpi\\zdpi.exe";
    if (!utils::FileExistsW(exe)) exe = base + L"\\byedpi\\ciadpi.exe";
    if (!utils::FileExistsW(exe)) {
        utils::Log("[ByeDPI] Ошибка: zdpi.exe не найден");
        return false;
    }
    auto args = GetParams();
    if (utils::StartProcess(exe, args, base + L"\\byedpi", true, pi_, "[ByeDPI " + std::to_string(defaultPort_) + "]")) {
        running_ = true;
        utils::Log("[ByeDPI " + std::to_string(defaultPort_) + "] Запущен");
        if (defaultPort_ == 1781) SetPipProxy("http://127.0.0.1:1781");
        return true;
    }
    return false;
}

void ByeDPIManager::Stop() {
    utils::StopProcess(pi_);
    running_ = false;
    if (defaultPort_ == 1780) {
        utils::KillProcessesByName(L"zdpi.exe");
        utils::KillProcessesByName(L"ciadpi.exe");
    } else if (defaultPort_ == 1781) {
        ClearPipProxy();
    }
    utils::Log("[ByeDPI " + std::to_string(defaultPort_) + "] Остановлен");
}

void ByeDPIManager::Restart() { Stop(); Sleep(500); Start(); }

void ByeDPIManager::OpenSettings() {
    std::wstring tester = utils::GetBaseDir() + L"\\bin\\byedpi_tester.exe";
    if (utils::FileExistsW(tester)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(tester, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

// ============================================================================
// TorManager
// ============================================================================
void TorManager::UpdateConfig(const json::Value& cfg) {
    config_ = cfg;
    socksPort_ = cfg.getInt("tor_socks_port", 9853);
    httpPort_ = cfg.getInt("tor_http_port", 8853);
    controlPort_ = cfg.getInt("tor_control_port", 9851);
}

bool TorManager::IsRunning() {
    if (running_ && utils::IsProcessAlive(pi_.hProcess)) return true;
    running_ = false;
    if (utils::CheckPortOpen("127.0.0.1", socksPort_, 30)) {
        return utils::FindPidByExeName(L"tor.exe") != 0;
    }
    return false;
}

bool TorManager::GenerateTorrc() {
    std::wstring base = utils::GetBaseDir();
    std::wstring dataDir = base + L"\\data";
    std::wstring torDataDir = dataDir + L"\\tor";
    CreateDirectoryW(dataDir.c_str(), nullptr);
    CreateDirectoryW(torDataDir.c_str(), nullptr);

    std::wstring torrcPath = dataDir + L"\\torrc";
    std::string mode = config_.getString("recreate_torrc", "none");
    if (mode == "none" && utils::FileExistsW(torrcPath)) {
        std::string existing = utils::ReadFileUtf8(torrcPath);
        std::string curBase = utils::Utf16ToUtf8(ReplaceBackslashes(base));
        if (existing.find(curBase) != std::string::npos) {
            return true;
        }
        utils::Log("[TOR Manager] Обнаружены устаревшие пути в torrc, пересоздаём для " + curBase);
    }

    std::wstring bridgesPath = dataDir + L"\\bridges.txt";
    std::vector<std::string> bridges;
    if (utils::FileExistsW(bridgesPath)) {
        std::istringstream iss(utils::ReadFileUtf8(bridgesPath));
        std::string line;
        while (std::getline(iss, line)) {
            line = utils::TrimA(line);
            if (!line.empty() && line[0] != '#') bridges.push_back(line);
        }
    }

    std::wstring geoip = dataDir + L"\\geoip";
    std::wstring geoip6 = dataDir + L"\\geoip6";
    std::wstring lyrebird = base + L"\\tor\\pluggable_transports\\lyrebird.exe";
    std::string bindAddr = config_.getBool("tor_share_lan", false) ? "0.0.0.0" : "127.0.0.1";

    std::ostringstream ss;
    ss << "DataDirectory \"" << utils::Utf16ToUtf8(ReplaceBackslashes(torDataDir)) << "\"\n";
    if (utils::FileExistsW(geoip)) ss << "GeoIPFile \"" << utils::Utf16ToUtf8(ReplaceBackslashes(geoip)) << "\"\n";
    if (utils::FileExistsW(geoip6)) ss << "GeoIPv6File \"" << utils::Utf16ToUtf8(ReplaceBackslashes(geoip6)) << "\"\n";
    ss << "SocksPort " << bindAddr << ":" << socksPort_ << "\n";
    ss << "HTTPTunnelPort " << bindAddr << ":" << httpPort_ << "\n";
    ss << "ControlPort 127.0.0.1:" << controlPort_ << "\n";
    ss << "HashedControlPassword 16:FDD492298759EE7D608D25F04A895488921206AD3109F87E7CC80F09D1\n";
    if (!bridges.empty()) {
        ss << "UseBridges 1\n";
        for (const auto& b : bridges) ss << "Bridge " << b << "\n";
        if (utils::FileExistsW(lyrebird)) {
            ss << "ClientTransportPlugin meek_lite,obfs2,obfs3,obfs4,scramblesuit,webtunnel exec "
               << utils::Utf16ToUtf8(ReplaceBackslashes(lyrebird)) << "\n";
        }
    }
    ss << "AvoidDiskWrites 1\nHardwareAccel 1\nClientOnly 1\nAutomapHostsOnResolve 1\nSafeLogging 1\n";
    return utils::WriteFileUtf8(torrcPath, ss.str());
}

bool TorManager::Start() {
    if (IsRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring torExe = base + L"\\tor\\tor.exe";
    if (!utils::FileExistsW(torExe)) {
        utils::Log("[TOR Manager] Ошибка: tor.exe не найден");
        return false;
    }
    GenerateTorrc();
    std::wstring torrc = base + L"\\data\\torrc";
    bool showWin = config_.getBool("tor_show_window", false);
    if (utils::StartProcess(torExe, { L"-f", torrc }, base + L"\\tor", !showWin, pi_, showWin ? "" : "[TOR Manager]")) {
        running_ = true;
        utils::Log("[TOR Manager] Tor процесс запущен");
        return true;
    }
    return false;
}

void TorManager::Stop() {
    utils::StopProcess(pi_);
    running_ = false;
    utils::KillProcessesByName(L"tor.exe");
    utils::KillProcessesByName(L"lyrebird.exe");
    utils::Log("[TOR Manager] TOR процесс остановлен");
}

void TorManager::Restart() { Stop(); Sleep(800); Start(); }

bool TorManager::NewCircuit() {
    if (!IsRunning()) return false;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;
    DWORD tv = 2500;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv, sizeof(tv));
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)controlPort_);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    bool ok = false;
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) == 0) {
        const char* auth = "AUTHENTICATE \"toinet\"\r\n";
        send(s, auth, (int)strlen(auth), 0);
        char buf[512] = {};
        int n = recv(s, buf, sizeof(buf) - 1, 0);
        if (n > 0 && strncmp(buf, "250", 3) == 0) {
            const char* sig = "SIGNAL NEWNYM\r\n";
            send(s, sig, (int)strlen(sig), 0);
            memset(buf, 0, sizeof(buf));
            n = recv(s, buf, sizeof(buf) - 1, 0);
            if (n > 0 && strncmp(buf, "250", 3) == 0) {
                ok = true;
                utils::Log("[Tor] Запрошена новая цепь (NEWNYM)");
            }
        }
        const char* quit = "QUIT\r\n";
        send(s, quit, (int)strlen(quit), 0);
    }
    closesocket(s);
    if (!ok) {
        Restart();
        ok = true;
    }
    return ok;
}

void TorManager::OpenEditBridges() {
    std::wstring exe = utils::GetBaseDir() + L"\\bin\\edit_bridges.exe";
    if (utils::FileExistsW(exe)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(exe, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

// ============================================================================
// OperaManager
// ============================================================================
void OperaManager::UpdateConfig(const json::Value& cfg) { config_ = cfg; }

bool OperaManager::IsRunning() {
    if (running_ && utils::IsProcessAlive(pi_.hProcess)) return true;
    running_ = false;
    return utils::FindPidByExeName(L"opera-proxy.windows-amd64.exe") != 0;
}

bool OperaManager::Start() {
    if (IsRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring exe = base + L"\\bin\\opera-proxy.windows-amd64.exe";
    if (!utils::FileExistsW(exe)) {
        utils::Log("[OperaProxy] opera-proxy.windows-amd64.exe не найден");
        return false;
    }
    std::string pStr = config_.getString("opera_params", "-bind-address 127.0.0.1:1785 -verbosity 10 -server-selection random");
    std::vector<std::wstring> args;
    for (const auto& t : utils::ShellSplit(pStr)) args.push_back(utils::Utf8ToUtf16(t));

    if (utils::StartProcess(exe, args, base + L"\\bin", true, pi_, "[OperaProxy]")) {
        running_ = true;
        utils::Log("[OperaProxy] Запущен");
        return true;
    }
    return false;
}

void OperaManager::Stop() {
    utils::StopProcess(pi_);
    running_ = false;
    utils::KillProcessesByName(L"opera-proxy.windows-amd64.exe");
    utils::Log("[OperaProxy] Остановлен");
}

void OperaManager::Restart() { Stop(); Sleep(500); Start(); }

void OperaManager::OpenSettings() {
    std::wstring exe = utils::GetBaseDir() + L"\\bin\\opera_settings.exe";
    if (utils::FileExistsW(exe)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(exe, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

// ============================================================================
// SshManager
// ============================================================================
void SshManager::UpdateConfig(const json::Value& cfg) { config_ = cfg; }

bool SshManager::IsRunning() {
    if (running_ && utils::IsProcessAlive(pi_.hProcess)) return true;
    running_ = false;
    return utils::FindPidByExeName(L"ssh_tunnel.exe") != 0;
}

bool SshManager::Start(bool silentIfNotConfigured) {
    config_ = config::LoadConfig();
    if (IsRunning()) return true;

    std::string host = utils::TrimA(config_.getString("ssh_host", ""));
    std::string user = utils::TrimA(config_.getString("ssh_user", ""));
    if (host.empty() || user.empty()) {
        if (!silentIfNotConfigured) {
            utils::Log("[SSHTunnel] SSH сервер или логин не настроены.");
            OpenSettings();
        }
        return false;
    }

    std::wstring base = utils::GetBaseDir();
    std::wstring exe = base + L"\\bin\\ssh_tunnel.exe";
    if (!utils::FileExistsW(exe)) return false;

    int port = config_.getInt("ssh_port", 22);
    std::string pass = config_.getString("ssh_pass", "");
    int socksPort = config_.getInt("ssh_socks_port", 1770);
    std::string bindAddr = config_.getBool("ssh_share_lan", false) ? "0.0.0.0" : "127.0.0.1";
    bool autoRec = config_.getBool("ssh_auto_reconnect", true);
    int recInt = config_.getInt("ssh_reconnect_interval", 5);

    std::vector<std::wstring> args = {
        L"--host", utils::Utf8ToUtf16(host),
        L"--port", std::to_wstring(port),
        L"--user", utils::Utf8ToUtf16(user),
        L"--bind", utils::Utf8ToUtf16(bindAddr),
        L"--socks-port", std::to_wstring(socksPort),
        L"--interval", std::to_wstring(recInt)
    };
    if (!autoRec) args.push_back(L"--no-reconnect");

    std::wstring keyFile;
    if (!pass.empty()) {
        std::wstring encHex;
        if (!utils::PrepareEncryptedSshPassword(base, pass, encHex, keyFile)) {
            utils::Log("[SSHTunnel] Ошибка шифрования пароля SSH.");
            return false;
        }
        args.push_back(L"--enc-pass");
        args.push_back(encHex);
        args.push_back(L"--key-file");
        args.push_back(keyFile);
    }

    if (utils::StartProcess(exe, args, base + L"\\bin", true, pi_, "[SSHTunnel]")) {
        running_ = true;
        utils::Log("[SSHTunnel] Запущен на порту " + std::to_string(socksPort));
        return true;
    }
    if (!keyFile.empty()) DeleteFileW(keyFile.c_str());
    return false;
}

void SshManager::Stop() {
    utils::StopProcess(pi_);
    running_ = false;
    utils::KillProcessesByName(L"ssh_tunnel.exe");
    utils::Log("[SSHTunnel] Остановлен");
}

void SshManager::Restart() { Stop(); Sleep(500); Start(true); }

void SshManager::OpenSettings() {
    std::wstring exe = utils::GetBaseDir() + L"\\bin\\ssh_settings.exe";
    if (utils::FileExistsW(exe)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(exe, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

// ============================================================================
// TgwsManager
// ============================================================================
void TgwsManager::UpdateConfig(const json::Value& cfg) { config_ = cfg; }

bool TgwsManager::IsRunning() {
    if (running_ && utils::IsProcessAlive(piTgws_.hProcess)) return true;
    int port = config_.getInt("tgws_port", 1480);
    return utils::CheckPortOpen("127.0.0.1", port, 30);
}

bool TgwsManager::Start() {
    if (IsRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring tgwsExe = base + L"\\bin\\tgws.exe";
    if (!utils::FileExistsW(tgwsExe)) {
        utils::Log("[TGWS] Ошибка: tgws.exe не найден");
        return false;
    }
    if (utils::StartProcess(tgwsExe, {}, base, true, piTgws_, "[TGWS]")) {
        Sleep(400);
        running_ = true;
        utils::Log("[TGWS] TGWS Proxy (C++) запущен");
        std::wstring gatikExe = base + L"\\bin\\gatik.exe";
        if (utils::FileExistsW(gatikExe)) {
            utils::StartProcess(gatikExe, {}, base, true, piGatik_, "[Gatik]");
        }
        return true;
    }
    return false;
}

void TgwsManager::Stop() {
    utils::StopProcess(piTgws_);
    utils::StopProcess(piGatik_);
    utils::KillProcessesByName(L"tgws.exe");
    utils::KillProcessesByName(L"gatik.exe");
    running_ = false;
    utils::Log("[TGWS] Остановлен");
}

void TgwsManager::Restart() { Stop(); Sleep(500); Start(); }

bool TgwsManager::IsGatikRunning() {
    if (utils::IsProcessAlive(piGatik_.hProcess)) return true;
    return utils::FindPidByExeName(L"gatik.exe") != 0 || utils::CheckPortOpen("127.0.0.1", 1777, 30);
}

bool TgwsManager::StartGatik() {
    if (IsGatikRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring gatikExe = base + L"\\bin\\gatik.exe";
    if (!utils::FileExistsW(gatikExe)) {
        utils::Log("[Gatik] Ошибка: gatik.exe не найден");
        return false;
    }
    if (utils::StartProcess(gatikExe, {}, base, true, piGatik_, "[Gatik]")) {
        utils::Log("[Gatik] Умный шлюз Gatik запущен");
        return true;
    }
    return false;
}

void TgwsManager::StopGatik() {
    utils::StopProcess(piGatik_);
    utils::KillProcessesByName(L"gatik.exe");
    utils::Log("[Gatik] Остановлен");
}

void TgwsManager::RestartGatik() {
    StopGatik();
    Sleep(500);
    StartGatik();
}

void TgwsManager::OpenSettings() {
    std::wstring exe = utils::GetBaseDir() + L"\\bin\\tgws_settings.exe";
    if (utils::FileExistsW(exe)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(exe, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

// ============================================================================
// VlessManager
// ============================================================================
void VlessManager::UpdateConfig(const json::Value& cfg) { config_ = cfg; }

bool VlessManager::IsRunning() {
    if (running_ && utils::IsProcessAlive(pi_.hProcess)) return true;
    running_ = false;
    return utils::CheckPortOpen("127.0.0.1", 1790, 20) && utils::FindPidByExeName(L"sing-box.exe") != 0;
}

bool VlessManager::BuildSingBoxConfigFromVless(const std::string& link, const std::wstring& outPath) {
    if (link.rfind("vless://", 0) != 0) return false;
    std::string body = link.substr(8);
    size_t hashPos = body.find('#');
    if (hashPos != std::string::npos) body = body.substr(0, hashPos);

    size_t qPos = body.find('?');
    std::string addrPart = (qPos == std::string::npos) ? body : body.substr(0, qPos);
    std::string queryPart = (qPos == std::string::npos) ? "" : body.substr(qPos + 1);

    size_t atPos = addrPart.find('@');
    if (atPos == std::string::npos) return false;
    std::string uuid = addrPart.substr(0, atPos);
    std::string hostPort = addrPart.substr(atPos + 1);
    size_t colPos = hostPort.rfind(':');
    std::string host = (colPos == std::string::npos) ? hostPort : hostPort.substr(0, colPos);
    int port = (colPos == std::string::npos) ? 443 : atoi(hostPort.substr(colPos + 1).c_str());

    auto getQuery = [&](const std::string& key, const std::string& def = "") -> std::string {
        std::istringstream iss(queryPart);
        std::string kv;
        while (std::getline(iss, kv, '&')) {
            size_t eq = kv.find('=');
            if (eq != std::string::npos && kv.substr(0, eq) == key) {
                return kv.substr(eq + 1);
            }
        }
        return def;
    };

    json::Value root = json::Value::Object();
    json::Value logObj = json::Value::Object();
    logObj["level"] = "warn";
    root["log"] = logObj;

    json::Value inbounds = json::Value::Array();
    json::Value inb = json::Value::Object();
    inb["type"] = "mixed";
    inb["tag"] = "mixed-in";
    inb["listen"] = "127.0.0.1";
    inb["listen_port"] = 1790;
    inbounds.push_back(inb);
    root["inbounds"] = inbounds;

    json::Value outbounds = json::Value::Array();
    json::Value vlessOut = json::Value::Object();
    vlessOut["type"] = "vless";
    vlessOut["tag"] = "proxy";
    vlessOut["server"] = host;
    vlessOut["server_port"] = port;
    vlessOut["uuid"] = uuid;
    std::string flow = getQuery("flow");
    if (!flow.empty()) vlessOut["flow"] = flow;

    std::string sec = getQuery("security", "none");
    if (sec == "tls" || sec == "reality") {
        json::Value tls = json::Value::Object();
        tls["enabled"] = true;
        std::string sni = getQuery("sni", host);
        tls["server_name"] = sni;
        json::Value utls = json::Value::Object();
        utls["enabled"] = true;
        utls["fingerprint"] = getQuery("fp", "chrome");
        tls["utls"] = utls;
        if (sec == "reality") {
            json::Value reality = json::Value::Object();
            reality["enabled"] = true;
            reality["public_key"] = getQuery("pbk");
            reality["short_id"] = getQuery("sid");
            tls["reality"] = reality;
        }
        vlessOut["tls"] = tls;
    }
    outbounds.push_back(vlessOut);
    root["outbounds"] = outbounds;

    return utils::WriteFileUtf8(outPath, json::Dump(root, 2));
}

bool VlessManager::Start() {
    if (IsRunning()) return true;
    std::string vlessUrl = utils::TrimA(config_.getString("vless_url", ""));
    if (vlessUrl.empty()) {
        utils::Log("[VLESS] VLESS URL не задан в config.json");
        return false;
    }
    std::wstring base = utils::GetBaseDir();
    std::wstring sbExe = base + L"\\bin\\sing-box\\sing-box.exe";
    if (!utils::FileExistsW(sbExe)) {
        utils::Log("[VLESS] sing-box.exe не найден");
        return false;
    }
    std::wstring cfgOut = base + L"\\data\\vless_config.json";
    if (!BuildSingBoxConfigFromVless(vlessUrl, cfgOut)) {
        utils::Log("[VLESS] Неверный формат VLESS ссылки");
        return false;
    }
    if (utils::StartProcess(sbExe, { L"run", L"-c", cfgOut }, base + L"\\bin\\sing-box", true, pi_, "[VLESS]")) {
        running_ = true;
        utils::Log("[VLESS] Запущен на порту 1790");
        return true;
    }
    return false;
}

void VlessManager::Stop() {
    utils::StopProcess(pi_);
    running_ = false;
    utils::Log("[VLESS] Остановлен");
}

void VlessManager::Restart() { Stop(); Sleep(500); Start(); }

void VlessManager::OpenSettings() {
    std::wstring exe = utils::GetBaseDir() + L"\\bin\\vless_settings.exe";
    if (utils::FileExistsW(exe)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(exe, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

// ============================================================================
// EvpnManager
// ============================================================================
void EvpnManager::UpdateConfig(const json::Value& cfg) { config_ = cfg; }

bool EvpnManager::IsRunning() {
    return running_ && utils::IsProcessAlive(pi_.hProcess);
}

bool EvpnManager::Start() {
    if (IsRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring sbExe = base + L"\\bin\\sing-box\\sing-box.exe";
    std::wstring evpnCfg = base + L"\\data\\evpn_config.json";
    if (utils::FileExistsW(sbExe) && utils::FileExistsW(evpnCfg)) {
        if (utils::StartProcess(sbExe, { L"run", L"-c", evpnCfg }, base + L"\\bin\\sing-box", true, pi_, "[EVPN]")) {
            running_ = true;
            utils::Log("[EVPN] Запущен");
            return true;
        }
    }
    utils::Log("[EVPN] Конфигурация EVPN не найдена или sing-box недоступен");
    return false;
}

void EvpnManager::Stop() {
    utils::StopProcess(pi_);
    running_ = false;
    utils::Log("[EVPN] Остановлен");
}

void EvpnManager::Restart() { Stop(); Sleep(500); Start(); }
void EvpnManager::NextServer() { Restart(); }
void EvpnManager::BlacklistCurrentServer() { Restart(); }

// ============================================================================
// ExtManager
// ============================================================================
bool ExtManager::IsRunning() {
    procs_.erase(std::remove_if(procs_.begin(), procs_.end(), [](const PROCESS_INFORMATION& p) {
        return !utils::IsProcessAlive(p.hProcess);
    }), procs_.end());
    return !procs_.empty();
}

void ExtManager::StartAll() {
    json::Value cfg = config::LoadConfig();
    const json::Value& arr = cfg.get("ext_programs");
    if (!arr.isArray()) return;
    for (const auto& item : arr.arrVal) {
        std::string p = utils::TrimA(item.asString());
        if (p.size() >= 2 && p.front() == '"' && p.back() == '"') p = p.substr(1, p.size() - 2);
        std::wstring wp = utils::Utf8ToUtf16(p);
        if (!wp.empty() && utils::FileExistsW(wp)) {
            size_t sep = wp.find_last_of(L"\\/");
            std::wstring cwd = (sep != std::wstring::npos) ? wp.substr(0, sep) : L"";
            PROCESS_INFORMATION pi = {};
            if (utils::StartProcess(wp, {}, cwd, false, pi)) {
                procs_.push_back(pi);
                utils::Log("[Ext] Запущена программа: " + p);
            }
        }
    }
}

void ExtManager::StopAll() {
    for (auto& p : procs_) utils::StopProcess(p, 300);
    procs_.clear();
    utils::Log("[Ext] Все дополнительные программы остановлены");
}

void ExtManager::RestartAll() { StopAll(); Sleep(500); StartAll(); }

void ExtManager::OpenConfig() {
    std::wstring exe = utils::GetBaseDir() + L"\\bin\\programs_settings.exe";
    if (utils::FileExistsW(exe)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(exe, {}, utils::GetBaseDir(), false, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

} // namespace managers
