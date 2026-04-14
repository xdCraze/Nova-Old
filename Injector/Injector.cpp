#define _WIN32_WINNT 0x0500
#define NOMINMAX // Prevents windows.h from defining min/max macros
#include <windows.h>
#include <wininet.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <chrono>
#include <vector>
#include <iomanip>
#include <Urlmon.h>
#include <shellapi.h>
#include <algorithm>
#include <cstdio>
#include "../Dependencies/Include/Obfusheader.hpp" // Adjusted path if needed

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "shell32.lib")

// --- CONFIGURATION ---
static const char* PROCESS = "Pixel Gun 3D.exe";
const char* SERVER_HOST = "leminare.dev";
const char* LOADER_VERSION = "1.1.0";
const char* USER_AGENT = "novaclientloader";

// Registry paths
const wchar_t* LOGIN_REG_PATH = L"Software\\Nova\\Login\\userinfo";
const wchar_t* THEME_REG_PATH = L"Software\\Void Team\\Nova\\Theme";
const wchar_t* DEFAULTS_REG_PATH = L"Software\\Void Team\\Nova\\Defaults";
const wchar_t* KEYBIND_VALUE_NAME = L"MenuKeybindVKey";
const wchar_t* APPLIED_THEME_VERSION_VALUE_NAME = L"AppliedThemeVersion";


// --- THEME & UI ---
struct Color {
    int r, g, b;
    Color(int _r = 255, int _g = 255, int _b = 255) : r(_r), g(_g), b(_b) {}
};

Color glowColor(147, 51, 234);
Color themeColor(99, 102, 241);
Color decorationColor(59, 130, 246);
Color successColor(34, 197, 94);
Color errorColor(239, 68, 68);
Color warningColor(251, 191, 36);
Color mutedColor(100, 100, 120);

COORD g_progressBarCoord;

void setColor(const Color& c) {
    printf("\033[38;2;%d;%d;%dm", c.r, c.g, c.b);
}

void resetColor() {
    printf("\033[0m");
}

void hideCursor() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hOut, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(hOut, &cursorInfo);
}

void showCursor() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hOut, &cursorInfo);
    cursorInfo.bVisible = true;
    SetConsoleCursorInfo(hOut, &cursorInfo);
}

void clearScreen() {
    system("cls");
}

void printLogo() {
    const std::vector<std::string> logo = {
        R"( /$$   /$$  /$$$$$$  /$$    /$$  /$$$$$$ )",
        R"(| $$$ | $$ /$$__  $$| $$   | $$ /$$__  $$)",
        R"(| $$$$| $$| $$  \ $$| $$   | $$| $$  \ $$)",
        R"(| $$ $$ $$| $$  | $$|  $$ / $$/| $$$$$$$$)",
        R"(| $$  $$$$| $$  | $$ \  $$ $$/ | $$__  $$)",
        R"(| $$\  $$$| $$  | $$  \  $$$/  | $$  | $$)",
        R"(| $$ \  $$|  $$$$$$/   \  $/   | $$  | $$)",
        R"(|__/  \__/ \______/     \_/    |__/  |__/)",
    };

    for (const auto& line : logo) {
        setColor(glowColor);
        std::cout << line << std::endl;
    }
    std::cout << std::endl << std::endl;
    resetColor();
}

void saveCursorPosition() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
        g_progressBarCoord = csbi.dwCursorPosition;
    }
}

void printProgressBar(float progress, const std::string& statusText) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleCursorPosition(hOut, g_progressBarCoord);
    int barWidth = 50;
    std::string bar;
    bar += "  ";
    char themeColorStr[32];
    sprintf_s(themeColorStr, "\033[38;2;%d;%d;%dm", themeColor.r, themeColor.g, themeColor.b);
    bar += themeColorStr;
    bar += "[";
    int pos = static_cast<int>(barWidth * progress);
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) bar += "#";
        else if (i == pos) bar += "#";
        else bar += " ";
    }
    bar += "]\033[0m ";
    std::stringstream percentStream;
    char glowColorStr[32];
    sprintf_s(glowColorStr, "\033[38;2;%d;%d;%dm", glowColor.r, glowColor.g, glowColor.b);
    percentStream << glowColorStr << std::setw(3) << static_cast<int>(progress * 100.0) << "%\033[0m";
    bar += percentStream.str();
    bar += std::string(15, ' ');
    std::string status;
    status += "  \033[38;2;100;100;120m";
    status += statusText;
    status += "\033[0m";
    status += std::string(60 - statusText.length(), ' ');
    std::cout << bar << "\n" << status << std::flush;
}

// --- LOGIN REGISTRY ---
void SaveLoginInfo(const std::string& username, const std::string& password) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, LOGIN_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        std::wstring w_user(username.begin(), username.end());
        std::wstring w_pass(password.begin(), password.end());
        RegSetValueExW(hKey, L"username", 0, REG_SZ, (const BYTE*)w_user.c_str(), (w_user.length() + 1) * sizeof(wchar_t));
        RegSetValueExW(hKey, L"password", 0, REG_SZ, (const BYTE*)w_pass.c_str(), (w_pass.length() + 1) * sizeof(wchar_t));
        RegCloseKey(hKey);
    }
}

