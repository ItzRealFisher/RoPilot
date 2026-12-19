#pragma once
#include <windows.h>
#include <fstream>
#include <regex>
#include <set>
#include <string>
#include "../vendor/json.hpp"
#include "RobloxAPI.h"

namespace QuickJoin {
using Json = nlohmann::json;
inline bool ValidName(const std::string& name) {
    return std::regex_match(name, std::regex("[A-Za-z0-9_]{3,20}"));
}
inline Json LoadFavourites() {
    try {
        std::ifstream input("favourites.json");
        if (!input) return Json::array();
        auto data = Json::parse(input);
        if (!data.is_array() || data.size() > 100) return Json::array();
        for (const auto& name : data)
            if (!name.is_string() || !ValidName(name.get<std::string>())) return Json::array();
        return data;
    } catch (...) { return Json::array(); }
}
inline bool SaveFavourites(const Json& data) {
    if (!data.is_array() || data.size() > 100) return false;
    std::set<std::string> seen;
    for (const auto& value : data) {
        if (!value.is_string()) return false;
        auto name = value.get<std::string>();
        if (!ValidName(name)) return false;
        for (auto& c : name) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (!seen.insert(name).second) return false;
    }
    std::ofstream output("favourites.json.tmp", std::ios::trunc);
    if (!output) return false;
    output << data.dump(2);
    output.close();
    if (!output || !MoveFileExA("favourites.json.tmp", "favourites.json", MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA("favourites.json.tmp");
        return false;
    }
    return true;
}
inline std::string ResolveUsername(const std::string& name) {
    if (!ValidName(name)) return "";
    try {
        Json body = {{"usernames", Json::array({name})}, {"excludeBannedUsers", true}};
        auto response = RobloxAPI::HttpRequest(L"POST", L"users.roblox.com", L"/v1/usernames/users", "", "Content-Type: application/json\r\n", body.dump());
        auto parsed = Json::parse(response);
        if (!parsed.contains("data") || !parsed["data"].is_array() || parsed["data"].empty()) return "";
        auto id = parsed["data"][0].value("id", 0LL);
        if (id > 0) return std::to_string(id);
    } catch (...) {}
    return "";
}
}
