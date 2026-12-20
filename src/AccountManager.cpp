#include "AccountManager.h"
#include "Crypto.h"
#include "../vendor/json.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <wincrypt.h>

using json = nlohmann::json;

AccountManager::AccountManager(const std::string& filePath) : m_FilePath(filePath) {
    Load();
}

void AccountManager::Load(const std::string& password, const std::string& salt) {
    std::lock_guard<std::mutex> ioLock(m_ioMutex);
    std::lock_guard<std::mutex> lock(m_mutex);
    m_LoadFailed = false;
    if (!password.empty() && !salt.empty()) {
        m_Password = password;
        m_Salt = salt;
    }
    std::ifstream file(m_FilePath, std::ios::binary);
    if (!file.is_open()) {
        if (std::filesystem::exists(m_FilePath) || std::filesystem::exists(m_FilePath + ".bak")) m_LoadFailed = true;
        return;
    }
    std::vector<Account> loadedAccounts;
    std::vector<std::string> loadedGroups;
    std::map<std::string, GroupLaunchConfig> loadedGroupConfigs;

    try {
        std::vector<BYTE> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (buffer.empty()) throw std::runtime_error("Empty account file");

        std::string jsonStr;
        bool decrypted = false;

        if (!password.empty() && !salt.empty()) {
            try {
                std::string ciphertext((char*)buffer.data(), buffer.size());
                jsonStr = Crypto::DecryptAES(ciphertext, password, salt);
                decrypted = true;
            } catch (...) {
                decrypted = false;
            }
        }

        if (!decrypted) {
            DATA_BLOB DataIn;
            DATA_BLOB DataOut;
            DataIn.pbData = buffer.data();
            DataIn.cbData = (DWORD)buffer.size();

            if (CryptUnprotectData(&DataIn, NULL, NULL, NULL, NULL, 0, &DataOut)) {
                jsonStr = std::string((char*)DataOut.pbData, DataOut.cbData);
                LocalFree(DataOut.pbData);
                decrypted = true;
            }
        }

        if (!decrypted) {
            throw std::runtime_error("Decryption failed");
        }

        json j = json::parse(jsonStr);
        if (j.is_array()) {
            for (const auto& item : j) {
                Account acc;
                acc.Cookie = item.value("Cookie", "");
                acc.Info.Username = item.value("Username", "");
                acc.Info.DisplayName = item.value("DisplayName", "");
                acc.Info.UserId = item.value("UserId", 0LL);
                acc.Info.ThumbnailUrl = item.value("ThumbnailUrl", "");
                acc.Group = item.value("Group", "Ungrouped");
                acc.PlaceId = item.value("PlaceId", "");
                acc.PrivateServerLink = item.value("PrivateServerLink", "");
                acc.JoinLowServer = item.value("JoinLowServer", false);
                acc.LowestGraphics = item.value("LowestGraphics", false);
                acc.AntiAFK = item.value("AntiAFK", false);
                acc.ActiveAntiAFK = acc.AntiAFK;
                acc.FFlagOptimization = item.value("FFlagOptimization", "Default");
                loadedAccounts.push_back(acc);
            }
        } else if (j.is_object()) {
            if (!j.contains("accounts") || !j["accounts"].is_array()) throw std::runtime_error("Invalid account data");
            if (j.contains("accounts") && j["accounts"].is_array()) {
                for (const auto& item : j["accounts"]) {
                    Account acc;
                    acc.Cookie = item.value("Cookie", "");
                    acc.Info.Username = item.value("Username", "");
                    acc.Info.DisplayName = item.value("DisplayName", "");
                    acc.Info.UserId = item.value("UserId", 0LL);
                    acc.Info.ThumbnailUrl = item.value("ThumbnailUrl", "");
                    acc.Group = item.value("Group", "Ungrouped");
                    acc.PlaceId = item.value("PlaceId", "");
                    acc.PrivateServerLink = item.value("PrivateServerLink", "");
                    acc.JoinLowServer = item.value("JoinLowServer", false);
                    acc.LowestGraphics = item.value("LowestGraphics", false);
                    acc.AntiAFK = item.value("AntiAFK", false);
                    acc.ActiveAntiAFK = acc.AntiAFK;
                    acc.FFlagOptimization = item.value("FFlagOptimization", "Default");
                    loadedAccounts.push_back(acc);
                }
            }
            if (j.contains("groups") && j["groups"].is_array()) {
                for (const auto& groupName : j["groups"]) {
                    if (groupName.is_string()) {
                        loadedGroups.push_back(groupName.get<std::string>());
                    }
                }
            }
            loadedGroupConfigs.clear();
            if (j.contains("groupConfigs") && j["groupConfigs"].is_object()) {
                for (auto& el : j["groupConfigs"].items()) {
                    std::string gName = el.key();
                    const auto& gObj = el.value();
                    if (gObj.is_object()) {
                        GroupLaunchConfig cfg;
                        cfg.PlaceId = gObj.value("PlaceId", "");
                        cfg.PrivateServerLink = gObj.value("PrivateServerLink", "");
                        cfg.ForceOverride = gObj.value("ForceOverride", false);
                        cfg.JoinLowServer = gObj.value("JoinLowServer", false);
                        cfg.BookingLowServer = gObj.value("BookingLowServer", false);
                        cfg.LowestGraphics = gObj.value("LowestGraphics", false);
                        cfg.AntiAFK = gObj.value("AntiAFK", false);
                        cfg.FFlagOptimization = gObj.value("FFlagOptimization", "Default");
                        loadedGroupConfigs[gName] = cfg;
                    }
                }
            }
        } else {
            throw std::runtime_error("Unknown account data format");
        }
        m_Accounts = std::move(loadedAccounts);
        m_Groups = std::move(loadedGroups);
        m_GroupConfigs = std::move(loadedGroupConfigs);
    } catch (...) {
        file.close();
        m_LoadFailed = true;
        // Keep the original ciphertext and any previous backup untouched.

    }
}

