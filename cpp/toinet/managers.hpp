#pragma once
#include "json.hpp"
#include "utils.hpp"
#include <windows.h>
#include <string>
#include <vector>

namespace managers {

class ByeDPIManager {
public:
    ByeDPIManager(int defaultPort = 1780, const std::string& configKey = "byedpi_params");
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start();
    void Stop();
    void Restart();
    std::vector<std::wstring> GetParams();
    void OpenSettings();
private:
    int defaultPort_;
    std::string configKey_;
    json::Value config_;
    PROCESS_INFORMATION pi_ = {};
    bool running_ = false;
};

class TorManager {
public:
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start();
    void Stop();
    void Restart();
    bool NewCircuit();
    int SocksPort() const { return socksPort_; }
    int HttpPort() const { return httpPort_; }
    void OpenEditBridges();
private:
    bool GenerateTorrc();
    json::Value config_;
    PROCESS_INFORMATION pi_ = {};
    bool running_ = false;
    int socksPort_ = 9853;
    int httpPort_ = 8853;
    int controlPort_ = 9851;
};

class OperaManager {
public:
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start();
    void Stop();
    void Restart();
    bool IsGatikRunning();
    bool StartGatik();
    void StopGatik();
    void RestartGatik();
    void OpenSettings();
private:
    json::Value config_;
    PROCESS_INFORMATION pi_ = {};
    bool running_ = false;
};

class SshManager {
public:
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start(bool silentIfNotConfigured = false);
    void Stop();
    void Restart();
    bool IsGatikRunning();
    bool StartGatik();
    void StopGatik();
    void RestartGatik();
    void OpenSettings();
private:
    json::Value config_;
    PROCESS_INFORMATION pi_ = {};
    bool running_ = false;
};

class TgwsManager {
public:
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start();
    void Stop();
    void Restart();
    bool IsGatikRunning();
    bool StartGatik();
    void StopGatik();
    void RestartGatik();
    void OpenSettings();
private:
    json::Value config_;
    PROCESS_INFORMATION piTgws_ = {};
    PROCESS_INFORMATION piGatik_ = {};
    bool running_ = false;
};

class VlessManager {
public:
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start();
    void Stop();
    void Restart();
    bool IsGatikRunning();
    bool StartGatik();
    void StopGatik();
    void RestartGatik();
    void OpenSettings();
private:
    bool BuildSingBoxConfigFromVless(const std::string& link, const std::wstring& outPath);
    json::Value config_;
    PROCESS_INFORMATION pi_ = {};
    bool running_ = false;
};

class EvpnManager {
public:
    void UpdateConfig(const json::Value& cfg);
    bool IsRunning();
    bool Start();
    void Stop();
    void Restart();
    void NextServer();
    void BlacklistCurrentServer();
private:
    json::Value config_;
    PROCESS_INFORMATION pi_ = {};
    bool running_ = false;
};

class ExtManager {
public:
    bool IsRunning();
    void StartAll();
    void StopAll();
    void RestartAll();
    void OpenConfig();
private:
    std::vector<PROCESS_INFORMATION> procs_;
};

void SetPipProxy(const std::string& proxyUrl);
void ClearPipProxy();

} // namespace managers