bool LoadLoginInfo(std::string& username, std::string& password) {
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, LOGIN_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
        wchar_t w_user[256] = { 0 }, w_pass[256] = { 0 };
        DWORD size = sizeof(w_user);
        bool success = RegQueryValueExW(hKey, L"username", nullptr, nullptr, (LPBYTE)w_user, &size) == ERROR_SUCCESS;
        size = sizeof(w_pass);
        success &= RegQueryValueExW(hKey, L"password", nullptr, nullptr, (LPBYTE)w_pass, &size) == ERROR_SUCCESS;
        RegCloseKey(hKey);
        if (success && wcslen(w_user) > 0) {
            int user_len = WideCharToMultiByte(CP_UTF8, 0, w_user, -1, NULL, 0, NULL, NULL);
            int pass_len = WideCharToMultiByte(CP_UTF8, 0, w_pass, -1, NULL, 0, NULL, NULL);
            std::vector<char> user_buf(user_len);
            std::vector<char> pass_buf(pass_len);
            WideCharToMultiByte(CP_UTF8, 0, w_user, -1, &user_buf[0], user_len, NULL, NULL);
            WideCharToMultiByte(CP_UTF8, 0, w_pass, -1, &pass_buf[0], pass_len, NULL, NULL);
            username = &user_buf[0];
            password = &pass_buf[0];
            return true;
        }
    }
    return false;
}

void ClearLoginInfo() {
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, LOGIN_REG_PATH, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        RegDeleteValueW(hKey, L"username");
        RegDeleteValueW(hKey, L"password");
        RegCloseKey(hKey);
    }
}

// --- THEME REGISTRY & MANAGEMENT ---
void SetColorValue(HKEY hKey, const float color[4], const std::wstring& value_prefix) {
    if (!hKey) return;
    DWORD r = *reinterpret_cast<const DWORD*>(&color[0]);
    DWORD g = *reinterpret_cast<const DWORD*>(&color[1]);
    DWORD b = *reinterpret_cast<const DWORD*>(&color[2]);
    DWORD a = *reinterpret_cast<const DWORD*>(&color[3]);
    RegSetValueExW(hKey, (value_prefix + L"_R").c_str(), 0, REG_DWORD, (const BYTE*)&r, sizeof(DWORD));
    RegSetValueExW(hKey, (value_prefix + L"_G").c_str(), 0, REG_DWORD, (const BYTE*)&g, sizeof(DWORD));
    RegSetValueExW(hKey, (value_prefix + L"_B").c_str(), 0, REG_DWORD, (const BYTE*)&b, sizeof(DWORD));
    RegSetValueExW(hKey, (value_prefix + L"_A").c_str(), 0, REG_DWORD, (const BYTE*)&a, sizeof(DWORD));
}

void SaveNamedTheme(const std::string& name, const float glowColor[4], const float themeColor[4], const float decorationColor[4]) {
    if (name.empty()) return;
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        std::wstring w_name(name.begin(), name.end());
        SetColorValue(hKey, glowColor, w_name + L"_Glow");
        SetColorValue(hKey, themeColor, w_name + L"_Theme");
        SetColorValue(hKey, decorationColor, w_name + L"_Deco");
        RegCloseKey(hKey);
    }
}

void SaveDefaultThemeName(const std::string& name) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        std::wstring w_name(name.begin(), name.end());
        RegSetValueExW(hKey, L"DefaultThemeName", 0, REG_SZ, (const BYTE*)w_name.c_str(), (DWORD)(w_name.length() + 1) * sizeof(wchar_t));
        RegCloseKey(hKey);
    }
}

std::vector<std::string> ListThemes() {
    std::vector<std::string> themes;
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t valueName[256];
        DWORD valueNameSize = 256;
        DWORD index = 0;
        while (RegEnumValueW(hKey, index++, valueName, &valueNameSize, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
            std::wstring w_valueName(valueName);
            size_t pos = w_valueName.find(L"_Glow_R");
            if (pos != std::wstring::npos) {
                std::wstring themeWName = w_valueName.substr(0, pos);
                std::string themeName(themeWName.begin(), themeWName.end());
                if (std::find(themes.begin(), themes.end(), themeName) == themes.end()) {
                    themes.push_back(themeName);
                }
            }
            valueNameSize = 256;
        }
        RegCloseKey(hKey);
    }
    return themes;
}

void SetupDefaultTheme() {
    auto themes = ListThemes();
    if (std::find(themes.begin(), themes.end(), "Default") == themes.end()) {
        const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        SaveNamedTheme("Default", white, white, white);
        SaveDefaultThemeName("Default");
    }
}

void GetColorFromUser(const std::string& colorName, float outColor[4]) {
    int r, g, b;
    while (true) {
        setColor(decorationColor);
        std::cout << "  Enter RGB for " << colorName << " Color (e.g., 255 100 50): ";
        resetColor();
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        if (iss >> r >> g >> b && r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
            outColor[0] = r / 255.0f;
            outColor[1] = g / 255.0f;
            outColor[2] = b / 255.0f;
            outColor[3] = 1.0f;
            break;
        }
        setColor(errorColor);
        std::cout << "  Invalid input. Please enter three numbers between 0 and 255, separated by spaces." << std::endl;
        resetColor();
    }
}

