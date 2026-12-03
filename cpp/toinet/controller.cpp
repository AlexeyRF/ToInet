#include "controller.hpp"
#include <shellapi.h>
#include <thread>

namespace controller {

void ModeManager::RunCpller(int port, int flag) {
    if (flag) utils::EnableSystemProxy(port);
    else utils::DisableSystemProxy();

    std::wstring cpller = utils::GetBaseDir() + L"\\bin\\cpller.exe";
    if (utils::FileExistsW(cpller)) {
        PROCESS_INFORMATION tmp = {};
        utils::StartProcess(cpller, { std::to_wstring(port), std::to_wstring(flag) }, utils::GetBaseDir(), true, tmp);
        if (tmp.hProcess) CloseHandle(tmp.hProcess);
        if (tmp.hThread) CloseHandle(tmp.hThread);
    }
}

bool ModeManager::IsInetcplActive() {
    if (inetcplActive_ && utils::IsProcessAlive(sbInetcplPi_.hProcess)) return true;
    inetcplActive_ = false;
    return false;
}

bool ModeManager::IsTunRunning() {
    if (tunActive_ && utils::IsProcessAlive(sbTunPi_.hProcess)) return true;
    tunActive_ = false;
    return false;
}

bool ModeManager::IsProxifierRunning() {
    if (utils::IsProcessAlive(proxifierPi_.hProcess)) return true;
    return utils::FindPidByExeName(L"proxifier.exe") != 0;
}

static json::Value MakeSocksOutbound(const std::string& tag, const std::string& host, int port) {
    json::Value o = json::Value::Object();
    o["type"] = "socks";
    o["tag"] = tag;
    o["server"] = host;
    o["server_port"] = port;
    return o;
}

bool ModeManager::BuildSingBoxInetcplConfig(const json::Value& cfg, const std::wstring& outPath) {
    int listenPort = cfg.getInt("inetcpl_socks_port", 2080);

    json::Value root = json::Value::Object();
    json::Value logObj = json::Value::Object();
    logObj["level"] = "warn";
    root["log"] = logObj;

    json::Value inbounds = json::Value::Array();
    json::Value mixed = json::Value::Object();
    mixed["type"] = "mixed";
    mixed["tag"] = "mixed-in";
    mixed["listen"] = "127.0.0.1";
    mixed["listen_port"] = listenPort;
    inbounds.push_back(mixed);
    root["inbounds"] = inbounds;

    json::Value outbounds = json::Value::Array();
    json::Value direct = json::Value::Object();
    direct["type"] = "direct"; direct["tag"] = "direct";
    outbounds.push_back(direct);
    json::Value block = json::Value::Object();
    block["type"] = "block"; block["tag"] = "block";
    outbounds.push_back(block);

    outbounds.push_back(MakeSocksOutbound("zdpi", "127.0.0.1", 1780));
    outbounds.push_back(MakeSocksOutbound("tor", "127.0.0.1", cfg.getInt("tor_socks_port", 9853)));
    outbounds.push_back(MakeSocksOutbound("opera", "127.0.0.1", 1785));
    outbounds.push_back(MakeSocksOutbound("ssh", "127.0.0.1", cfg.getInt("ssh_socks_port", 1770)));
    outbounds.push_back(MakeSocksOutbound("vless", "127.0.0.1", 1790));
    root["outbounds"] = outbounds;

    json::Value route = json::Value::Object();
    route["final"] = "direct";
    json::Value rules = json::Value::Array();

    // Load user rules from data/rules.json if present
    std::wstring rulesFile = utils::GetBaseDir() + L"\\data\\rules.json";
    if (utils::FileExistsW(rulesFile)) {
        json::Value rJson = json::Parse(utils::ReadFileUtf8(rulesFile));
        if (rJson.isArray()) {
            for (const auto& item : rJson.arrVal) {
                std::string dom = item.getString("domain", "");
                std::string out = item.getString("outbound", "direct");
                if (!dom.empty()) {
                    json::Value r = json::Value::Object();
                    json::Value ds = json::Value::Array();
                    ds.push_back(dom);
                    r["domain_suffix"] = ds;
                    r["outbound"] = out;
                    rules.push_back(r);
                }
            }
        }
    }
    route["rules"] = rules;
    root["route"] = route;

    return utils::WriteFileUtf8(outPath, json::Dump(root, 2));
}

bool ModeManager::BuildSingBoxTunConfig(const json::Value& cfg, const std::wstring& outPath) {
    std::string dnsAddr = cfg.getString("tun_dns_address", "77.88.8.8");
    std::string stack = cfg.getString("tun_stack", "mixed");

    json::Value root = json::Value::Object();
    json::Value logObj = json::Value::Object();
    logObj["level"] = "warn";
    root["log"] = logObj;

    json::Value dns = json::Value::Object();
    json::Value servers = json::Value::Array();
    json::Value d1 = json::Value::Object();
    d1["tag"] = "dns-remote";
    d1["address"] = dnsAddr;
    d1["detour"] = "direct";
    servers.push_back(d1);
    dns["servers"] = servers;
    root["dns"] = dns;

    json::Value inbounds = json::Value::Array();
    json::Value tun = json::Value::Object();
    tun["type"] = "tun";
    tun["tag"] = "tun-in";
    tun["interface_name"] = "ToInet-TUN";
    json::Value addr4 = json::Value::Array();
    addr4.push_back("172.19.0.1/30");
    tun["address"] = addr4;
    tun["auto_route"] = true;
    tun["strict_route"] = true;
    tun["stack"] = stack;
    inbounds.push_back(tun);
    root["inbounds"] = inbounds;

    json::Value outbounds = json::Value::Array();
    json::Value direct = json::Value::Object();
    direct["type"] = "direct"; direct["tag"] = "direct";
    outbounds.push_back(direct);
    json::Value dnsOut = json::Value::Object();
    dnsOut["type"] = "dns"; dnsOut["tag"] = "dns-out";
    outbounds.push_back(dnsOut);
    outbounds.push_back(MakeSocksOutbound("zdpi", "127.0.0.1", 1780));
    outbounds.push_back(MakeSocksOutbound("tor", "127.0.0.1", cfg.getInt("tor_socks_port", 9853)));
    outbounds.push_back(MakeSocksOutbound("opera", "127.0.0.1", 1785));
    root["outbounds"] = outbounds;

    json::Value route = json::Value::Object();
    route["final"] = "direct";
    route["auto_detect_interface"] = true;
    root["route"] = route;

    return utils::WriteFileUtf8(outPath, json::Dump(root, 2));
}

bool ModeManager::StartInetcplProxy(const json::Value& cfg) {
    if (IsInetcplActive()) return true;
    int port = cfg.getInt("inetcpl_socks_port", 2080);
    std::wstring base = utils::GetBaseDir();
    std::wstring sbExe = base + L"\\bin\\sing-box\\sing-box.exe";
    std::wstring sbCfg = base + L"\\bin\\sing-box\\config.json";

    if (utils::FileExistsW(sbExe)) {
        BuildSingBoxInetcplConfig(cfg, sbCfg);
        if (utils::StartProcess(sbExe, { L"run", L"-c", sbCfg }, base + L"\\bin\\sing-box", true, sbInetcplPi_, "[MODE sing-box]")) {
            inetcplActive_ = true;
        }
    }
    RunCpller(port, 1);
    utils::Log("[MODE] Системный прокси InetCpl включён на порту " + std::to_string(port));
    return true;
}

void ModeManager::StopInetcplProxy(const json::Value& cfg) {
    int port = cfg.getInt("inetcpl_socks_port", 2080);
    RunCpller(port, 0);
    utils::StopProcess(sbInetcplPi_);
    inetcplActive_ = false;
    utils::Log("[MODE] Системный прокси InetCpl отключён");
}

void ModeManager::RestartInetcplProxy(const json::Value& cfg) {
    StopInetcplProxy(cfg);
    Sleep(300);
    StartInetcplProxy(cfg);
}

bool ModeManager::StartSingboxTun(const json::Value& cfg) {
    if (IsTunRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring sbExe = base + L"\\bin\\sing-box\\sing-box.exe";
    if (!utils::FileExistsW(sbExe)) return false;
    std::wstring tunCfg = base + L"\\data\\tun_config.json";
    BuildSingBoxTunConfig(cfg, tunCfg);
    if (utils::StartProcess(sbExe, { L"run", L"-c", tunCfg }, base + L"\\bin\\sing-box", true, sbTunPi_, "[TUN]")) {
        tunActive_ = true;
        utils::Log("[MODE] Sing-box TUN запущен");
        return true;
    }
    return false;
}

void ModeManager::StopSingboxTun() {
    utils::StopProcess(sbTunPi_);
    tunActive_ = false;
    utils::Log("[MODE] Sing-box TUN остановлен");
}

void ModeManager::RestartSingboxTun(const json::Value& cfg) {
    StopSingboxTun();
    Sleep(400);
    StartSingboxTun(cfg);
}

bool ModeManager::StartProxifier() {
    if (IsProxifierRunning()) return true;
    std::wstring base = utils::GetBaseDir();
    std::wstring exe = base + L"\\Proxifier\\Proxifier.exe";
    if (!utils::FileExistsW(exe)) exe = L"C:\\Program Files\\Proxifier\\Proxifier.exe";
    if (!utils::FileExistsW(exe)) exe = L"C:\\Program Files (x86)\\Proxifier\\Proxifier.exe";
    if (!utils::FileExistsW(exe)) {
        utils::Log("[MODE] Proxifier.exe не найден");
        return false;
    }
    if (utils::StartProcess(exe, {}, base, false, proxifierPi_)) {
        utils::Log("[MODE] Proxifier запущен");
        return true;
    }
    return false;
}

void ModeManager::StopProxifier() {
    utils::StopProcess(proxifierPi_);
    utils::KillProcessesByName(L"proxifier.exe");
    utils::Log("[MODE] Proxifier остановлен");
}

void ModeManager::RestartProxifier() {
    StopProxifier();
    Sleep(400);
    StartProxifier();
}

// ============================================================================
// ServiceController
// ============================================================================
ServiceController& ServiceController::Instance() {
    static ServiceController inst;
    return inst;
}

void ServiceController::Init(bool easyMode) {
    easyMode_ = easyMode;
    ReloadConfig();
    if (easyMode_) utils::SetLanguage("ru");
}

void ServiceController::ReloadConfig() {
    config = config::LoadConfig();
    modeType_ = config.getString("mode_type", "inetcpl");
    byedpi.UpdateConfig(config);
    pipByeDpi.UpdateConfig(config);
    tor.UpdateConfig(config);
    opera.UpdateConfig(config);
    ssh.UpdateConfig(config);
    tgws.UpdateConfig(config);
    vless.UpdateConfig(config);
    evpn.UpdateConfig(config);
}

void ServiceController::UpdateStatus() {
    bool active = false;
    if (modeType_ == "evpn") active = evpn.IsRunning();
    else if (modeType_ == "tun") active = modeMgr.IsTunRunning();
    else if (modeType_ == "inetcpl") {
        active = modeMgr.IsInetcplActive() || tor.IsRunning() || byedpi.IsRunning() ||
                 opera.IsRunning() || ssh.IsRunning() || tgws.IsRunning();
    } else {
        active = modeMgr.IsProxifierRunning() || tor.IsRunning() || byedpi.IsRunning() ||
                 opera.IsRunning() || ssh.IsRunning() || tgws.IsRunning();
    }
    proxyEnabled_ = active;
    if (onStatusChanged_) onStatusChanged_();
}

void ServiceController::StartBackgroundProviders() {
    ReloadConfig();
    auto hasTool = [&](const std::string& name) -> bool {
        const json::Value& tools = config.get("autostart_tools");
        if (!tools.isArray()) return true;
        for (const auto& t : tools.arrVal) {
            if (t.asString() == name) return true;
        }
        return false;
    };

    if (hasTool("byedpi")) byedpi.Start();
    if (hasTool("tor")) tor.Start();
    if (hasTool("opera")) opera.Start();
    if (hasTool("tgws") && (utils::GetLanguage() != utils::Lang::EN || config.getBool("enable_ru_features", false))) {
        tgws.Start();
    }
    if (hasTool("ssh")) {
        std::string sshHost = utils::TrimA(config.getString("ssh_host", ""));
        std::string sshUser = utils::TrimA(config.getString("ssh_user", ""));
        if (!sshHost.empty() && !sshUser.empty()) {
            ssh.Start(true);
        }
    }
    if (hasTool("vless")) vless.Start();
    if (hasTool("ext")) ext.StartAll();
}

void ServiceController::ToggleAll() {
    utils::Log(std::string("[MODE] ToggleAll: текущее состояние=") + (proxyEnabled_ ? "ON" : "OFF") + ", режим=" + modeType_);
    if (!proxyEnabled_) {
        if (modeType_ == "evpn") {
            evpn.Start();
        } else {
            StartBackgroundProviders();
            if (modeType_ == "inetcpl") modeMgr.StartInetcplProxy(config);
            else if (modeType_ == "tun") modeMgr.StartSingboxTun(config);
            else if (modeType_ == "empty") modeMgr.StartProxifier();
        }
    } else {
        modeMgr.StopInetcplProxy(config);
        modeMgr.StopSingboxTun();
        modeMgr.StopProxifier();
        evpn.Stop();
        byedpi.Stop();
        pipByeDpi.Stop();
        tor.Stop();
        opera.Stop();
        ssh.Stop();
        tgws.Stop();
        vless.Stop();
        ext.StopAll();
    }
    UpdateStatus();
}

void ServiceController::ToggleTor() { tor.IsRunning() ? tor.Stop() : (void)tor.Start(); UpdateStatus(); }
void ServiceController::ToggleByeDPI() { byedpi.IsRunning() ? byedpi.Stop() : (void)byedpi.Start(); UpdateStatus(); }
void ServiceController::ToggleOpera() { opera.IsRunning() ? opera.Stop() : (void)opera.Start(); UpdateStatus(); }
void ServiceController::ToggleSsh() { ssh.IsRunning() ? ssh.Stop() : (void)ssh.Start(false); UpdateStatus(); }
void ServiceController::ToggleVless() { vless.IsRunning() ? vless.Stop() : (void)vless.Start(); UpdateStatus(); }
void ServiceController::ToggleTgws() { tgws.IsRunning() ? tgws.Stop() : (void)tgws.Start(); UpdateStatus(); }
void ServiceController::ToggleProxifier() { modeMgr.IsProxifierRunning() ? modeMgr.StopProxifier() : (void)modeMgr.StartProxifier(); UpdateStatus(); }
void ServiceController::ToggleTun() { modeMgr.IsTunRunning() ? modeMgr.StopSingboxTun() : (void)modeMgr.StartSingboxTun(config); UpdateStatus(); }
void ServiceController::ToggleInetcplRules() {
    if (modeMgr.IsInetcplActive()) modeMgr.StopInetcplProxy(config);
    else { StartBackgroundProviders(); modeMgr.StartInetcplProxy(config); }
    UpdateStatus();
}

void ServiceController::SetModeType(const std::string& newMode) {
    utils::Log("[MODE] Переключение режима: " + modeType_ + " -> " + newMode);
    modeType_ = newMode;
    config["mode_type"] = newMode;
    config::SaveConfig(config);
    UpdateStatus();
}

void ServiceController::SetDns(const std::string& preset) {
    std::thread([preset]() { utils::SetDns(preset); }).detach();
}

void ServiceController::ToggleAutoStart() {
    bool cur = config.getBool("auto_start", false);
    bool next = !cur;
    if (utils::SetAutorun(next)) {
        config["auto_start"] = next;
        config::SaveConfig(config);
    }
}

void ServiceController::ToggleAutoConnectLastMode() {
    bool cur = config.getBool("auto_connect_last_mode", false);
    config["auto_connect_last_mode"] = !cur;
    config::SaveConfig(config);
}

void ServiceController::RestartApp() {
    if (proxyEnabled_) ToggleAll();
    std::wstring exe = utils::GetAppPath();
    ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, utils::GetBaseDir().c_str(), SW_SHOWNORMAL);
    PostQuitMessage(0);
}

void ServiceController::ExitApp() {
    if (proxyEnabled_) ToggleAll();
    PostQuitMessage(0);
}

} // namespace controller
