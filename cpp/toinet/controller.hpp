#pragma once
#include "managers.hpp"
#include "config.hpp"
#include <functional>

namespace controller {

class ModeManager {
public:
    bool IsInetcplActive();
    bool IsTunRunning();
    bool IsProxifierRunning();

    bool StartInetcplProxy(const json::Value& cfg);
    void StopInetcplProxy(const json::Value& cfg);
    void RestartInetcplProxy(const json::Value& cfg);

    bool StartSingboxTun(const json::Value& cfg);
    void StopSingboxTun();
    void RestartSingboxTun(const json::Value& cfg);

    bool StartProxifier();
    void StopProxifier();
    void RestartProxifier();

    void RunCpller(int port, int flag);

private:
    bool BuildSingBoxInetcplConfig(const json::Value& cfg, const std::wstring& outPath);
    bool BuildSingBoxTunConfig(const json::Value& cfg, const std::wstring& outPath);

    PROCESS_INFORMATION sbInetcplPi_ = {};
    PROCESS_INFORMATION sbTunPi_ = {};
    PROCESS_INFORMATION proxifierPi_ = {};
    bool inetcplActive_ = false;
    bool tunActive_ = false;
};

class ServiceController {
public:
    static ServiceController& Instance();

    void Init(bool easyMode = false);
    void ReloadConfig();
    void UpdateStatus();

    bool IsProxyEnabled() const { return proxyEnabled_; }
    std::string GetModeType() const { return modeType_; }
    bool IsEasyMode() const { return easyMode_; }

    void StartBackgroundProviders();
    void ToggleAll();
    void ToggleTor();
    void ToggleByeDPI();
    void ToggleOpera();
    void ToggleSsh();
    void ToggleVless();
    void ToggleTgws();
    void ToggleProxifier();
    void ToggleTun();
    void ToggleInetcplRules();

    void SetModeType(const std::string& newMode);
    void SetDns(const std::string& preset);
    void ToggleAutoStart();
    void ToggleAutoConnectLastMode();
    void RestartApp();
    void ExitApp();

    void SetStatusCallback(std::function<void()> cb) { onStatusChanged_ = cb; }

    json::Value config;
    managers::ByeDPIManager byedpi{ 1780, "byedpi_params" };
    managers::ByeDPIManager pipByeDpi{ 1781, "byedpi_pip_params" };
    managers::TorManager tor;
    managers::OperaManager opera;
    managers::SshManager ssh;
    managers::TgwsManager tgws;
    managers::VlessManager vless;
    managers::EvpnManager evpn;
    managers::ExtManager ext;
    ModeManager modeMgr;

private:
    ServiceController() = default;
    std::string modeType_ = "inetcpl";
    bool proxyEnabled_ = false;
    bool easyMode_ = false;
    std::function<void()> onStatusChanged_;
};

} // namespace controller
