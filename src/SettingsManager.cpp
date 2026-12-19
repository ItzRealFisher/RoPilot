#include "SettingsManager.h"
#include "../vendor/json.hpp"
#include <fstream>
#include <filesystem>
#include <windows.h>

using json = nlohmann::json;

SettingsManager::SettingsManager(const std::string& filePath) : m_FilePath(filePath) {
    Load();
}

void SettingsManager::Load() {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::ifstream file(m_FilePath);
    m_LoadFailed = false;
    if (!file.is_open()) { m_LoadFailed = std::filesystem::exists(m_FilePath) || std::filesystem::exists(m_FilePath + ".bak"); return; }

    try {
        json j;
        file >> j;
        if (!j.is_object()) throw std::runtime_error("Invalid settings data");
        Settings loaded;
        loaded.AutoUpdate = j.value("autoUpdate", false);
        loaded.RunOnStartup = j.value("runOnStartup", false);
        loaded.MinimizeToTrayOnClose = j.value("minimizeToTrayOnClose", true);
        loaded.AlwaysOnTop = j.value("alwaysOnTop", false);
        loaded.AutoKillOnExit = j.value("autoKillOnExit", false);
        loaded.HardwareAcceleration = j.value("hardwareAcceleration", true);
        loaded.ResourceOptimizer = j.value("resourceOptimizer", false);
        loaded.CpuLimiter = j.value("cpuLimiter", false);
        loaded.BackgroundCpuLimit = j.value("backgroundCpuLimit", 2);
        loaded.LightMode = j.value("lightMode", false);
        loaded.FontFamily = j.value("fontFamily", "Segoe UI, sans-serif");
        loaded.Language = j.value("language", "en");
        loaded.UiScale = j.value("uiScale", 1.0);
        loaded.SidebarCollapsed = j.value("sidebarCollapsed", false);
        loaded.WindowOpacity = j.value("windowOpacity", 1.0f);
        loaded.EnableWindowBlur = j.value("enableWindowBlur", false);
        loaded.HideIdentity = j.value("hideIdentity", false);
        loaded.EnableDiscordRPC = j.value("enableDiscordRPC", false);
        loaded.GlobalPlaceId = j.value("globalPlaceId", "");
        loaded.GlobalPrivateServerLink = j.value("globalPrivateServerLink", "");
        loaded.HasMasterPassword = j.value("hasMasterPassword", false);
        loaded.MasterPasswordHash = j.value("masterPasswordHash", "");
        loaded.MasterPasswordSalt = j.value("masterPasswordSalt", "");
        loaded.AutoTileOnLaunch = j.value("autoTileOnLaunch", false);
        loaded.DefaultTileMode = j.value("defaultTileMode", "auto");
        loaded.AutoRejoin = j.value("autoRejoin", false);
        loaded.RejoinDelay = j.value("rejoinDelay", 10);
        loaded.MaxRejoinRetries = j.value("maxRejoinRetries", 3);
        loaded.WebhookEnabled = j.value("webhookEnabled", false);
        loaded.WebhookUrl = j.value("webhookUrl", "");
        loaded.WebhookNotifyCrash = j.value("webhookNotifyCrash", true);
        loaded.WebhookNotifyRejoin = j.value("webhookNotifyRejoin", true);
        m_Settings = loaded;
    } catch (...) {
        m_LoadFailed = true; // Never overwrite unreadable settings (including encryption metadata).
    }
}

bool SettingsManager::Save() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return SaveLocked();
}

