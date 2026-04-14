#include "Backend/Backend.hpp"
#include "Utils/Utils.hpp"
#include "Cheat.hpp"

#include <Obfusheader.hpp>
#include "../Dependencies/Libs/Curl/curl.h"
#include <iostream>
#include <string>
#include <vector>
#include <utility>
#include <numeric> // Required for std::accumulate
#define WIN32_MEAN_AND_LEAN
#define NOMINMAX
#include <Windows.h>
#include <objbase.h> 
#include <comdef.h>
#include <Wbemidl.h>
#include <intrin.h>
#include <cstdio> // For FILE operations

// PREREQUISITE: You must have picosha2.h in your project's include path.
#include "picosha2.h" 

#pragma comment(lib, "wbemuuid.lib")

// --- NEW GLOBALS ---
// This will store the raw bytes of the downloaded shader file.
std::vector<char> g_shaderBytes;
HMODULE g_hModule = NULL;

// Global namespace to store authenticated user data and security markers.
namespace stdvoid
{
    std::string username = "N/A";
    std::string subscriptionType = "N/A";
    std::string subscriptionExpiry = "N/A";
    std::string chatUsername = "";
    std::string sessionToken = ""; // NEW: For secure API calls


    // SECURE: Instead of a simple boolean, we use dynamic validation markers.
    uint64_t validation_marker_1 = 0;
    uint64_t validation_marker_2 = 0;
}

// A helper struct to return multiple values from the authentication process.
struct imguiwidget3 {
    bool success = false;
    std::string token;
    std::string username;
    std::string subType;
    std::string subExpiry;
    std::string chatUsername;

};

namespace Security
{
    // SECURE: This function is now a calculation-based check, not a simple flag check.
    // It's much harder to patch or bypass. An attacker would need to know the
    // exact values of both markers to spoof a successful return.
    bool IsFullyAuthenticated()
    {
        if (stdvoid::validation_marker_1 == 0 || stdvoid::validation_marker_2 == 0) {
            return false;
        }

        // Perform a calculation that is difficult to guess or replicate without the original markers.
        // This is more secure than 'return marker1 == marker2'.
        uint64_t expected = stdvoid::validation_marker_1 ^ 0xDEADBEEFBAADCAFE; // Obfuscated constant
        return expected == stdvoid::validation_marker_2;
    }

    // NEW: cURL callback to write data into a std::vector<char>
    static size_t WriteCallbackToVector(void* contents, size_t size, size_t nmemb, void* userp)
    {
        size_t realsize = size * nmemb;
        std::vector<char>* vec = static_cast<std::vector<char>*>(userp);
        const char* data = static_cast<const char*>(contents);
        vec->insert(vec->end(), data, data + realsize);
        return realsize;
    }

    // Callback function to handle the server response for cURL (writes to a string)
    static size_t WriteCallbackToString(void* contents, size_t size, size_t nmemb, void* userp)
    {
        size_t realsize = size * nmemb;
        std::string* response = static_cast<std::string*>(userp);
        response->append(static_cast<char*>(contents), realsize);
        return realsize;
    }

  