std::string LoadDefaultThemeName() {
    std::string themeName = "Default";
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
        wchar_t buffer[256];
        DWORD bufferSize = sizeof(buffer);
        if (RegQueryValueExW(hKey, L"DefaultThemeName", nullptr, nullptr, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) {
            std::wstring w_name(buffer);
            themeName = std::string(w_name.begin(), w_name.end());
        }
        RegCloseKey(hKey);
    }
    return themeName;
}

bool GetColorValue(HKEY hKey, Color& color, const std::wstring& value_prefix) {
    if (!hKey) return false;
    DWORD r_dw, g_dw, b_dw;
    DWORD size = sizeof(DWORD);
    bool success = true;
    success &= RegQueryValueExW(hKey, (value_prefix + L"_R").c_str(), nullptr, nullptr, (LPBYTE)&r_dw, &size) == ERROR_SUCCESS;
    success &= RegQueryValueExW(hKey, (value_prefix + L"_G").c_str(), nullptr, nullptr, (LPBYTE)&g_dw, &size) == ERROR_SUCCESS;
    success &= RegQueryValueExW(hKey, (value_prefix + L"_B").c_str(), nullptr, nullptr, (LPBYTE)&b_dw, &size) == ERROR_SUCCESS;

    if (success) {
        float r_f = *reinterpret_cast<float*>(&r_dw);
        float g_f = *reinterpret_cast<float*>(&g_dw);
        float b_f = *reinterpret_cast<float*>(&b_dw);
        color.r = static_cast<int>(r_f * 255.0f);
        color.g = static_cast<int>(g_f * 255.0f);
        color.b = static_cast<int>(b_f * 255.0f);
    }
    return success;
}

bool LoadNamedTheme(const std::string& name, Color& outGlow, Color& outTheme, Color& outDeco) {
    if (name.empty()) return false;
    HKEY hKey = NULL;
    bool success = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
        std::wstring w_name(name.begin(), name.end());
        if (GetColorValue(hKey, outGlow, w_name + L"_Glow") &&
            GetColorValue(hKey, outTheme, w_name + L"_Theme") &&
            GetColorValue(hKey, outDeco, w_name + L"_Deco")) {
            success = true;
        }
        RegCloseKey(hKey);
    }
    return success;
}

void handleThemeConfiguration() {
    while (true) {
        clearScreen(); printLogo();
        setColor(mutedColor); std::cout << "  --- Theme Configuration ---" << std::endl << std::endl; resetColor();
        auto themes = ListThemes();
        if (themes.empty()) { setColor(warningColor); std::cout << "  No themes found." << std::endl; }
        else {
            std::cout << "  Available Themes:" << std::endl;
            for (size_t i = 0; i < themes.size(); ++i) {
                setColor(themeColor); std::cout << "  [" << i + 1 << "] "; resetColor(); std::cout << themes[i] << std::endl;
            }
        }
        std::cout << std::endl;
        setColor(themeColor); std::cout << "  [S] "; resetColor(); std::cout << "Set as Default" << std::endl;
        setColor(themeColor); std::cout << "  [N] "; resetColor(); std::cout << "Create New Theme" << std::endl;
        setColor(themeColor); std::cout << "  [B] "; resetColor(); std::cout << "Back to Main Menu" << std::endl << std::endl;
        setColor(glowColor); std::cout << "  > "; resetColor();
        showCursor(); char choice; std::cin >> choice; std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n'); hideCursor();
        choice = toupper(choice);
        if (choice == 'B') {
            std::string defaultTheme = LoadDefaultThemeName();
            if (!LoadNamedTheme(defaultTheme, glowColor, themeColor, decorationColor)) {
                LoadNamedTheme("Default", glowColor, themeColor, decorationColor);
            }
            return;
        }
        else if (choice == 'S') {
            if (themes.empty()) continue;
            int theme_idx = 0;
            setColor(decorationColor); std::cout << "  Enter the number of the theme to set as default: "; resetColor();
            showCursor(); std::cin >> theme_idx; std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n'); hideCursor();
            if (theme_idx > 0 && theme_idx <= static_cast<int>(themes.size())) {
                SaveDefaultThemeName(themes[theme_idx - 1]);
                setColor(successColor); std::cout << "\n  [SUCCESS] '" << themes[theme_idx - 1] << "' is now the default theme." << std::endl;
            }
            else { setColor(errorColor); std::cout << "\n  [ERROR] Invalid selection." << std::endl; }
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        else if (choice == 'N') {
            std::string newName; float newGlow[4], newTheme[4], newDeco[4];
            setColor(decorationColor); std::cout << "  Enter new theme name: "; resetColor();
            showCursor(); std::getline(std::cin, newName); hideCursor();
            if (newName.empty() || newName.length() > 50) { setColor(errorColor); std::cout << "\n  [ERROR] Invalid name." << std::endl; std::this_thread::sleep_for(std::chrono::seconds(2)); continue; }
            GetColorFromUser("Glow", newGlow); GetColorFromUser("Theme", newTheme); GetColorFromUser("Decoration", newDeco);
            SaveNamedTheme(newName, newGlow, newTheme, newDeco);
            setColor(successColor); std::cout << "\n  [SUCCESS] Theme '" << newName << "' has been saved." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
}
DWORD LoadAppliedThemeVersion() {
    DWORD version = 0;
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
        DWORD size = sizeof(DWORD);
        RegQueryValueExW(hKey, APPLIED_THEME_VERSION_VALUE_NAME, nullptr, nullptr, (LPBYTE)&version, &size);
        RegCloseKey(hKey);
    }
    return version;
}

void SaveAppliedThemeVersion(DWORD version) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        RegSetValueExW(hKey, APPLIED_THEME_VERSION_VALUE_NAME, 0, REG_DWORD, (const BYTE*)&version, sizeof(DWORD));
        RegCloseKey(hKey);
    }
}

