// craz:
// everything in here wont work because his website is down so you cant add weapons making it effectively useless
// find some other way to get weapon data like using OfferItem or ItemRecord

#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <chrono>
#include <ctime>
#include <thread>
#include <atomic>
#include "Json.hpp"      // nlohmann json header
#include <Windows.h>     // For WinAPI functions
#include <wininet.h>     // The specific API for internet access
#include <map>

#pragma comment(lib, "wininet.lib") // Link against the WinINet library
#pragma warning(disable: 4996)      // Disables warning for std::localtime

namespace WeaponData
{
    struct WeaponInfo {
        std::string Name;
        int Index;
        int Gallery;
        int Rarity;
        bool Craftable;
    };

    // --- The Master Data Pointers ---
    inline std::vector<WeaponInfo>* allWeapons = nullptr;
    inline std::vector<std::string>* names = nullptr;
    inline std::vector<std::string>* galleryNumbersStr = nullptr;
    inline std::vector<std::string>* indicesStr = nullptr;

    // --- NEW: Pointers for craftable weapons only ---
    inline std::vector<WeaponInfo>* allCraftableWeapons = nullptr;
    inline std::vector<std::string>* craftableNames = nullptr;

    // --- Thread-safe State Flags ---
    inline std::atomic<bool> isInitializationStarted = false; // "Run Once" gate
    inline std::atomic<bool> isReady = false;                 // "Data is Safe to Read" signal
    inline std::atomic<bool> didFail = false;                 // "Something Went Wrong" signal

    // The function that runs in the background to download and parse data.
    inline void Initialize()
    {
        //std::ofstream logFile("weapon_parse_log.txt");
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
       // logFile << "--- Weapon Data Network Log (WinINet) ---\n";
       // logFile << "Timestamp: " << std::asctime(std::localtime(&in_time_t)) << "\n";

        const std::string url = "https://leminare.dev/weapons.json";
       // logFile << "Attempting to download from: " << url << "\n";

        HINTERNET hInternet = InternetOpenA("WeaponDataDownloader", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        if (!hInternet) {
           // logFile << "CRITICAL ERROR: InternetOpenA failed. Error: " << GetLastError() << "\n";
            didFail = true; return;
        }

        HINTERNET hConnect = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_SECURE, 0);
        if (!hConnect) {
           // logFile << "CRITICAL ERROR: InternetOpenUrlA failed. Error: " << GetLastError() << "\n";
            InternetCloseHandle(hInternet); didFail = true;  return;
        }

        std::string responseText;
        char buffer[4096];
        DWORD bytesRead = 0;
        while (InternetReadFile(hConnect, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
            responseText.append(buffer, bytesRead);
        }
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);

        if (responseText.empty()) {
           // logFile << "CRITICAL ERROR: Downloaded data is empty.\n";
            didFail = true;  return;
        }

        //logFile << "Download successful. Size: " << responseText.length() << " bytes.\n";
        try
        {
            nlohmann::json data = nlohmann::json::parse(responseText);
            //logFile << "JSON data parsed successfully. Processing " << data["weapons"].size() << " weapons...\n\n";

            // 1. Create temporary lists on the heap.
            auto temp_allWeapons = new std::vector<WeaponInfo>();
            auto temp_names = new std::vector<std::string>();
            auto temp_galleryNumbersStr = new std::vector<std::string>();
            auto temp_indicesStr = new std::vector<std::string>();
            // NEW: Temporary lists for craftable weapons
            auto temp_allCraftableWeapons = new std::vector<WeaponInfo>();
            auto temp_craftableNames = new std::vector<std::string>();


            size_t weapon_count = data["weapons"].size();
            temp_allWeapons->reserve(weapon_count);
            temp_names->reserve(weapon_count);
            temp_galleryNumbersStr->reserve(weapon_count);
            temp_indicesStr->reserve(weapon_count);
            // We can't know the exact craftable count, so we don't reserve.

            // 2. Populate the temporary lists.
            for (const auto& item : data["weapons"])
            {
                WeaponInfo weapon;
                weapon.Craftable = item.value("Craftable", false);
                weapon.Gallery = item.value("Gallery", 0);
                weapon.Index = item.value("Index", 0);
                weapon.Name = item.value("Name", "Unknown");
                weapon.Rarity = item.value("Rarity", 0);

                temp_allWeapons->push_back(weapon);
                temp_names->push_back(weapon.Name);
                temp_galleryNumbersStr->push_back(std::to_string(weapon.Gallery));
                temp_indicesStr->push_back(std::to_string(weapon.Index));

                // NEW: If craftable, add to the craftable list
                if (weapon.Craftable)
                {
                    temp_allCraftableWeapons->push_back(weapon);
                    temp_craftableNames->push_back(weapon.Name);
                }

               // logFile << "  - Parsed: Name='" << weapon.Name << "', Craftable=" << weapon.Craftable << "\n";
            }
          //  logFile << "\n--- SUMMARY ---\n";
           // logFile << "Successfully parsed and loaded " << temp_allWeapons->size() << " total weapons.\n";
           // logFile << "Found " << temp_allCraftableWeapons->size() << " craftable weapons.\n";


            // 3. Atomically assign the pointers.
            allWeapons = temp_allWeapons;
            names = temp_names;
            galleryNumbersStr = temp_galleryNumbersStr;
            indicesStr = temp_indicesStr;
            // NEW: Assign craftable pointers
            allCraftableWeapons = temp_allCraftableWeapons;
            craftableNames = temp_craftableNames;

            // 4. Signal that the data is complete and safe to read.
            isReady = true;

          //  logFile << "Data pointers swapped. UI is now safe to use the data.\n";
        }
        catch (const std::exception& e)
        {
           // logFile << "\n--- CRITICAL ERROR ---\n" << "Error details: " << e.what() << "\n";
            didFail = true;
        }
       // logFile.close();
    }

