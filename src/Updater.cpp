#include "Updater.h"
#include <windows.h>
#include <winhttp.h>
#include "../vendor/json.hpp"
#include <fstream>
#include <iostream>
#include <shellapi.h>
#include <vector>
#include <sstream>
#include <bcrypt.h>
#include <filesystem>
#include <mutex>
#pragma comment(lib, "bcrypt.lib")
static std::mutex updateMutex;
static std::string expectedDigest, expectedUrl;
static size_t expectedSize = 0;

using json = nlohmann::json;

std::string Updater::CURRENT_VERSION = "v1.1.3";

// Simple helper for WinHTTP GET
std::string GetHttpRaw(const std::wstring& domain, const std::wstring& path, const std::wstring& accept) {
    std::string result;
    HINTERNET hSession = WinHttpOpen(L"RoPilot/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return result;
    WinHttpSetTimeouts(hSession, 5000, 5000, 10000, 15000);

    HINTERNET hConnect = WinHttpConnect(hSession, domain.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (hConnect) {
        LPCWSTR accepts[2] = { accept.c_str(), NULL };
        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path.c_str(), NULL, WINHTTP_NO_REFERER, accepts, WINHTTP_FLAG_SECURE);
        
        if (hRequest) {
            if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
                if (WinHttpReceiveResponse(hRequest, NULL)) {
                    DWORD status=0, statusSize=sizeof(status);
                    WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &statusSize, nullptr);
                    if (status != 200) { WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return ""; }
                    DWORD size = 0;
                    DWORD downloaded = 0;
                    do {
                        size = 0;
                        if (!WinHttpQueryDataAvailable(hRequest, &size)) break;
                        if (size == 0) break;
                        char* buf = new char[size + 1];
                        ZeroMemory(buf, size + 1);
                        if (WinHttpReadData(hRequest, (LPVOID)buf, size, &downloaded)) {
                            result.append(buf, downloaded);
                            if (result.size() > 100*1024*1024) { delete[] buf; WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return ""; }
                        }
                        delete[] buf;
                    } while (size > 0);
                }
            }
            WinHttpCloseHandle(hRequest);
        }
        WinHttpCloseHandle(hConnect);
    }
    WinHttpCloseHandle(hSession);
    return result;
}

std::vector<int> ParseVersion(std::string v) {
    if (!v.empty() && v[0] == 'v') v = v.substr(1);
    std::vector<int> parts;
    std::stringstream ss(v);
    std::string item;
    while (std::getline(ss, item, '.')) {
        try { parts.push_back(std::stoi(item)); } catch(...) { parts.push_back(0); }
    }
    return parts;
}

bool IsVersionNewer(const std::string& remote, const std::string& local) {
    auto r = ParseVersion(remote);
    auto l = ParseVersion(local);
    size_t len = r.size() > l.size() ? r.size() : l.size();
    for (size_t i = 0; i < len; ++i) {
        int r_val = (i < r.size()) ? r[i] : 0;
        int l_val = (i < l.size()) ? l[i] : 0;
        if (r_val > l_val) return true;
        if (r_val < l_val) return false;
    }
    return false;
}

std::string Updater::CheckForUpdate(std::string& outDownloadUrl, std::string* outLatest) {
    if (outLatest) outLatest->clear();
    outDownloadUrl = "";
    std::string resp = GetHttpRaw(L"api.github.com", L"/repos/ItzRealFisher/RoPilot/releases/latest", L"application/vnd.github.v3+json");
    if (resp.empty()) return "";

    try {
        json j = json::parse(resp);
        std::string tag = j.value("tag_name", "");
        if (outLatest) *outLatest = tag;
        if (tag.empty() || !IsVersionNewer(tag, CURRENT_VERSION)) {
            return ""; // No update or same/older version
        }
        
        if (j.contains("assets") && j["assets"].is_array()) {
            for (auto& asset : j["assets"]) {
                std::string name = asset.value("name", "");
                if (name == "RoPilot.exe") {
                    std::lock_guard<std::mutex> lock(updateMutex);
                    expectedUrl = asset.value("browser_download_url", "");
                    expectedDigest = asset.value("digest", "");
                    expectedSize = asset.value("size", size_t(0));
                    if (expectedUrl != "https://github.com/ItzRealFisher/RoPilot/releases/download/" + tag + "/RoPilot.exe" ||
                        expectedDigest.size() != 71 || expectedDigest.substr(0,7) != "sha256:" || expectedSize == 0 || expectedSize > 100*1024*1024) return "";
                    outDownloadUrl = expectedUrl;
                    
                    // Save changelog to file
                    std::string body = j.value("body", "");
                    std::ofstream clog("changelog.txt");
                    if (clog.is_open()) {
                        clog << body;
                        clog.close();
                    }
                    
                    return tag;
                }
            }
        }
    } catch (...) {
    }
    return "";
}


static std::string Sha256(const std::string& data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    unsigned char digest[32] = {};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return "";
    NTSTATUS status = BCryptHash(alg, nullptr, 0, (PUCHAR)data.data(), (ULONG)data.size(), digest, sizeof(digest));
    BCryptCloseAlgorithmProvider(alg, 0);
    if (status < 0) return "";
    const char* hex = "0123456789abcdef";
    std::string result = "sha256:";
    for (auto b : digest) { result += hex[b >> 4]; result += hex[b & 15]; }
    return result;
}