// --- KEYBIND REGISTRY & MANAGEMENT ---

void SaveKeybind(DWORD vKey) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        RegSetValueExW(hKey, KEYBIND_VALUE_NAME, 0, REG_DWORD, (const BYTE*)&vKey, sizeof(DWORD));
        RegCloseKey(hKey);
    }
}

DWORD LoadKeybind() {
    DWORD vKey = 0;
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
        DWORD size = sizeof(DWORD);
        RegQueryValueExW(hKey, KEYBIND_VALUE_NAME, nullptr, nullptr, (LPBYTE)&vKey, &size);
        RegCloseKey(hKey);
    }
    return vKey;
}

std::string GetKeyName(int vKey) {
    if (vKey == 0) return "Not Set";

    switch (vKey) {
    case VK_LCONTROL: return "Left Control";
    case VK_RCONTROL: return "Right Control";
    case VK_LMENU:    return "Left Alt";
    case VK_RMENU:    return "Right Alt";
    case VK_LSHIFT:   return "Left Shift";
    case VK_RSHIFT:   return "Right Shift";
    case VK_INSERT:   return "Insert";
    case VK_DELETE:   return "Delete";
    case VK_HOME:     return "Home";
    case VK_END:      return "End";
    case VK_PRIOR:    return "Page Up";
    case VK_NEXT:     return "Page Down";
    case VK_UP:       return "Up Arrow";
    case VK_DOWN:     return "Down Arrow";
    case VK_LEFT:     return "Left Arrow";
    case VK_RIGHT:    return "Right Arrow";
    case VK_F1:       return "F1"; case VK_F2: return "F2"; case VK_F3: return "F3";
    case VK_F4:       return "F4"; case VK_F5: return "F5"; case VK_F6: return "F6";
    case VK_F7:       return "F7"; case VK_F8: return "F8"; case VK_F9: return "F9";
    case VK_F10:      return "F10"; case VK_F11: return "F11"; case VK_F12: return "F12";
    }

    char keyName[256];
    UINT scanCode = MapVirtualKeyA(vKey, MAPVK_VK_TO_VSC);
    if (GetKeyNameTextA(scanCode << 16, keyName, sizeof(keyName))) {
        return std::string(keyName);
    }
    return "Unknown Key";
}

void handleKeybindConfiguration() {
    clearScreen(); printLogo();

    DWORD currentKey = LoadKeybind();
    setColor(mutedColor); std::cout << "  --- Menu Keybind Configuration ---" << std::endl << std::endl;
    setColor(decorationColor); std::cout << "  Current Keybind: ";
    setColor(glowColor); std::cout << GetKeyName(currentKey) << std::endl << std::endl;
    resetColor();

    std::cout << "  Press any key to set it as the new keybind..." << std::endl;
    std::cout << "  (Press ESC to cancel)" << std::endl;

    showCursor();

    while (GetAsyncKeyState(VK_RETURN) & 0x8000) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        for (int i = 1; i < 255; ++i) {
            if (GetAsyncKeyState(i) & 0x8000) {
                if (i == VK_LBUTTON || i == VK_RBUTTON || i == VK_MBUTTON || i == VK_XBUTTON1 || i == VK_XBUTTON2 || i == VK_RETURN) {
                    continue;
                }

                if (i == VK_ESCAPE) {
                    clearScreen(); printLogo();
                    setColor(warningColor); std::cout << "  Keybind change cancelled." << std::endl;
                    resetColor();
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    hideCursor();
                    return;
                }

                SaveKeybind(i);
                clearScreen(); printLogo();
                setColor(successColor); std::cout << "  [SUCCESS] New keybind set to: ";
                setColor(glowColor); std::cout << GetKeyName(i) << std::endl;
                resetColor();
                std::this_thread::sleep_for(std::chrono::seconds(3));
                hideCursor();
                return;
            }
        }
    }
}

