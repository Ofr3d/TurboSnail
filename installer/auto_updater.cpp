#include <windows.h>
#include <winhttp.h>
#include <iostream>
#include <string>
#include <fstream>
#include <json/json.h>
#include "version.h"

#pragma comment(lib, "winhttp.lib")

class TurboSnailUpdater {
private:
    std::string currentVersion;
    std::string updateServerURL;
    std::string downloadPath;
    
public:
    TurboSnailUpdater() 
        : currentVersion(TURBO_SNAIL_VERSION)
        , updateServerURL("https://api.github.com/repos/MakoTechnologies/TurboSnail/releases/latest")
        , downloadPath("./updates/") {
    }
    
    struct UpdateInfo {
        std::string version;
        std::string downloadURL;
        std::string releaseNotes;
        bool isNewer;
    };
    
    // Check for available updates
    UpdateInfo checkForUpdates() {
        UpdateInfo info = {};
        
        std::cout << "🔍 Checking for Turbo Snail updates..." << std::endl;
        
        HINTERNET hSession = WinHttpOpen(L"TurboSnailUpdater/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0);
            
        if (!hSession) {
            std::cerr << "❌ Failed to initialize HTTP session" << std::endl;
            return info;
        }
        
        HINTERNET hConnect = WinHttpConnect(hSession, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (!hConnect) {
            WinHttpCloseHandle(hSession);
            return info;
        }
        
        HINTERNET hRequest = WinHttpOpenRequest(hConnect,
            L"GET",
            L"/repos/MakoTechnologies/TurboSnail/releases/latest",
            NULL,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE);
            
        if (!hRequest) {
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return info;
        }
        
        // Send request
        if (WinHttpSendRequest(hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            
            if (WinHttpReceiveResponse(hRequest, NULL)) {
                DWORD dwSize = 0;
                std::string responseData;
                
                do {
                    dwSize = 0;
                    WinHttpQueryDataAvailable(hRequest, &dwSize);
                    
                    if (dwSize > 0) {
                        char* pszOutBuffer = new char[dwSize + 1];
                        ZeroMemory(pszOutBuffer, dwSize + 1);
                        
                        DWORD dwDownloaded = 0;
                        WinHttpReadData(hRequest, pszOutBuffer, dwSize, &dwDownloaded);
                        
                        responseData.append(pszOutBuffer, dwDownloaded);
                        delete[] pszOutBuffer;
                    }
                } while (dwSize > 0);
                
                // Parse JSON response
                info = parseUpdateResponse(responseData);
            }
        }
        
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        
        return info;
    }
    
    // Parse GitHub API response
    UpdateInfo parseUpdateResponse(const std::string& jsonData) {
        UpdateInfo info = {};
        
        try {
            Json::Value root;
            Json::Reader reader;
            
            if (reader.parse(jsonData, root)) {
                info.version = root["tag_name"].asString();
                info.releaseNotes = root["body"].asString();
                
                // Find Windows installer asset
                Json::Value assets = root["assets"];
                for (const auto& asset : assets) {
                    std::string name = asset["name"].asString();
                    if (name.find("Setup") != std::string::npos && 
                        name.find(".exe") != std::string::npos) {
                        info.downloadURL = asset["browser_download_url"].asString();
                        break;
                    }
                }
                
                // Compare versions
                info.isNewer = compareVersions(info.version, currentVersion);
                
                if (info.isNewer) {
                    std::cout << "✨ New version available: " << info.version << std::endl;
                } else {
                    std::cout << "✅ You have the latest version: " << currentVersion << std::endl;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "❌ Error parsing update data: " << e.what() << std::endl;
        }
        
        return info;
    }
    
    // Simple version comparison (assumes semantic versioning)
    bool compareVersions(const std::string& newVer, const std::string& currentVer) {
        // Remove 'v' prefix if present
        std::string newVersion = newVer;
        std::string currentVersion = currentVer;
        
        if (newVersion[0] == 'v') newVersion = newVersion.substr(1);
        if (currentVersion[0] == 'v') currentVersion = currentVersion.substr(1);
        
        // Simple string comparison for now - could be enhanced with proper semver parsing
        return newVersion > currentVersion;
    }
    
    // Download update
    bool downloadUpdate(const UpdateInfo& info) {
        if (info.downloadURL.empty()) {
            std::cerr << "❌ No download URL available" << std::endl;
            return false;
        }
        
        std::cout << "📥 Downloading update..." << std::endl;
        
        // Create downloads directory
        CreateDirectoryA(downloadPath.c_str(), NULL);
        
        std::string filename = downloadPath + "TurboSnail_Setup_" + info.version + ".exe";
        
        // Download file (simplified - in production would show progress)
        HRESULT hr = URLDownloadToFileA(NULL, info.downloadURL.c_str(), filename.c_str(), 0, NULL);
        
        if (SUCCEEDED(hr)) {
            std::cout << "✅ Update downloaded: " << filename << std::endl;
            return true;
        } else {
            std::cerr << "❌ Download failed" << std::endl;
            return false;
        }
    }
    
    // Install update
    bool installUpdate(const UpdateInfo& info) {
        std::string filename = downloadPath + "TurboSnail_Setup_" + info.version + ".exe";
        
        std::cout << "🔧 Installing update..." << std::endl;
        
        // Run installer with silent mode
        SHELLEXECUTEINFOA sei = { 0 };
        sei.cbSize = sizeof(SHELLEXECUTEINFOA);
        sei.fMask = SEE_MASK_NOCLOSEPROCESS;
        sei.lpVerb = "runas";  // Request admin privileges
        sei.lpFile = filename.c_str();
        sei.lpParameters = "/S";  // Silent install
        sei.nShow = SW_HIDE;
        
        if (ShellExecuteExA(&sei)) {
            // Wait for installer to complete
            WaitForSingleObject(sei.hProcess, INFINITE);
            CloseHandle(sei.hProcess);
            
            std::cout << "✅ Update installed successfully!" << std::endl;
            std::cout << "🔄 Please restart Turbo Snail to use the new version." << std::endl;
            return true;
        } else {
            std::cerr << "❌ Failed to run installer" << std::endl;
            return false;
        }
    }
    
    // Full update process
    void performUpdate() {
        UpdateInfo info = checkForUpdates();
        
        if (!info.isNewer) {
            return;  // Already up to date
        }
        
        std::cout << std::endl;
        std::cout << "📋 Release Notes:" << std::endl;
        std::cout << info.releaseNotes << std::endl;
        std::cout << std::endl;
        
        std::cout << "Would you like to download and install this update? (y/n): ";
        char choice;
        std::cin >> choice;
        
        if (choice == 'y' || choice == 'Y') {
            if (downloadUpdate(info)) {
                if (installUpdate(info)) {
                    // Clean up
                    std::string filename = downloadPath + "TurboSnail_Setup_" + info.version + ".exe";
                    DeleteFileA(filename.c_str());
                }
            }
        }
    }
};

// Command line auto-updater utility
int main(int argc, char* argv[]) {
    std::cout << "🚀 Turbo Snail Auto-Updater v1.0" << std::endl;
    std::cout << "================================" << std::endl;
    
    TurboSnailUpdater updater;
    
    if (argc > 1 && std::string(argv[1]) == "--check-only") {
        // Just check for updates, don't install
        auto info = updater.checkForUpdates();
        return info.isNewer ? 1 : 0;  // Return 1 if update available
    } else {
        // Full update process
        updater.performUpdate();
    }
    
    return 0;
}