    // Helper function to query a WMI property (e.g., motherboard serial)
    std::string GetWmiProperty(const wchar_t* wmiClass, const wchar_t* wmiProperty)
    {
        std::string propertyValue = "";
        HRESULT hres;

        hres = CoInitializeEx(0, COINIT_MULTITHREADED);
        if (FAILED(hres)) return "";

        hres = CoInitializeSecurity(NULL, -1, NULL, NULL, RPC_C_AUTHN_LEVEL_DEFAULT, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
        if (FAILED(hres)) {
            CoUninitialize();
            return "";
        }

        IWbemLocator* pLoc = NULL;
        hres = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER, IID_IWbemLocator, (LPVOID*)&pLoc);
        if (FAILED(hres)) {
            CoUninitialize();
            return "";
        }

        IWbemServices* pSvc = NULL;
        hres = pLoc->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), NULL, NULL, 0, NULL, 0, 0, &pSvc);
        if (FAILED(hres)) {
            pLoc->Release();
            CoUninitialize();
            return "";
        }

        hres = CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);
        if (FAILED(hres)) {
            pSvc->Release();
            pLoc->Release();
            CoUninitialize();
            return "";
        }

        IEnumWbemClassObject* pEnumerator = NULL;
        std::wstring query = L"SELECT ";
        query += wmiProperty;
        query += L" FROM ";
        query += wmiClass;
        hres = pSvc->ExecQuery(bstr_t(L"WQL"), bstr_t(query.c_str()), WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &pEnumerator);
        if (FAILED(hres)) {
            pSvc->Release();
            pLoc->Release();
            CoUninitialize();
            return "";
        }

        IWbemClassObject* pclsObj = NULL;
        ULONG uReturn = 0;
        if (pEnumerator && pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn) == S_OK && uReturn != 0) {
            VARIANT vtProp;
            pclsObj->Get(wmiProperty, 0, &vtProp, 0, 0);
            if (V_VT(&vtProp) == VT_BSTR) {
                _bstr_t bstr(vtProp.bstrVal, false);
                propertyValue = (char*)bstr;
            }
            VariantClear(&vtProp);
            pclsObj->Release();
        }

        if (pSvc) pSvc->Release();
        if (pLoc) pLoc->Release();
        if (pEnumerator) pEnumerator->Release();
        CoUninitialize();

        return propertyValue;
    }

    // Helper to get the volume serial number of the C: drive
    std::string GetDiskSerial()
    {
        DWORD serialNum = 0;
        GetVolumeInformationA("c:\\", NULL, 0, &serialNum, NULL, NULL, NULL, 0);
        return std::to_string(serialNum);
    }

    // Generates a stable, hashed hardware ID
    std::string GetHwid()
    {
        std::string motherboard = GetWmiProperty(L"Win32_BaseBoard", L"SerialNumber");
        std::string cpu = GetWmiProperty(L"Win32_Processor", L"ProcessorId");
        std::string disk = GetDiskSerial();
        std::string combined = motherboard + cpu + disk;

        return picosha2::hash256_hex_string(combined);
    }

    // Reads the saved login credentials from the registry path set by the loader.
    bool readcoinsandgems(std::string& out_username, std::string& out_password)
    {
        HKEY hKey = NULL; // Initialize to NULL to fix C4703 warning.
        const wchar_t* regPath = L"Software\\Nova\\Login\\userinfo";

        if (RegOpenKeyExW(HKEY_CURRENT_USER, regPath, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
            if (hKey) RegCloseKey(hKey);
            return false;
        }

        wchar_t w_user[256] = { 0 }, w_pass[256] = { 0 };
        DWORD user_size_bytes = sizeof(w_user), pass_size_bytes = sizeof(w_pass);
        bool bSuccess = (RegQueryValueExW(hKey, L"username", 0, 0, (LPBYTE)w_user, &user_size_bytes) == ERROR_SUCCESS &&
            RegQueryValueExW(hKey, L"password", 0, 0, (LPBYTE)w_pass, &pass_size_bytes) == ERROR_SUCCESS);

        RegCloseKey(hKey);

        if (!bSuccess || wcslen(w_user) == 0) return false;

        int user_len = WideCharToMultiByte(CP_UTF8, 0, w_user, -1, NULL, 0, NULL, NULL);
        std::vector<char> user_buf(user_len);
        WideCharToMultiByte(CP_UTF8, 0, w_user, -1, &user_buf[0], user_len, NULL, NULL);
        out_username.assign(user_buf.data());

        int pass_len = WideCharToMultiByte(CP_UTF8, 0, w_pass, -1, NULL, 0, NULL, NULL);
        std::vector<char> pass_buf(pass_len);
        WideCharToMultiByte(CP_UTF8, 0, w_pass, -1, &pass_buf[0], pass_len, NULL, NULL);
        out_password.assign(pass_buf.data());

        return true;
    }

    // NEW: Clears the saved credentials from the registry, called on logout.
    void ClearCredentialsFromRegistry()
    {
        HKEY hKey = NULL;
        const wchar_t* regPath = L"Software\\Nova\\Login\\userinfo";
        if (RegOpenKeyExW(HKEY_CURRENT_USER, regPath, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
            RegDeleteValueW(hKey, L"username");
            RegDeleteValueW(hKey, L"password");
            RegCloseKey(hKey);
        }
    }

    // STEP 1: Authenticates user and retrieves full session data.
    imguiwidget3 PerformAuthentication()
    {
        imguiwidget3 result;
        std::string username, password;
        if (!readcoinsandgems(username, password)) {
            MessageBoxA(NULL, OBF("Could not find login credentials. Please run the loader first."), OBF("Authentication Error"), MB_OK | MB_ICONERROR);
            return result;
        }
        result.username = username; // Store username early

        CURL* curl = curl_easy_init();
        if (!curl) return result;

        std::string json_payload = "{";
        json_payload += OBF("\"username\":\"") + username + OBF("\",");
        json_payload += OBF("\"password\":\"") + password + OBF("\",");
        json_payload += OBF("\"version\":\"1.1.0\"");
        json_payload += "}";

        std::string response_data;
        curl_easy_setopt(curl, CURLOPT_URL, OBF("https://leminare.dev/login/loader"));
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_payload.c_str());

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, OBF("User-Agent: novaclientloader"));
        headers = curl_slist_append(headers, OBF("Content-Type: application/json"));
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallbackToString);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

        CURLcode res = curl_easy_perform(curl);

        if (res == CURLE_OK) {
            long http_code = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
            if (http_code == 200) {
                auto get_json_value = [&](const std::string& key) -> std::string {
                    std::string search_key = "\"" + key + "\":\"";
                    size_t start = response_data.find(search_key);
                    if (start == std::string::npos) return "";
                    start += search_key.length();
                    size_t end = response_data.find('\"', start);
                    if (end == std::string::npos) return "";
                    return response_data.substr(start, end - start);
                    };

                result.token = get_json_value("download_token");
                result.subType = get_json_value("sub_type");
                result.subExpiry = get_json_value("sub_expiry");
                result.chatUsername = get_json_value("chat_username");


                if (!result.token.empty()) {
                    result.success = true;
                }
            }
        }

        if (!result.success) {
            MessageBoxA(NULL, OBF("Authentication failed. Please check your credentials or subscription status via the loader."), OBF("Authentication Denied"), MB_OK | MB_ICONERROR);
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        return result;
    }

    // STEP 2: Uses the session token to bind or verify the user's HWID.
    bool BindAndVerifyHwid(const std::string& session_token, std::string& out_hwid)
    {
        out_hwid = GetHwid();
        if (out_hwid.empty()) {
            MessageBoxA(NULL, OBF("Failed to generate a stable Hardware ID."), OBF("Security Error"), MB_OK | MB_ICONERROR);
            return false;
        }

        CURL* curl = curl_easy_init();
        if (!curl) return false;

        std::string json_payload = "{\"hwid\":\"" + out_hwid + "\"}";
        std::string response_data;
        std::string auth_header = "X-Auth-Token: " + session_token;

        curl_easy_setopt(curl, CURLOPT_URL, OBF("https://leminare.dev/api/bind_hwid"));
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_payload.c_str());

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, OBF("User-Agent: novaclientloader"));
        headers = curl_slist_append(headers, OBF("Content-Type: application/json"));
        headers = curl_slist_append(headers, auth_header.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallbackToString);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

        CURLcode res = curl_easy_perform(curl);
        bool bSuccess = false;

        if (res == CURLE_OK) {
            long http_code = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
            if (http_code == 200 && response_data.find(OBF("\"status\":\"success\"")) != std::string::npos) {
                bSuccess = true;
            }
            else {
                std::string error_msg = OBF("HWID verification failed. If you have changed hardware, please request a HWID reset on the website.");
                if (response_data.find(OBF("HWID mismatch")) != std::string::npos) {}
                else if (response_data.find(OBF("token has expired")) != std::string::npos) {
                    error_msg = OBF("Your login session has expired. Please restart the loader and try again.");
                }
                MessageBoxA(NULL, error_msg.c_str(), OBF("Security Check Failed"), MB_OK | MB_ICONERROR);
            }
        }
        else {
            MessageBoxA(NULL, OBF("A network error occurred during the security check."), OBF("Security Error"), MB_OK | MB_ICONERROR);
        }

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        return bSuccess;
    }
}