std::string HttpGet(const std::string& server, const std::string& path) {
    HINTERNET hInternet = InternetOpenA(USER_AGENT, INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) return "";

    HINTERNET hConnect = InternetConnectA(hInternet, server.c_str(), INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) { InternetCloseHandle(hInternet); return ""; }

    HINTERNET hRequest = HttpOpenRequestA(hConnect, "GET", path.c_str(), NULL, NULL, NULL, INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
    if (!hRequest) { InternetCloseHandle(hConnect); InternetCloseHandle(hInternet); return ""; }

    if (!HttpSendRequestA(hRequest, NULL, 0, NULL, 0)) {
        InternetCloseHandle(hRequest); InternetCloseHandle(hConnect); InternetCloseHandle(hInternet); return "";
    }

    std::string response;
    char buffer[4096];
    DWORD bytesRead;
    while (InternetReadFile(hRequest, buffer, sizeof(buffer) - 1, &bytesRead) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        response += buffer;
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    return response;
}
// --- NETWORKING, INJECTION & UTILS ---
std::string HttpPost(const std::string& server, const std::string& path, const std::string& data) { HINTERNET hInternet = InternetOpenA(USER_AGENT, INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0); if (!hInternet) return ""; HINTERNET hConnect = InternetConnectA(hInternet, server.c_str(), INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0); if (!hConnect) { InternetCloseHandle(hInternet); return ""; } const char* acceptTypes[] = { "application/json", NULL }; HINTERNET hRequest = HttpOpenRequestA(hConnect, "POST", path.c_str(), NULL, NULL, acceptTypes, INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0); if (!hRequest) { InternetCloseHandle(hConnect); InternetCloseHandle(hInternet); return ""; } const char* headers = "Content-Type: application/json\r\n"; if (!HttpSendRequestA(hRequest, headers, strlen(headers), (LPVOID)data.c_str(), data.length())) { InternetCloseHandle(hRequest); InternetCloseHandle(hConnect); InternetCloseHandle(hInternet); return ""; } std::string response; char buffer[4096]; DWORD bytesRead; while (InternetReadFile(hRequest, buffer, sizeof(buffer) - 1, &bytesRead) && bytesRead > 0) { buffer[bytesRead] = '\0'; response += buffer; } InternetCloseHandle(hRequest); InternetCloseHandle(hConnect); InternetCloseHandle(hInternet); return response; }

std::string getJsonValue(const std::string& json, const std::string& key) { size_t pos = json.find("\"" + key + "\""); if (pos == std::string::npos) return ""; pos = json.find(":", pos); if (pos == std::string::npos) return ""; pos = json.find("\"", pos); if (pos == std::string::npos) return ""; size_t end = json.find("\"", pos + 1); if (end == std::string::npos) return ""; return json.substr(pos + 1, end - pos - 1); }

int getJsonIntValue(const std::string& json, const std::string& key) {
    std::string key_search = "\"" + key + "\":";
    size_t key_pos = json.find(key_search);
    if (key_pos == std::string::npos) {
        return -1; // Key not found
    }

    size_t value_start = key_pos + key_search.length();

    size_t value_end_comma = json.find(',', value_start);
    size_t value_end_brace = json.find('}', value_start);

    // Take the first delimiter that appears
    size_t value_end = std::min(value_end_comma, value_end_brace);

    if (value_end == std::string::npos) {
        return -1; // No valid end delimiter found
    }

    std::string num_str = json.substr(value_start, value_end - value_start);

    // Trim whitespace from the extracted string
    const char* whitespace = " \t\n\r\f\v";
    size_t first = num_str.find_first_not_of(whitespace);
    if (std::string::npos == first) {
        return -1; // String is only whitespace
    }
    size_t last = num_str.find_last_not_of(whitespace);
    num_str = num_str.substr(first, (last - first + 1));

    try {
        return std::stoi(num_str);
    }
    catch (const std::exception&) {
        return -1; // Conversion to int failed
    }
}

bool parseColorArray(const std::string& json, const std::string& key, int& r, int& g, int& b) {
    std::string key_search = "\"" + key + "\":";
    size_t pos = json.find(key_search);
    if (pos == std::string::npos) return false;

    pos = json.find('[', pos);
    if (pos == std::string::npos) return false;

    size_t end_pos = json.find(']', pos);
    if (end_pos == std::string::npos) return false;

    std::string arr_str = json.substr(pos + 1, end_pos - pos - 1);
    std::stringstream ss(arr_str);
    char separator;

    ss >> r >> separator >> g >> separator >> b;

    return !ss.fail();
}
void launchGame() { ShellExecuteA(nullptr, "open", "steam://rungameid/2524890", nullptr, nullptr, SW_SHOWNORMAL); }
bool isRunningAsAdmin() { BOOL isAdmin = FALSE; SID_IDENTIFIER_AUTHORITY NtAuthority = SECURITY_NT_AUTHORITY; PSID AdministratorsGroup; if (AllocateAndInitializeSid(&NtAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &AdministratorsGroup)) { if (!CheckTokenMembership(NULL, AdministratorsGroup, &isAdmin)) { isAdmin = FALSE; } FreeSid(AdministratorsGroup); } return isAdmin; }
void relaunchAsAdmin() { wchar_t szPath[MAX_PATH]; if (GetModuleFileNameW(NULL, szPath, ARRAYSIZE(szPath))) { SHELLEXECUTEINFOW sei = { sizeof(sei) }; sei.lpVerb = L"runas"; sei.lpFile = szPath; sei.hwnd = NULL; sei.nShow = SW_SHOWNORMAL; if (!ShellExecuteExW(&sei)) { DWORD dwError = GetLastError(); if (dwError == ERROR_CANCELLED) { MessageBoxA(NULL, "This program requires administrator privileges to continue.", "Permission Denied", MB_OK | MB_ICONERROR); } } } }
std::string getTemporaryDllPath() { char tempPathBuffer[MAX_PATH]; char tempFileBuffer[MAX_PATH]; GetTempPathA(MAX_PATH, tempPathBuffer); GetTempFileNameA(tempPathBuffer, "NVA", 0, tempFileBuffer); return std::string(tempFileBuffer); }
bool injectDLL(const char* processName, const char* dllPath) { HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (hSnapshot == INVALID_HANDLE_VALUE) return false; PROCESSENTRY32 pe{ sizeof(pe) }; DWORD processId = 0; if (Process32First(hSnapshot, &pe)) { do { if (_stricmp(pe.szExeFile, processName) == 0) { processId = pe.th32ProcessID; break; } } while (Process32Next(hSnapshot, &pe)); } CloseHandle(hSnapshot); if (processId == 0) return false; HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId); if (!hProcess) return false; LPVOID pDllPath = VirtualAllocEx(hProcess, nullptr, strlen(dllPath) + 1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); if (!pDllPath) { CloseHandle(hProcess); return false; } if (!WriteProcessMemory(hProcess, pDllPath, dllPath, strlen(dllPath) + 1, nullptr)) { VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE); CloseHandle(hProcess); return false; } HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("Kernel32.dll"), "LoadLibraryA"), pDllPath, 0, nullptr); if (hThread) { WaitForSingleObject(hThread, INFINITE); CloseHandle(hThread); } VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE); CloseHandle(hProcess); return hThread != NULL; }