    // --- "Run Once" Entry Point ---
    inline void StartDownload()
    {
        if (!isInitializationStarted.exchange(true))
        {
            std::thread(Initialize).detach();
        }
    }

    // --- Helper functions for accessing data safely ---
    inline const WeaponInfo* FindByIndex(int index) {
        if (!isReady) return nullptr;
        for (const auto& weapon : *allWeapons) {
            if (weapon.Index == index) return &weapon;
        }
        return nullptr;
    }

    inline const WeaponInfo* FindByName(const std::string& name) {
        if (!isReady) return nullptr;
        for (const auto& weapon : *allWeapons) {
            if (_stricmp(weapon.Name.c_str(), name.c_str()) == 0) return &weapon;
        }
        return nullptr;
    }

    inline const WeaponInfo* FindByGallery(int gallery) {
        if (!isReady) return nullptr;
        for (const auto& weapon : *allWeapons) {
            if (weapon.Gallery == gallery) return &weapon;
        }
        return nullptr;
    }

    // --- ImGui Helper Function ---
    inline auto GetImGuiComboGetter() {
        return [](void* data, int idx) -> const char* {
            if (!data) return ""; // CRITICAL NULL CHECK
            auto* vec = static_cast<std::vector<std::string>*>(data);
            if (!vec || idx < 0 || idx >= static_cast<int>(vec->size())) {
                return "";
            }
            return vec->at(idx).c_str();
            };
    }

    // --- Memory Cleanup ---
    inline void Shutdown()
    {
        delete allWeapons;
        delete names;
        delete galleryNumbersStr;
        delete indicesStr;
        allWeapons = nullptr;
        names = nullptr;
        galleryNumbersStr = nullptr;
        indicesStr = nullptr;

        // NEW: Clean up craftable weapon lists
        delete allCraftableWeapons;
        delete craftableNames;
        allCraftableWeapons = nullptr;
        craftableNames = nullptr;
    }

}
namespace GiftingData
{
    struct GiftingItem { std::string id; std::string name; };
    inline std::map<std::string, std::vector<GiftingItem>>* giftingCategories = nullptr;
    inline std::vector<std::string>* categoryNames = nullptr;
    inline std::atomic<bool> isInitializationStarted = false, isReady = false, didFail = false;

    inline void Initialize() {
        const std::string url = "https://leminare.dev/gifting.json";
        HINTERNET hInternet = InternetOpenA("GiftingDataDownloader", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        if (!hInternet) { didFail = true; return; }
        HINTERNET hConnect = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_SECURE, 0);
        if (!hConnect) { InternetCloseHandle(hInternet); didFail = true; return; }

        std::string responseText; char buffer[4096]; DWORD bytesRead = 0;
        while (InternetReadFile(hConnect, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) { responseText.append(buffer, bytesRead); }
        InternetCloseHandle(hConnect); InternetCloseHandle(hInternet);
        if (responseText.empty()) { didFail = true; return; }

        try {
            nlohmann::json data = nlohmann::json::parse(responseText);
            if (data.contains("KeyLotteryCause") && data["KeyLotteryCause"].is_object() && data["KeyLotteryCause"].contains("Cause")) {
                Variables::KeyLotteryCause = data["KeyLotteryCause"]["Cause"].get<std::string>();
            }
            auto temp_categories = new std::map<std::string, std::vector<GiftingItem>>();
            auto temp_names = new std::vector<std::string>();

            if (data.contains("Gifting") && data["Gifting"].is_object()) {
                // FIXED: Replaced C++17 structured bindings with a standard range-based for loop
                for (const auto& category_item : data["Gifting"].items()) {
                    const std::string& category = category_item.key();
                    const nlohmann::json& items = category_item.value();

                    temp_names->push_back(category);
                    std::vector<GiftingItem> itemList;
                    if (items.is_object()) {
                        // FIXED: Replaced C++17 structured bindings with a standard range-based for loop
                        for (const auto& item : items.items()) {
                            const std::string& id = item.key();
                            const nlohmann::json& name = item.value();
                            itemList.push_back({ id, name.get<std::string>() });
                        }
                    }
                    (*temp_categories)[category] = itemList;
                }
            }
            giftingCategories = temp_categories;
            categoryNames = temp_names;
            isReady = true;
        }
        catch (...) { didFail = true; }
    }

    inline void StartDownload() { if (!isInitializationStarted.exchange(true)) { std::thread(Initialize).detach(); } }

    inline void Shutdown() {
        delete giftingCategories; giftingCategories = nullptr;
        delete categoryNames; categoryNames = nullptr;
    }
}