bool AccountManager::LoadFailed() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_LoadFailed;
}

bool AccountManager::Save(const std::string& password, const std::string& salt) {
    std::lock_guard<std::mutex> ioLock(m_ioMutex);
    std::string usePwd, useSalt;

    std::vector<Account> accsCopy;
    std::vector<std::string> groupsCopy;
    std::map<std::string, GroupLaunchConfig> groupConfigsCopy;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_LoadFailed) return false;
        usePwd = (!password.empty() && !salt.empty()) ? password : m_Password;
        useSalt = (!password.empty() && !salt.empty()) ? salt : m_Salt;
        accsCopy = m_Accounts;
        groupsCopy = m_Groups;
        groupConfigsCopy = m_GroupConfigs;
    }

    json j = json::object();
    json accountsArray = json::array();
    for (const auto& acc : accsCopy) {
        json item;
        item["Cookie"] = acc.Cookie;
        item["Username"] = acc.Info.Username;
        item["DisplayName"] = acc.Info.DisplayName;
        item["UserId"] = acc.Info.UserId;
        item["ThumbnailUrl"] = acc.Info.ThumbnailUrl;
        item["Group"] = acc.Group;
        item["PlaceId"] = acc.PlaceId;
        item["PrivateServerLink"] = acc.PrivateServerLink;
        item["JoinLowServer"] = acc.JoinLowServer;
        item["LowestGraphics"] = acc.LowestGraphics;
        item["AntiAFK"] = acc.AntiAFK;
        item["FFlagOptimization"] = acc.FFlagOptimization;
        accountsArray.push_back(item);
    }
    j["accounts"] = accountsArray;
    
    json groupsArray = json::array();
    for (const auto& g : groupsCopy) {
        groupsArray.push_back(g);
    }
    j["groups"] = groupsArray;

    json groupConfigsObj = json::object();
    for (const auto& pair : groupConfigsCopy) {
        json item;
        item["PlaceId"] = pair.second.PlaceId;
        item["PrivateServerLink"] = pair.second.PrivateServerLink;
        item["ForceOverride"] = pair.second.ForceOverride;
        item["JoinLowServer"] = pair.second.JoinLowServer;
        item["BookingLowServer"] = pair.second.BookingLowServer;
        item["LowestGraphics"] = pair.second.LowestGraphics;
        item["AntiAFK"] = pair.second.AntiAFK;
        item["FFlagOptimization"] = pair.second.FFlagOptimization;
        groupConfigsObj[pair.first] = item;
    }
    j["groupConfigs"] = groupConfigsObj;

    std::string jsonStr = j.dump(4);

    std::string encrypted;
    if (!usePwd.empty() && !useSalt.empty()) {
        try {
            encrypted = Crypto::EncryptAES(jsonStr, usePwd, useSalt);
        } catch (...) { return false; }
    } else {
        DATA_BLOB in = {};
        DATA_BLOB out = {};
        in.pbData = reinterpret_cast<BYTE*>(jsonStr.data());
        in.cbData = static_cast<DWORD>(jsonStr.size());
        if (!CryptProtectData(&in, L"RoPilot Encrypted Accounts", NULL, NULL, NULL, 0, &out)) return false;
        encrypted.assign(reinterpret_cast<char*>(out.pbData), out.cbData);
        LocalFree(out.pbData);
    }

    // Stage changes separately; neither a failed write nor encryption failure
    // may destroy the only usable copy of an account or its DPAPI credentials.
    namespace fs = std::filesystem;
    const fs::path target(m_FilePath);
    const fs::path staged(m_FilePath + ".tmp");
    const fs::path backup(m_FilePath + ".bak");
    std::error_code ec;
    {
        std::ofstream output(staged, std::ios::binary | std::ios::trunc);
        if (!output) return false;
        output.write(encrypted.data(), static_cast<std::streamsize>(encrypted.size()));
        output.close();
        if (!output.good()) { fs::remove(staged, ec); return false; }
    }
    const bool targetExists = fs::exists(target, ec);
    if (ec) { fs::remove(staged, ec); return false; }
    if (targetExists) {
        const fs::path backupStage(m_FilePath + ".bak.tmp");
        fs::copy_file(target, backupStage, fs::copy_options::overwrite_existing, ec);
        if (ec || !MoveFileExA(backupStage.string().c_str(), backup.string().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            fs::remove(backupStage, ec); fs::remove(staged, ec); return false;
        }
    }
    if (!MoveFileExA(staged.string().c_str(), target.string().c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        fs::remove(staged, ec);
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_Password = usePwd;
        m_Salt = useSalt;
    }
    return true;
}

bool AccountManager::AddAccount(const std::string& cookie) {
    std::string cleanCookie = cookie;
    cleanCookie.erase(0, cleanCookie.find_first_not_of(" \t\r\n\"'"));
    cleanCookie.erase(cleanCookie.find_last_not_of(" \t\r\n\"'") + 1);
    if (cleanCookie.find("%") != std::string::npos) {
        std::string dec;
        for (size_t i = 0; i < cleanCookie.length(); ++i) {
            if (cleanCookie[i] == '%' && i + 2 < cleanCookie.length()) {
                int hexVal = 0;
                if (sscanf(cleanCookie.substr(i + 1, 2).c_str(), "%x", &hexVal) == 1) {
                    dec += static_cast<char>(hexVal);
                    i += 2;
                    continue;
                }
            }
            dec += cleanCookie[i];
        }
        cleanCookie = dec;
    }
    if (cleanCookie.rfind(".ROBLOSECURITY=", 0) == 0) {
        cleanCookie = cleanCookie.substr(15);
    }
    if (cleanCookie.empty()) return false;

    RobloxAPI::UserInfo info = RobloxAPI::GetUserInfo(cleanCookie);
    if (info.UserId == 0) {
        // Retry with a brief delay in case of session replication lag (especially after browser login)
        Sleep(600);
        info = RobloxAPI::GetUserInfo(cleanCookie);
    }
    if (info.UserId == 0) {
        Sleep(1000);
        info = RobloxAPI::GetUserInfo(cleanCookie);
    }
    if (info.UserId == 0) return false; // Invalid cookie

    bool exists = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto& acc : m_Accounts) {
            if (acc.Info.UserId == info.UserId) {
                acc.Cookie = cleanCookie;
                acc.Info = info;
                acc.Status = 0;
                exists = true;
                break;
            }
        }
        
        if (!exists) {
            Account newAcc;
            newAcc.Cookie = cleanCookie;
            newAcc.Info = info;
            m_Accounts.push_back(newAcc);
        }
    }
    
    Save();
    return true;
}