bool downloadFileWithToken(const std::string& server, const std::string& path, const std::string& savePath, const std::string& token, std::string& errorMsg) {
    HINTERNET hInternet = InternetOpenA(USER_AGENT, INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) {
        errorMsg = "Failed to initialize WinINet.";
        return false;
    }

    HINTERNET hConnect = InternetConnectA(hInternet, server.c_str(), INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        errorMsg = "Failed to connect to server. Error: " + std::to_string(GetLastError());
        InternetCloseHandle(hInternet);
        return false;
    }

    HINTERNET hRequest = HttpOpenRequestA(hConnect, "GET", path.c_str(), NULL, NULL, NULL, INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
    if (!hRequest) {
        errorMsg = "Failed to open request. Error: " + std::to_string(GetLastError());
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }

    std::string headers = "X-Download-Token: " + token;
    if (!HttpAddRequestHeadersA(hRequest, headers.c_str(), headers.length(), HTTP_ADDREQ_FLAG_ADD)) {
        errorMsg = "Failed to add request headers. Error: " + std::to_string(GetLastError());
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }

    if (!HttpSendRequestA(hRequest, NULL, 0, NULL, 0)) {
        errorMsg = "Failed to send request. Error: " + std::to_string(GetLastError());
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }

    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    if (!HttpQueryInfoA(hRequest, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &statusCode, &statusCodeSize, NULL) || statusCode != 200) {
        errorMsg = "Server returned non-200 status code: " + std::to_string(statusCode);
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }

    HANDLE hFile = CreateFileA(savePath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        errorMsg = "Could not create temporary file. Error: " + std::to_string(GetLastError());
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }

    char buffer[4096];
    DWORD bytesRead;
    while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        DWORD bytesWritten;
        WriteFile(hFile, buffer, bytesRead, &bytesWritten, NULL);
    }

    CloseHandle(hFile);
    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    return true;
}

