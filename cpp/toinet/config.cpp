#include "config.hpp"
#include "utils.hpp"
#include <random>

namespace config {

static std::string RandomHex16() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dis(0, 255);
    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(32);
    for (int i = 0; i < 16; ++i) {
        int b = dis(gen);
        out.push_back(hex[(b >> 4) & 0xF]);
        out.push_back(hex[b & 0xF]);
    }
    return out;
}

json::Value GetDefaultConfig() {
    json::Value c = json::Value::Object();
    c["use_custom_settings"] = true;
    c["byedpi_params"] = "-p 1780 -o1 -o25+s -T3 -At -d1+s -O1 -s29+s -t 5 -An -Ku -a5 -s443+s -d80+s -s80+s -d53+s -s53+s -d443+s --fake -1 --fake-sni max.ru";
    c["byedpi_pip_enabled"] = false;
    c["byedpi_pip_use_tor"] = false;
    c["byedpi_pip_params"] = "-p 1781 -o1 -o25+s -T3 -At -d1+s -O1 -s29+s -t 5 -An -Ku -a5 -s443+s -d80+s -s80+s -d53+s -s53+s -d443+s --fake -1 --fake-sni max.ru";
    c["tgws_enabled"] = true;
    c["tgws_port"] = 1480;
    c["tgws_host"] = "127.0.0.1";
    json::Value dc = json::Value::Array();
    dc.push_back("2:149.154.167.220");
    dc.push_back("4:149.154.167.220");
    c["tgws_dc_ip"] = dc;
    c["tgws_secret"] = RandomHex16();
    c["tgws_fake_tls"] = "vk.com";
    c["tgws_verbose"] = false;
    c["mode_type"] = "inetcpl";
    c["inetcpl_socks_port"] = 2080;
    c["auto_start"] = false;
    c["auto_connect_last_mode"] = false;
    c["tor_show_window"] = false;
    c["tor_share_lan"] = false;
    json::Value tools = json::Value::Array();
    tools.push_back("byedpi"); tools.push_back("tor"); tools.push_back("opera");
    tools.push_back("vless"); tools.push_back("tgws"); tools.push_back("ext");
    c["autostart_tools"] = tools;
    c["ssh_host"] = "";
    c["ssh_port"] = 22;
    c["ssh_user"] = "";
    c["ssh_pass"] = "";
    c["ssh_socks_port"] = 1770;
    c["ssh_share_lan"] = false;
    c["ssh_hide_credentials"] = true;
    c["ssh_auto_reconnect"] = true;
    c["ssh_reconnect_interval"] = 5;
    c["tun_dns_address"] = "77.88.8.8";
    c["tun_stack"] = "mixed";
    c["tun_block_quic"] = true;
    c["proxy_dns_tun_evpn"] = true;
    c["proxifier_install_prompt_declined"] = false;
    c["language"] = "auto";
    return c;
}

static std::wstring GetConfigPath() {
    std::wstring p1 = utils::GetBaseDir() + L"\\data\\config.json";
    if (utils::FileExistsW(p1)) return p1;
    std::wstring p2 = utils::GetBaseDir() + L"\\config.json";
    if (utils::FileExistsW(p2)) return p2;
    return p1;
}

json::Value LoadConfig() {
    std::wstring path = GetConfigPath();
    json::Value def = GetDefaultConfig();
    if (utils::FileExistsW(path)) {
        std::string txt = utils::ReadFileUtf8(path);
        json::Value loaded = json::Parse(txt);
        if (loaded.isObject()) {
            bool changed = false;
            for (const auto& kv : def.objVal) {
                if (!loaded.contains(kv.first)) {
                    loaded[kv.first] = kv.second;
                    changed = true;
                }
            }
            if (changed) SaveConfig(loaded);
            utils::SetLanguage(loaded.getString("language", "auto"));
            return loaded;
        }
    }
    SaveConfig(def);
    utils::SetLanguage(def.getString("language", "auto"));
    return def;
}

bool SaveConfig(const json::Value& cfg) {
    std::wstring dataDir = utils::GetBaseDir() + L"\\data";
    CreateDirectoryW(dataDir.c_str(), nullptr);
    std::wstring path = dataDir + L"\\config.json";
    return utils::WriteFileUtf8(path, json::Dump(cfg, 2));
}

} // namespace config