void AccountManager::RemoveAccount(const std::string& cookie) {
    bool removed = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = std::remove_if(m_Accounts.begin(), m_Accounts.end(), [&](const Account& a) {
            return a.Cookie == cookie;
        });
        if (it != m_Accounts.end()) {
            m_Accounts.erase(it, m_Accounts.end());
            removed = true;
        }
    }
    if (removed) {
        Save();
    }
}

std::vector<Account> AccountManager::GetAccounts() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_Accounts;
}

void AccountManager::UpdateAccountProcess(const std::string& cookie, int status, DWORD processId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& acc : m_Accounts) {
        if (acc.Cookie == cookie) {
            acc.Status = status;
            acc.ProcessId = processId;
            if (processId != 0 && !acc.Analytics.hasLaunchTime) {
                acc.Analytics.launchTime = std::chrono::system_clock::now();
                acc.Analytics.hasLaunchTime = true;
            }
            if (status == 0) {
                acc.ActiveAntiAFK = false;
                acc.GameName = "";
                acc.Analytics.hasLaunchTime = false;
                acc.Analytics.cpuUsage = 0.0;
                acc.Analytics.ramUsageMB = 0.0;
                acc.Analytics.lastSystemTime = 0;
                acc.Analytics.lastProcessTime = 0;
            }
            break;
        }
    }
}