bool Updater::DownloadUpdate(const std::string& url, const std::string& destPath, void (*progressCallback)(int)) {
    std::lock_guard<std::mutex> lock(updateMutex);
    if (url != expectedUrl || expectedDigest.empty()) return false;
    std::string path = url.substr(std::string("https://github.com").size());
    std::string data = GetHttpRaw(L"github.com", std::wstring(path.begin(), path.end()), L"application/octet-stream");
    if (data.size() != expectedSize || data.size() < 64 || data.substr(0,2) != "MZ" || Sha256(data) != expectedDigest) return false;
    std::ofstream file(destPath, std::ios::binary | std::ios::trunc);
    file.write(data.data(), data.size());
    file.close();
    if (!file) return false;
    if (progressCallback) progressCallback(100);
    return true;
}

void Updater::ApplyUpdate(const std::string& exePath) {
    std::lock_guard<std::mutex> lock(updateMutex);
    std::ifstream input(exePath, std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(input)), {});
    input.close();
    if (data.size() != expectedSize || Sha256(data) != expectedDigest) return;
    wchar_t module[32768] = {};
    if (!GetModuleFileNameW(nullptr, module, 32768)) return;
    namespace fs = std::filesystem;
    try {
        auto target = fs::path(module);
        auto staged = target; staged += L".update";
        auto script = target; script += L".update.ps1";
        auto ready = target; ready += L".ready";
        std::error_code ec;
        fs::remove(ready, ec);
        std::ofstream out(staged, std::ios::binary | std::ios::trunc);
        out.write(data.data(), data.size()); out.close();
        if (!out) return;
        std::ofstream ps(script);
        ps << R"PS(param([string]$target,[int]$oldPid,[string]$digest)
$ErrorActionPreference='Stop'
$stage=$target+'.update'
$backup=$target+'.rollback'
$ready=$target+'.ready'
$replaced=$false
$work=(Get-Location).Path
try {
  Wait-Process -Id $oldPid -Timeout 30 -ErrorAction SilentlyContinue
  if (Get-Process -Id $oldPid -ErrorAction SilentlyContinue) { throw 'Original process still running' }
  if ((Get-FileHash -LiteralPath $stage -Algorithm SHA256).Hash.ToLower() -ne $digest) { throw 'Digest mismatch' }
  [IO.File]::Replace($stage,$target,$backup)
  $replaced=$true
  $child=Start-Process -FilePath $target -WorkingDirectory $work -ArgumentList '--updated' -PassThru
  $deadline=(Get-Date).AddSeconds(60)
  while (!(Test-Path -LiteralPath $ready)) {
    if ($child.HasExited -or (Get-Date) -gt $deadline) { throw 'Updated app did not initialize' }
    Start-Sleep -Milliseconds 500
  }
  Remove-Item -LiteralPath $ready -Force
} catch {
  if ($child -and !$child.HasExited) { Stop-Process -Id $child.Id -Force; $child.WaitForExit() }
  if ($replaced -and (Test-Path -LiteralPath $backup)) {
    Copy-Item -LiteralPath $backup -Destination $target -Force
  }
  if (!(Get-Process -Id $oldPid -ErrorAction SilentlyContinue)) { Start-Process -FilePath $target -WorkingDirectory $work -ArgumentList '--rollback' }
}
)PS";
        ps.close();
        if (!ps) return;
        std::wstring digest(expectedDigest.begin()+7, expectedDigest.end());
        std::wstring args = L"-NoProfile -ExecutionPolicy RemoteSigned -File \"" + script.wstring() + L"\" -target \"" + target.wstring() + L"\" -oldPid " + std::to_wstring(GetCurrentProcessId()) + L" -digest " + digest;
        auto work = fs::current_path().wstring();
        auto result = ShellExecuteW(nullptr, L"open", L"powershell.exe", args.c_str(), work.c_str(), SW_HIDE);
        if ((INT_PTR)result > 32) ExitProcess(0);
    } catch (...) {}
}

void Updater::MarkReady() {
    wchar_t module[32768] = {};
    if (!GetModuleFileNameW(nullptr, module, 32768)) return;
    try {
        auto ready = std::filesystem::path(module); ready += L".ready";
        std::ofstream out(ready); out << "ready";
    } catch (...) {}
}

std::string Updater::GetLatestRobloxVersion() {
    static std::string cachedVersion = "";
    static DWORD lastFetchTime = 0;
    DWORD now = GetTickCount();

    // Cache for 30 minutes
    if (!cachedVersion.empty() && (now - lastFetchTime < 30 * 60 * 1000)) {
        return cachedVersion;
    }

    std::string resp = GetHttpRaw(L"clientsettingscdn.roblox.com", L"/v2/client-version/WindowsPlayer", L"application/json");
    if (resp.empty()) return cachedVersion;

    try {
        json j = json::parse(resp);
        std::string v = j.value("clientVersionUpload", "");
        if (!v.empty()) {
            cachedVersion = v;
            lastFetchTime = now;
        }
    } catch (...) {}
    
    return cachedVersion;
}