static DWORD WINAPI MainThread(LPVOID param)
{
    // craz:
    // crazy protection leminare!!1!! youre so smart,,,
    if (IsDebuggerPresent()) {
        exit(0);
    }

    AllocConsole();
    FILE* fp;
    freopen_s(&fp, "CONOUT$", "w", stdout);
    SetConsoleTitleA(OBF("Nova Console"));
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::wcout.imbue(std::locale("en_US.UTF-8"));

    // craz: comment out authentication so we can just load dat shit

    /*
    auto auth_result = Security::PerformAuthentication();

    if (auth_result.success)
    {
        std::string hwid;
        if (Security::BindAndVerifyHwid(auth_result.token, hwid))
        {
            // --- ALL SECURITY CHECKS PASSED ---
            // SECURE: Generate the dynamic validation markers. These are derived from
            // session- and machine-specific data, making them unique and unpredictable.
            std::string combined_secret = auth_result.token + hwid;
            std::vector<unsigned char> hash_input(combined_secret.begin(), combined_secret.end());
            std::vector<unsigned char> hash_output(32);
            picosha2::hash256(hash_input, hash_output);

            // Create two different 64-bit integer markers from the 256-bit hash.
            memcpy(&stdvoid::validation_marker_1, &hash_output[0], sizeof(uint64_t));
            memcpy(&stdvoid::validation_marker_2, &hash_output[8], sizeof(uint64_t));

            // Apply the final transformation to the second marker so our check will pass.
            stdvoid::validation_marker_2 ^= 0xDEADBEEFBAADCAFE;


            // Store the authenticated user's data for the UI to use
            stdvoid::username = auth_result.username;
            stdvoid::subscriptionType = auth_result.subType;
            stdvoid::subscriptionExpiry = auth_result.subExpiry;
            stdvoid::chatUsername = auth_result.chatUsername;
            stdvoid::sessionToken = auth_result.token; // Store the session token securely


            SetConsoleTitleA(OBF("Nova Console - Authenticated"));
            printf("Authentication successful. Welcome, %s!\n\n", stdvoid::username.c_str());

            

            // 3. Load and initialize the cheat's core components.
            bancommand.Load();
            eliteify::Init();

            // 4. Print final instructions.
            printf("\nEnjoy! Thanks for supporting Nova\n");
        }
    }
    */

    bancommand.Load();
    eliteify::Init();
    return 0;
}

extern "C" __declspec(dllexport)
BOOL WINAPI DllMain(HINSTANCE hModule, DWORD dwReason, LPVOID lpReserved)
{
    if (dwReason == DLL_PROCESS_ATTACH)
    {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE hMainThread = CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
        if (hMainThread) {
            CloseHandle(hMainThread);
        }
    }
    return TRUE;
}