bool AccountManager::UpdateOfflineSessionStatus(const std::string& cookie, bool authenticated) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& acc : m_Accounts) {
        if (acc.Cookie != cookie) continue;
        // Session checks must not detach live processes or cancel pending launches/rejoins.
        if (acc.ProcessId != 0 || (acc.Status != 0 && acc.Status != 4)) return false;
        const int next = authenticated ? 0 : 4;
        if (acc.Status == next) return false;
        acc.Status = next;
        return true;
    }
    return false;
}

void AccountManager::UpdateAccountGameName(const std::string& cookie, const std::string& gameName) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& acc : m_Accounts) {
        if (acc.Cookie == cookie) {
            acc.GameName = gameName;
            break;
        }
    }
}

void AccountManager::SetActiveAntiAFK(const std::string& cookie, bool active) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& acc : m_Accounts) {
        if (acc.Cookie == cookie) {
            acc.ActiveAntiAFK = active;
            break;
        }
    }
}

void AccountManager::UpdateAccountAnalytics(const std::string& cookie, const AnalyticsState& analytics) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& acc : m_Accounts) {
        if (acc.Cookie == cookie) {
            acc.Analytics = analytics;
            break;
        }
    }
}

void AccountManager::SetAccounts(const std::vector<Account>& accounts) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_Accounts = accounts;
    }
    Save();
}

std::vector<std::string> AccountManager::GetGroups() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_Groups;
}

void AccountManager::SetGroups(const std::vector<std::string>& groups) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_Groups = groups;
    }
    Save();
}

void AccountManager::UpdateAccountInfo(const std::string& cookie, const RobloxAPI::UserInfo& info) {
    bool changed = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto& acc : m_Accounts) {
            if (acc.Cookie == cookie) {
                if (acc.Info.ThumbnailUrl != info.ThumbnailUrl || acc.Info.Username != info.Username || acc.Info.DisplayName != info.DisplayName) {
                    acc.Info = info;
                    changed = true;
                }
                break;
            }
        }
    }
    if (changed) {
        Save();
    }
}

void AccountManager::UpdateAccountGame(const std::string& cookie, const std::string& placeId, const std::string& psLink, bool joinLowServer, bool lowestGraphics, bool antiAfk, const std::string& fflagOpt) {
    bool changed = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto& acc : m_Accounts) {
            if (acc.Cookie == cookie) {
                if (acc.PlaceId != placeId || acc.PrivateServerLink != psLink || acc.JoinLowServer != joinLowServer || acc.LowestGraphics != lowestGraphics || acc.AntiAFK != antiAfk || acc.FFlagOptimization != fflagOpt) {
                    acc.PlaceId = placeId;
                    acc.PrivateServerLink = psLink;
                    acc.JoinLowServer = joinLowServer;
                    acc.LowestGraphics = lowestGraphics;
                    acc.AntiAFK = antiAfk;
                    if (acc.ProcessId != 0) {
                        acc.ActiveAntiAFK = antiAfk;
                    }
                    acc.FFlagOptimization = fflagOpt;
                    changed = true;
                }
                break;
            }
        }
    }
    if (changed) {
        Save();
    }
}

void AccountManager::HardReset() {
    std::lock_guard<std::mutex> ioLock(m_ioMutex);
    std::lock_guard<std::mutex> lock(m_mutex);
    m_Accounts.clear();
    m_Groups.clear();
    m_GroupConfigs.clear();
    m_Password = "";
    m_Salt = "";
    m_LoadFailed = false;
    std::error_code ec;
    std::filesystem::remove(m_FilePath, ec);
    std::filesystem::remove(m_FilePath + ".bak", ec);
}

std::map<std::string, GroupLaunchConfig> AccountManager::GetGroupConfigs() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_GroupConfigs;
}

void AccountManager::SetGroupConfig(const std::string& groupName, const GroupLaunchConfig& config) {
    if (groupName.empty()) return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_GroupConfigs[groupName] = config;
        if (config.ForceOverride) {
            for (auto& acc : m_Accounts) {
                if (acc.Group == groupName && acc.ProcessId != 0) {
                    acc.ActiveAntiAFK = config.AntiAFK;
                }
            }
        }
    }
    Save();
}

void AccountManager::DeleteGroupConfig(const std::string& groupName) {
    if (groupName.empty()) return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_GroupConfigs.erase(groupName);
    }
    Save();
}

void AccountManager::RenameGroupConfig(const std::string& oldName, const std::string& newName) {
    if (oldName.empty() || newName.empty() || oldName == newName) return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_GroupConfigs.find(oldName);
        if (it != m_GroupConfigs.end()) {
            GroupLaunchConfig cfg = it->second;
            m_GroupConfigs.erase(it);
            m_GroupConfigs[newName] = cfg;
        }
    }
    Save();
}