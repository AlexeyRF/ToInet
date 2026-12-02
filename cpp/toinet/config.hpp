#pragma once
#include "json.hpp"
#include <string>

namespace config {

json::Value GetDefaultConfig();
json::Value LoadConfig();
bool SaveConfig(const json::Value& cfg);

} // namespace config