bool SettingsManager::SaveLocked() {
    if (m_LoadFailed) return false;
    try {
        json j = json::object();
        if (std::filesystem::exists(m_FilePath)) {
            std::ifstream existing(m_FilePath);
            existing >> j;
            if (!j.is_object()) return false;
        }
        j["autoUpdate"] = m_Settings.AutoUpdate;
        j["runOnStartup"] = m_Settings.RunOnStartup;
        j["minimizeToTrayOnClose"] = m_Settings.MinimizeToTrayOnClose;
        j["alwaysOnTop"] = m_Settings.AlwaysOnTop;
        j["autoKillOnExit"] = m_Settings.AutoKillOnExit;
        j["hardwareAcceleration"] = m_Settings.HardwareAcceleration;
        j["resourceOptimizer"] = m_Settings.ResourceOptimizer;
        j["cpuLimiter"] = m_Settings.CpuLimiter;
        j["backgroundCpuLimit"] = m_Settings.BackgroundCpuLimit;
        j["lightMode"] = m_Settings.LightMode;
        j["fontFamily"] = m_Settings.FontFamily;
        j["language"] = m_Settings.Language;
        j["uiScale"] = m_Settings.UiScale;
        j["sidebarCollapsed"] = m_Settings.SidebarCollapsed;
        j["windowOpacity"] = m_Settings.WindowOpacity;
        j["enableWindowBlur"] = m_Settings.EnableWindowBlur;
        j["hideIdentity"] = m_Settings.HideIdentity;
        j["enableDiscordRPC"] = m_Settings.EnableDiscordRPC;
        j["globalPlaceId"] = m_Settings.GlobalPlaceId;
        j["globalPrivateServerLink"] = m_Settings.GlobalPrivateServerLink;
        j["hasMasterPassword"] = m_Settings.HasMasterPassword;
        j["masterPasswordHash"] = m_Settings.MasterPasswordHash;
        j["masterPasswordSalt"] = m_Settings.MasterPasswordSalt;
        j["autoTileOnLaunch"] = m_Settings.AutoTileOnLaunch;
        j["defaultTileMode"] = m_Settings.DefaultTileMode;
        j["autoRejoin"] = m_Settings.AutoRejoin;
        j["rejoinDelay"] = m_Settings.RejoinDelay;
        j["maxRejoinRetries"] = m_Settings.MaxRejoinRetries;
        j["webhookEnabled"] = m_Settings.WebhookEnabled;
        j["webhookUrl"] = m_Settings.WebhookUrl;
        j["webhookNotifyCrash"] = m_Settings.WebhookNotifyCrash;
        j["webhookNotifyRejoin"] = m_Settings.WebhookNotifyRejoin;
        
        const std::string staged = m_FilePath + ".tmp";
        std::ofstream file(staged, std::ios::trunc);
        if (!file) return false;
        file << j.dump(4);
        file.close();
        if (!file) { DeleteFileA(staged.c_str()); return false; }
        std::error_code ec;
        const bool targetExists = std::filesystem::exists(m_FilePath, ec);
        if (ec) { DeleteFileA(staged.c_str()); return false; }
        if (targetExists) {
            const auto bakStage = m_FilePath + ".bak.tmp";
            std::filesystem::copy_file(m_FilePath, bakStage, std::filesystem::copy_options::overwrite_existing, ec);
            if (ec || !MoveFileExA(bakStage.c_str(), (m_FilePath + ".bak").c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
                DeleteFileA(bakStage.c_str()); DeleteFileA(staged.c_str()); return false;
            }
        }
        if (!MoveFileExA(staged.c_str(), m_FilePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            DeleteFileA(staged.c_str());
            return false;
        }
        return true;
    } catch (...) {
        return false;
    }
}

Settings SettingsManager::GetSettings() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_Settings;
}

bool SettingsManager::SetSettings(const Settings& settings) {
    std::lock_guard<std::mutex> lock(m_mutex);
    const Settings old = m_Settings;
    m_Settings = settings;
    if (!SaveLocked()) { m_Settings = old; return false; }
    return true;
}

void SettingsManager::HardReset() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_Settings = Settings();
    m_LoadFailed = false;
    std::error_code ec;
    std::filesystem::remove(m_FilePath, ec);
    std::filesystem::remove(m_FilePath + ".bak", ec);
}