void downloadAndInject(const std::string& token) {
    clearScreen(); printLogo();
    std::string tempDllPath = getTemporaryDllPath();
    if (tempDllPath.empty()) {
        setColor(errorColor); std::cout << "  [ERROR] Could not create a temporary file path." << std::endl;
        resetColor(); std::this_thread::sleep_for(std::chrono::seconds(4)); return;
    }

    saveCursorPosition();
    for (int i = 0; i <= 30; ++i) {
        printProgressBar(i / 100.0f, "Downloading latest client files...");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::string downloadError;
    std::cout << std::endl << std::endl;

    if (!downloadFileWithToken(SERVER_HOST, "/api/download_dll", tempDllPath, token, downloadError)) {
        setColor(errorColor); std::cout << "  [ERROR] Failed to download client." << std::endl;
        setColor(mutedColor); std::cout << "  Reason: " << downloadError << std::endl;
        resetColor();
        DeleteFileA(tempDllPath.c_str());
        std::this_thread::sleep_for(std::chrono::seconds(10)); return;
    }

    for (int i = 31; i <= 60; ++i) {
        printProgressBar(i / 100.0f, "Searching for game process...");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (!injectDLL(PROCESS, tempDllPath.c_str())) {
        std::cout << std::endl << std::endl;
        setColor(warningColor); std::cout << "  [NOTE] Game not running. Attempting to launch via Steam..." << std::endl;
        resetColor(); launchGame(); saveCursorPosition();
        int attempts = 0;
        while (!injectDLL(PROCESS, tempDllPath.c_str()) && attempts < 15) {
            printProgressBar(0.6f + (0.4f * ((attempts + 1) / 15.0f)), "Waiting for game process (" + std::to_string(attempts + 1) + "/15)...");
            std::this_thread::sleep_for(std::chrono::seconds(2)); attempts++;
        }
        if (attempts >= 15) {
            std::cout << std::endl << std::endl;
            setColor(errorColor); std::cout << "  [ERROR] Game launch timeout! Start the game manually and retry." << std::endl;
            resetColor(); DeleteFileA(tempDllPath.c_str());
            std::this_thread::sleep_for(std::chrono::seconds(5)); return;
        }
    }

    clearScreen(); printLogo();
    setColor(successColor); std::cout << "  [SUCCESS] Nova Client injected successfully!" << std::endl;
    setColor(mutedColor); std::cout << "  Have fun! This window will close automatically." << std::endl;
    resetColor(); DeleteFileA(tempDllPath.c_str());
    std::this_thread::sleep_for(std::chrono::seconds(5)); exit(0);
}

// --- THEME UPDATE LOGIC ---
void CheckForDefaultThemeUpdate() {
    DWORD localVersion = LoadAppliedThemeVersion();
    std::string response = HttpGet(SERVER_HOST, "/api/default_theme");

    if (response.empty()) {
        return; // Silently fail if no response
    }

    int serverVersionInt = getJsonIntValue(response, "version");
    if (serverVersionInt < 0) { // Use < 0 to catch -1 error code
        return; // Silently fail if version can't be parsed
    }
    DWORD serverVersion = static_cast<DWORD>(serverVersionInt);

    if (serverVersion > localVersion) {
        int glow_r, glow_g, glow_b;
        int theme_r, theme_g, theme_b;
        int deco_r, deco_g, deco_b;

        bool success = parseColorArray(response, "glow", glow_r, glow_g, glow_b) &&
            parseColorArray(response, "theme", theme_r, theme_g, theme_b) &&
            parseColorArray(response, "deco", deco_r, deco_g, deco_b);

        if (success) {
            const float newGlow[4] = { glow_r / 255.0f, glow_g / 255.0f, glow_b / 255.0f, 1.0f };
            const float newTheme[4] = { theme_r / 255.0f, theme_g / 255.0f, theme_b / 255.0f, 1.0f };
            const float newDeco[4] = { deco_r / 255.0f, deco_g / 255.0f, deco_b / 255.0f, 1.0f };

            // Update the global colors used for the loader's UI
            glowColor = Color(glow_r, glow_g, glow_b);
            themeColor = Color(theme_r, theme_g, theme_b);
            decorationColor = Color(deco_r, deco_g, deco_b);

            // Save the new theme to the registry as "Default"
            SaveNamedTheme("Default", newGlow, newTheme, newDeco);
            SaveDefaultThemeName("Default"); // Ensure "Default" is the active default
            SaveAppliedThemeVersion(serverVersion);

            setColor(successColor);
            std::cout << "  [THEME] Updated default theme to version " << serverVersion << "." << std::endl;
            resetColor();
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        // else, silently fail if color parsing fails
    }
    // else, silently do nothing if version is not newer
}


// --- MAIN APPLICATION FLOW ---
int main() {
    if (!isRunningAsAdmin()) {
        relaunchAsAdmin();
        return 0;
    }

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0; GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleTitleA("Nova Client Loader");

    // --- CORRECTED LOGIC FLOW ---

    // 1. First, ensure a "Default" theme entry exists in the registry.
    SetupDefaultTheme();

    // 2. Load whatever the user has set as their default theme. This is our baseline.
    std::string defaultThemeName = LoadDefaultThemeName();
    if (!LoadNamedTheme(defaultThemeName, glowColor, themeColor, decorationColor)) {
        // If loading fails, fall back to the "Default" theme from registry.
        LoadNamedTheme("Default", glowColor, themeColor, decorationColor);
    }

    // 3. Now, check for a remote update. This will silently update the theme if a new one is available.
    CheckForDefaultThemeUpdate();

    // --- END OF CORRECTED LOGIC FLOW ---

    if (LoadKeybind() == 0) {
        SaveKeybind(VK_RCONTROL);
    }

    clearScreen(); hideCursor(); printLogo();
    std::string username, password;
    bool autoLogin = LoadLoginInfo(username, password);

    if (!autoLogin) {
        showCursor();
        setColor(decorationColor); std::cout << "  Username: "; resetColor(); std::getline(std::cin, username);
        setColor(decorationColor); std::cout << "  Password: "; resetColor(); std::getline(std::cin, password);
        std::cout << std::endl; hideCursor();
    }
    else {
        setColor(themeColor); std::cout << "  Welcome back, ";
        setColor(glowColor); std::cout << username << "!" << std::endl << std::endl;
    }

    clearScreen(); printLogo(); saveCursorPosition();
    for (int i = 0; i <= 100; ++i) {
        std::string status = "Contacting authentication server...";
        if (i > 30) status = "Verifying credentials...";
        if (i > 70) status = "Finalizing session...";
        printProgressBar(i / 100.0f, status);
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }
    std::cout << std::endl << std::endl;

    std::ostringstream postData;
    postData << "{\"username\":\"" << username << "\",\"password\":\"" << password << "\",\"version\":\"" << LOADER_VERSION << "\"}";

    std::string response = HttpPost(SERVER_HOST, "/login/loader", postData.str());
    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::string subType, subExpiry, downloadToken;

    clearScreen(); printLogo();

    if (response.empty() || getJsonValue(response, "status") != "success" || (downloadToken = getJsonValue(response, "download_token")).empty()) {
        if (autoLogin) {
            setColor(errorColor);
            std::string errorMsg = getJsonValue(response, "message");
            if (downloadToken.empty() && errorMsg.empty() && getJsonValue(response, "status") == "success") {
                errorMsg = "Login was successful but failed to receive a download token.";
            }
            else if (errorMsg.empty()) {
                errorMsg = "Auto-login failed. Your credentials may be invalid or expired.";
            }
            std::cout << "  [LOGIN FAILED] " << errorMsg << std::endl << std::endl; resetColor();
            setColor(mutedColor); std::cout << "  What would you like to do?" << std::endl << std::endl;
            setColor(themeColor); std::cout << "  [1] "; resetColor(); std::cout << "Logout & Exit (clears saved login)" << std::endl;
            setColor(themeColor); std::cout << "  [2] "; resetColor(); std::cout << "Close Loader" << std::endl << std::endl;
            setColor(glowColor); std::cout << "  > "; resetColor();
            showCursor(); char choice; std::cin >> choice; hideCursor();
            if (choice == '1') {
                ClearLoginInfo(); clearScreen(); printLogo();
                setColor(successColor); std::cout << "  [INFO] Saved login information cleared. Please restart." << std::endl;
                resetColor(); std::this_thread::sleep_for(std::chrono::seconds(3)); return 0;
            }
            else { return 0; }
        }
        else {
            setColor(errorColor);
            std::string errorMsg = getJsonValue(response, "message");
            if (errorMsg.empty()) errorMsg = "Authentication failed! Please check credentials.";
            std::cout << "  [ERROR] " << errorMsg << std::endl;
            std::string note = getJsonValue(response, "note");
            if (!note.empty()) { setColor(warningColor); std::cout << "  [NOTE] " << note << std::endl; }
            resetColor(); std::this_thread::sleep_for(std::chrono::seconds(5)); return 1;
        }
    }

    setColor(successColor); std::cout << "  [SUCCESS] Authentication complete!" << std::endl << std::endl;
    resetColor(); SaveLoginInfo(username, password);
    subType = getJsonValue(response, "sub_type");
    subExpiry = getJsonValue(response, "sub_expiry");
    std::this_thread::sleep_for(std::chrono::seconds(2));

    while (true) {
        clearScreen(); hideCursor(); printLogo();
        setColor(mutedColor); std::cout << "  Welcome, "; setColor(glowColor); std::cout << username << "." << std::endl;
        setColor(mutedColor); std::cout << "  Subscription: "; setColor(glowColor); std::cout << subType << std::endl;
        setColor(mutedColor); std::cout << "  Expires: "; setColor(glowColor); std::cout << subExpiry << std::endl << std::endl;
        setColor(themeColor); std::cout << "  [1] "; resetColor(); std::cout << "Inject Nova Client" << std::endl;
        setColor(themeColor); std::cout << "  [2] "; resetColor(); std::cout << "Configure Theme" << std::endl;
        setColor(themeColor); std::cout << "  [3] "; resetColor(); std::cout << "Set Menu Keybind" << std::endl;
        setColor(themeColor); std::cout << "  [4] "; resetColor(); std::cout << "Logout & Exit" << std::endl;
        setColor(themeColor); std::cout << "  [5] "; resetColor(); std::cout << "Close Loader" << std::endl << std::endl;
        setColor(glowColor); std::cout << "  > "; resetColor();

        showCursor(); char choice; std::cin >> choice;
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n'); hideCursor();

        if (choice == '1') {
            downloadAndInject(downloadToken);
        }
        else if (choice == '2') {
            handleThemeConfiguration();
        }
        else if (choice == '3') {
            handleKeybindConfiguration();
        }
        else if (choice == '4') {
            ClearLoginInfo(); clearScreen(); printLogo();
            setColor(successColor); std::cout << "  [INFO] Logged out successfully. Goodbye!" << std::endl;
            resetColor(); std::this_thread::sleep_for(std::chrono::seconds(3)); return 0;
        }
        else if (choice == '5') {
            clearScreen(); printLogo();
            setColor(glowColor); std::cout << "  Goodbye!" << std::endl;
            resetColor(); std::this_thread::sleep_for(std::chrono::seconds(2)); return 0;
        }
    }

    return 0;
}