#include "Font/Byte.hpp"
#include "Font/FontAwesome.hpp"
#include "Snowflake.hpp"
#include <Obfusheader.hpp>
#include <string>
#include <vector>
#include <map>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <winreg.h>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <time.h>
#include "Theme.hpp"
#include "../Game/WeaponData.h"
#include <sstream>
#include <thread>
#define MAX_KIT_SLOTS 15
#include <atomic> 
#include <memory> 
#include <iomanip> // For std::put_time

namespace PixelTime {
    namespace Features {
        namespace ESP {
            void Render();
        }
    }
}
namespace stdvoid
{
    extern std::string username;
    extern std::string subscriptionType;
    extern std::string subscriptionExpiry;
    extern std::string chatUsername;
    extern std::string sessionToken;

}

namespace Security {
    void ClearCredentialsFromRegistry();
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp)
    {
        size_t realsize = size * nmemb;
        std::string* response = static_cast<std::string*>(userp);
        response->append(static_cast<char*>(contents), realsize);
        return realsize;
    }
}

// --- NEW ENUMS FOR RESTRUCTURED UI ---
enum MainCategory {
    C_WEBSOCKET,
    C_GAMEPLAY,
    C_MISC,
    C_SETTINGS
};

enum WebsocketSubCategory {
    S_MAIN, S_ACCOUNT, S_PROFILE, S_WEAPONS, S_CLANS, S_MISC_RANDOM
};

enum GameplaySubCategory {
    S_SPOOFER, S_MODS
};

enum MiscSubCategory {
    S_GIFTING, S_WEBSOCKET_CMD, S_MORE
};

enum SettingsSubCategory {
    S_ACCOUNT_INFO, S_THEME, S_EFFECTS
};


namespace BackgroundEffects {
    
    struct NexusParticle { ImVec2 pos; ImVec2 velocity; };
    
    static std::vector<NexusParticle> nexusParticles;
}

void AddRectGradientBorder(ImDrawList * draw_list, const ImVec2 & p_min, const ImVec2 & p_max, ImU32 col1, ImU32 col2, float rounding, float thickness)
{
    if ((col1 & IM_COL32_A_MASK) == 0 && (col2 & IM_COL32_A_MASK) == 0)
        return;
    draw_list->PathClear();
    draw_list->PathArcTo(ImVec2(p_min.x + rounding, p_min.y + rounding), rounding, IM_PI, IM_PI * 1.5f, 16);
    draw_list->PathArcTo(ImVec2(p_max.x - rounding, p_min.y + rounding), rounding, IM_PI * 1.5f, IM_PI * 2.0f, 16);
    draw_list->PathArcTo(ImVec2(p_max.x - rounding, p_max.y - rounding), rounding, 0.0f, IM_PI * 0.5f, 16);
    draw_list->PathArcTo(ImVec2(p_min.x + rounding, p_max.y - rounding), rounding, IM_PI * 0.5f, IM_PI, 16);
    draw_list->PathStroke(col1, ImDrawFlags_Closed, thickness);
    const ImVector<ImVec2>& path = draw_list->_Path;
    if (path.empty()) return;
    float total_length = 0.0f;
    for (int i = 0; i < path.Size - 1; ++i) {
        ImVec2 diff = ImVec2(path[i + 1].x - path[i].x, path[i + 1].y - path[i].y);
        total_length += ImSqrt(diff.x * diff.x + diff.y * diff.y);
    }
    ImVec2 last_diff = ImVec2(path[path.Size - 1].x - path[0].x, path[path.Size - 1].y - path[0].y);
    total_length += ImSqrt(last_diff.x * last_diff.x, last_diff.y * last_diff.y);
    if (total_length <= 0.0f) return;
    const int num_segments = path.Size;
    draw_list->PrimReserve(num_segments * 6, (num_segments + 1) * 2);
    ImVec4 c1 = ImGui::ColorConvertU32ToFloat4(col1);
    ImVec4 c2 = ImGui::ColorConvertU32ToFloat4(col2);
    float current_length = 0.0f;
    for (int i = 0; i < num_segments; ++i)
    {
        const ImVec2& p1 = path[i];
        const ImVec2& p2 = path[(i + 1) % num_segments];
        ImVec2 segment_diff = ImVec2(p2.x - p1.x, p2.y - p1.y);
        float segment_length = ImSqrt(segment_diff.x * segment_diff.x, segment_diff.y * segment_diff.y);
        float t1 = current_length / total_length;
        float t2 = (current_length + segment_length) / total_length;
        ImVec4 color1 = ImVec4(ImLerp(c1.x, c2.x, t1), ImLerp(c1.y, c2.y, t1), ImLerp(c1.z, c2.z, t1), ImLerp(c1.w, c2.w, t1));
        ImVec4 Color = ImVec4(ImLerp(c1.x, c2.x, t2), ImLerp(c1.y, c2.y, t2), ImLerp(c1.z, c2.z, t2), ImLerp(c1.w, c2.w, t2));
        ImU32 col_p1 = ImGui::ColorConvertFloat4ToU32(color1);
        ImU32 col_p2 = ImGui::ColorConvertFloat4ToU32(Color);
        ImVec2 normal = segment_diff;
        if (segment_length > 0.0f) { normal.x /= segment_length; normal.y /= segment_length; }
        ImVec2 temp = normal;
        normal.x = -temp.y;
        normal.y = temp.x;
        const float half_thickness = thickness * 0.5f;
        ImVec2 scaled_normal = ImVec2(normal.x * half_thickness, normal.y * half_thickness);
        ImVec2 v1_outer = ImVec2(p1.x + scaled_normal.x, p1.y + scaled_normal.y);
        ImVec2 v1_inner = ImVec2(p1.x - scaled_normal.x, p1.y - scaled_normal.y);
        ImVec2 v2_outer = ImVec2(p2.x + scaled_normal.x, p2.y + scaled_normal.y);
        ImVec2 v2_inner = ImVec2(p2.x - scaled_normal.x, p2.y - scaled_normal.y);
        draw_list->PrimWriteVtx(v1_inner, draw_list->_Data->TexUvWhitePixel, col_p1);
        draw_list->PrimWriteVtx(v2_inner, draw_list->_Data->TexUvWhitePixel, col_p2);
        draw_list->PrimWriteVtx(v2_outer, draw_list->_Data->TexUvWhitePixel, col_p2);
        draw_list->PrimWriteVtx(v1_inner, draw_list->_Data->TexUvWhitePixel, col_p1);
        draw_list->PrimWriteVtx(v2_outer, draw_list->_Data->TexUvWhitePixel, col_p2);
        draw_list->PrimWriteVtx(v1_outer, draw_list->_Data->TexUvWhitePixel, col_p1);
        current_length += segment_length;
    }
}

namespace ConfigManager {
    const wchar_t* THEME_REG_PATH = L"Software\\Void Team\\Nova\\Theme";
    const wchar_t* DEFAULTS_REG_PATH = L"Software\\Void Team\\Nova\\Defaults";
    const wchar_t* GIFTING_REG_PATH = L"Software\\Void Team\\Nova\\GiftingPresets";
    const wchar_t* KIT_REG_PATH = L"Software\\Void Team\\Nova\\KitPresets";

    void SetColorValue(HKEY hKey, const ImVec4& color, const std::wstring& value_prefix) { if (!hKey) return; DWORD r = *reinterpret_cast<const DWORD*>(&color.x); DWORD g = *reinterpret_cast<const DWORD*>(&color.y); DWORD b = *reinterpret_cast<const DWORD*>(&color.z); DWORD a = *reinterpret_cast<const DWORD*>(&color.w); RegSetValueExW(hKey, (value_prefix + L"_R").c_str(), 0, REG_DWORD, (const BYTE*)&r, sizeof(DWORD)); RegSetValueExW(hKey, (value_prefix + L"_G").c_str(), 0, REG_DWORD, (const BYTE*)&g, sizeof(DWORD)); RegSetValueExW(hKey, (value_prefix + L"_B").c_str(), 0, REG_DWORD, (const BYTE*)&b, sizeof(DWORD)); RegSetValueExW(hKey, (value_prefix + L"_A").c_str(), 0, REG_DWORD, (const BYTE*)&a, sizeof(DWORD)); }
    bool GetColorValue(HKEY hKey, ImVec4& color, const std::wstring& value_prefix) { if (!hKey) return false; DWORD r, g, b, a; DWORD size = sizeof(DWORD); bool success = true; success &= RegQueryValueExW(hKey, (value_prefix + L"_R").c_str(), nullptr, nullptr, (LPBYTE)&r, &size) == ERROR_SUCCESS; success &= RegQueryValueExW(hKey, (value_prefix + L"_G").c_str(), nullptr, nullptr, (LPBYTE)&g, &size) == ERROR_SUCCESS; success &= RegQueryValueExW(hKey, (value_prefix + L"_B").c_str(), nullptr, nullptr, (LPBYTE)&b, &size) == ERROR_SUCCESS; success &= RegQueryValueExW(hKey, (value_prefix + L"_A").c_str(), nullptr, nullptr, (LPBYTE)&a, &size) == ERROR_SUCCESS; if (success) { color.x = *reinterpret_cast<float*>(&r); color.y = *reinterpret_cast<float*>(&g); color.z = *reinterpret_cast<float*>(&b); color.w = *reinterpret_cast<float*>(&a); } return success; }

    void SaveNamedTheme(const std::string& name, const ImVec4& glowColor, const ImVec4& themeColor, const ImVec4& decorationColor) { if (name.empty()) return; HKEY hKey; if (RegCreateKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); SetColorValue(hKey, glowColor, w_name + L"_Glow"); SetColorValue(hKey, themeColor, w_name + L"_Theme"); SetColorValue(hKey, decorationColor, w_name + L"_Deco"); RegCloseKey(hKey); } }
    bool LoadNamedTheme(const std::string& name, ImVec4& glowColor, ImVec4& themeColor, ImVec4& decorationColor) { if (name.empty()) return false; HKEY hKey; bool success = false; if (RegOpenKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); if (GetColorValue(hKey, glowColor, w_name + L"_Glow") && GetColorValue(hKey, themeColor, w_name + L"_Theme") && GetColorValue(hKey, decorationColor, w_name + L"_Deco")) { success = true; } RegCloseKey(hKey); } return success; }

    std::vector<std::string> ListThemes() { std::vector<std::string> themes; HKEY hKey; if (RegOpenKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, KEY_READ, &hKey) == ERROR_SUCCESS) { wchar_t valueName[256]; DWORD valueNameSize = 256; DWORD index = 0; while (RegEnumValueW(hKey, index++, valueName, &valueNameSize, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) { std::wstring w_valueName(valueName); size_t pos = w_valueName.find(L"_Glow_R"); if (pos != std::wstring::npos) { std::wstring themeWName = w_valueName.substr(0, pos); std::string themeName(themeWName.begin(), themeWName.end()); if (std::find(themes.begin(), themes.end(), themeName) == themes.end()) { themes.push_back(themeName); } } valueNameSize = 256; } RegCloseKey(hKey); } return themes; }
    void DeleteNamedTheme(const std::string& name) { if (name.empty()) return; HKEY hKey; if (RegOpenKeyExW(HKEY_CURRENT_USER, THEME_REG_PATH, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); RegDeleteValueW(hKey, (w_name + L"_Glow_R").c_str()); RegDeleteValueW(hKey, (w_name + L"_Glow_G").c_str()); RegDeleteValueW(hKey, (w_name + L"_Glow_B").c_str()); RegDeleteValueW(hKey, (w_name + L"_Glow_A").c_str()); RegDeleteValueW(hKey, (w_name + L"_Theme_R").c_str()); RegDeleteValueW(hKey, (w_name + L"_Theme_G").c_str()); RegDeleteValueW(hKey, (w_name + L"_Theme_B").c_str()); RegDeleteValueW(hKey, (w_name + L"_Theme_A").c_str()); RegDeleteValueW(hKey, (w_name + L"_Deco_R").c_str()); RegDeleteValueW(hKey, (w_name + L"_Deco_G").c_str()); RegDeleteValueW(hKey, (w_name + L"_Deco_B").c_str()); RegDeleteValueW(hKey, (w_name + L"_Deco_A").c_str()); RegCloseKey(hKey); } }

    void SaveGiftingPreset(const std::string& name, const std::string& data) { if (name.empty()) return; HKEY hKey; if (RegCreateKeyExW(HKEY_CURRENT_USER, GIFTING_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); std::wstring w_data(data.begin(), data.end()); RegSetValueExW(hKey, w_name.c_str(), 0, REG_SZ, (const BYTE*)w_data.c_str(), (DWORD)(w_data.length() + 1) * sizeof(wchar_t)); RegCloseKey(hKey); } }
    std::string LoadGiftingPreset(const std::string& name) { if (name.empty()) return ""; HKEY hKey; std::string data; if (RegOpenKeyExW(HKEY_CURRENT_USER, GIFTING_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); wchar_t buffer[100000]; DWORD bufferSize = sizeof(buffer); if (RegQueryValueExW(hKey, w_name.c_str(), nullptr, nullptr, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) { std::wstring w_data(buffer); data = std::string(w_data.begin(), w_data.end()); } RegCloseKey(hKey); } return data; }
    std::vector<std::string> ListGiftingPresets() { std::vector<std::string> presets; HKEY hKey; if (RegOpenKeyExW(HKEY_CURRENT_USER, GIFTING_REG_PATH, 0, KEY_READ, &hKey) == ERROR_SUCCESS) { wchar_t valueName[256]; DWORD valueNameSize = 256; DWORD index = 0; while (RegEnumValueW(hKey, index++, valueName, &valueNameSize, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) { std::wstring w_valueName(valueName); presets.push_back(std::string(w_valueName.begin(), w_valueName.end())); valueNameSize = 256; } RegCloseKey(hKey); } return presets; }
    void DeleteGiftingPreset(const std::string& name) { if (name.empty()) return; HKEY hKey; if (RegOpenKeyExW(HKEY_CURRENT_USER, GIFTING_REG_PATH, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); RegDeleteValueW(hKey, w_name.c_str()); RegCloseKey(hKey); } }

    void SaveDefaultEffect(int effectIndex) { HKEY hKey; if (RegCreateKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) { RegSetValueExW(hKey, L"DefaultIndex", 0, REG_DWORD, (const BYTE*)&effectIndex, sizeof(DWORD)); RegCloseKey(hKey); } }
    int LoadDefaultEffect() { int effectIndex = 0; HKEY hKey; if (RegOpenKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) { DWORD size = sizeof(DWORD); RegQueryValueExW(hKey, L"DefaultIndex", nullptr, nullptr, (LPBYTE)&effectIndex, &size); RegCloseKey(hKey); } return effectIndex; }
    void SaveDefaultTheme(const std::string& name) { HKEY hKey; if (RegCreateKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) { std::wstring w_name(name.begin(), name.end()); RegSetValueExW(hKey, L"DefaultThemeName", 0, REG_SZ, (const BYTE*)w_name.c_str(), (DWORD)(w_name.length() + 1) * sizeof(wchar_t)); RegCloseKey(hKey); } }
    std::string LoadDefaultTheme() { std::string themeName = "Default"; HKEY hKey; if (RegOpenKeyExW(HKEY_CURRENT_USER, DEFAULTS_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) { wchar_t buffer[256]; DWORD bufferSize = sizeof(buffer); if (RegQueryValueExW(hKey, L"DefaultThemeName", nullptr, nullptr, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) { std::wstring w_name(buffer); themeName = std::string(w_name.begin(), w_name.end()); } RegCloseKey(hKey); } return themeName; }

    void SaveKitPreset(const std::string& name, const std::vector<Variables::KitItem>& kitItems) {
        if (name.empty()) return;
        HKEY hKey;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, KIT_REG_PATH, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
            std::wstring w_name(name.begin(), name.end());
            std::string data;

            // Save number of slots first
            data = std::to_string(kitItems.size()) + "|";

            for (int i = 0; i < kitItems.size(); i++) {
                data += std::to_string(kitItems[i].type) + "|";
                data += std::to_string(kitItems[i].selectedIndex) + "|";
                data += std::string(kitItems[i].nameBuffer);
                if (i < kitItems.size() - 1) data += ";";
            }

            std::wstring w_data(data.begin(), data.end());
            RegSetValueExW(hKey, w_name.c_str(), 0, REG_SZ, (const BYTE*)w_data.c_str(), (DWORD)(w_data.length() + 1) * sizeof(wchar_t));
            RegCloseKey(hKey);
        }
    }

    bool LoadKitPreset(const std::string& name, std::vector<Variables::KitItem>& kitItems) {
        if (name.empty()) return false;
        HKEY hKey;
        bool success = false;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, KIT_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS) {
            std::wstring w_name(name.begin(), name.end());
            wchar_t buffer[10000];
            DWORD bufferSize = sizeof(buffer);
            if (RegQueryValueExW(hKey, w_name.c_str(), nullptr, nullptr, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) {
                std::wstring w_data(buffer);
                std::string data(w_data.begin(), w_data.end());

                // Parse slot count first
                size_t firstPipe = data.find('|');
                if (firstPipe != std::string::npos) {
                    try {
                        int slotCount = std::stoi(data.substr(0, firstPipe));
                        slotCount = ImClamp(slotCount, 1, MAX_KIT_SLOTS);

                        kitItems.clear();
                        kitItems.resize(slotCount);

                        size_t pos = firstPipe + 1;
                        int itemIndex = 0;

                        while (pos < data.length() && itemIndex < slotCount) {
                            size_t semicolonPos = data.find(';', pos);
                            if (semicolonPos == std::string::npos) semicolonPos = data.length();
                            std::string itemData = data.substr(pos, semicolonPos - pos);

                            size_t pipe1 = itemData.find('|');
                            size_t pipe2 = itemData.find('|', pipe1 + 1);

                            if (pipe1 != std::string::npos && pipe2 != std::string::npos) {
                                try {
                                    kitItems[itemIndex].type = std::stoi(itemData.substr(0, pipe1));
                                    kitItems[itemIndex].selectedIndex = std::stoi(itemData.substr(pipe1 + 1, pipe2 - pipe1 - 1));
                                    std::string nameStr = itemData.substr(pipe2 + 1);
                                    strncpy(kitItems[itemIndex].nameBuffer, nameStr.c_str(), sizeof(kitItems[itemIndex].nameBuffer) - 1);
                                    kitItems[itemIndex].nameBuffer[sizeof(kitItems[itemIndex].nameBuffer) - 1] = '\0';
                                }
                                catch (...) {}
                            }
                            itemIndex++;
                            pos = semicolonPos + 1;
                        }
                        success = true;
                    }
                    catch (...) {}
                }
            }
            RegCloseKey(hKey);
        }
        return success;
    }

    std::vector<std::string> ListKitPresets() {
        std::vector<std::string> presets;
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, KIT_REG_PATH, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            wchar_t valueName[256];
            DWORD valueNameSize = 256;
            DWORD index = 0;
            while (RegEnumValueW(hKey, index++, valueName, &valueNameSize, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                std::wstring w_valueName(valueName);
                presets.push_back(std::string(w_valueName.begin(), w_valueName.end()));
                valueNameSize = 256;
            }
            RegCloseKey(hKey);
        }
        return presets;
    }

    void DeleteKitPreset(const std::string& name) {
        if (name.empty()) return;
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, KIT_REG_PATH, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
            std::wstring w_name(name.begin(), name.end());
            RegDeleteValueW(hKey, w_name.c_str());
            RegCloseKey(hKey);
        }
    }
}

static float DimAlpha = 0.0f;
static float TargetDimAlpha = 0.8f;

template <typename T>
T Clamp(const T & value, const T & min, const T & max) { return value < min ? min : (value > max ? max : value); }
float Lerp(float a, float b, float t) { return a + t * (b - a); }

// --- NEW UI HELPER FUNCTIONS ---
namespace ImGui
{
    // Renders text with a HORIZONTAL gradient, character by character
    void RenderGradientText(const char* text, ImVec2 pos, ImU32 start_color, ImU32 end_color) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        const char* text_end = text + strlen(text);

        ImVec4 col_start_v4 = ImGui::ColorConvertU32ToFloat4(start_color);
        ImVec4 col_end_v4 = ImGui::ColorConvertU32ToFloat4(end_color);

        const float total_width = ImGui::CalcTextSize(text, text_end).x;
        if (total_width <= 0.0f) {
            draw_list->AddText(pos, start_color, text);
            return;
        }

        const char* p = text;
        float current_x_offset = 0.f;
        while (p < text_end) {
            unsigned int c;
            int c_len = ImTextCharFromUtf8(&c, p, text_end);
            if (c_len == 0) break;

            char single_char_buffer[5] = { 0 };
            memcpy(single_char_buffer, p, c_len);
            float char_width = ImGui::CalcTextSize(single_char_buffer).x;

            // Calculate the color at the center of the character
            float t = (current_x_offset + char_width * 0.5f) / total_width;
            ImVec4 char_color_v4 = ImLerp(col_start_v4, col_end_v4, t);
            ImU32 char_color = ImGui::ColorConvertFloat4ToU32(char_color_v4);

            draw_list->AddText(ImVec2(pos.x + current_x_offset, pos.y), char_color, single_char_buffer);

            current_x_offset += char_width;
            p += c_len;
        }
    }

    // Helper for Main Category headers
    void CategoryHeader(const char* label, const ImVec4& theme_color, float menu_alpha) {
        ImGui::PushFont(Fonts::Bold);

        ImVec2 pos = ImGui::GetCursorScreenPos();

        // Use invisible text for layout and cursor advancement
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 0, 0, 0));
        ImGui::Text(label);
        ImGui::PopStyleColor();

        // New gradient logic: Brighter start, less dark end
        ImU32 start_col = ImColor(ImMin(1.0f, theme_color.x * 1.3f), ImMin(1.0f, theme_color.y * 1.3f), ImMin(1.0f, theme_color.z * 1.3f), menu_alpha);
        ImU32 end_col = ImColor(theme_color.x * 0.7f, theme_color.y * 0.7f, theme_color.z * 0.7f, menu_alpha);
        ImGui::RenderGradientText(label, pos, start_col, end_col);

        ImGui::PopFont();
    }

    bool SubCategoryButton(const char* label, bool selected, ImVec4 theme_color) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
        float button_height = 25.0f;
        float indent = 5.f; // Indent for the dot

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.05f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.02f));
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.0f, 0.5f));

        ImU32 text_color;
        if (selected) {
            text_color = IM_COL32_WHITE; // Changed from theme_color to WHITE
        }
        else {
            text_color = IM_COL32(120, 120, 120, 255);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(text_color));

        if (selected) {
            draw_list->AddCircleFilled(ImVec2(cursor_pos.x + indent, cursor_pos.y + button_height * 0.5f), 3.f, ImColor(theme_color));
        }

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + indent + 10);
        bool clicked = ImGui::Button(label, ImVec2(ImGui::GetContentRegionAvail().x - (indent + 10), button_height));

        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(1);

        return clicked;
    }

    void RenderGradientTextCentered(const char* text, ImU32 start_color, ImU32 end_color) {
        ImGui::PushFont(Fonts::Large);
        ImGui::SetWindowFontScale(2.5f);
        ImVec2 text_size = ImGui::CalcTextSize(text);
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - text_size.x) * 0.5f);
        ImGui::SetCursorPosY((ImGui::GetWindowHeight() - text_size.y) * 0.5f);
        RenderGradientText(text, ImGui::GetCursorScreenPos(), start_color, end_color);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopFont();
    }
}
struct SnowParticle {
    ImVec2 pos;
    float size;
    float speed;
    float sway_speed;
    float sway_offset;
    float depth;
    float wind_resistance;
};

// Static vector
static std::vector<SnowParticle> snow_particles;
// Helper functions
inline void DrawDetailedSnowflake(ImDrawList* draw_list, ImVec2 center, float size, float rotation, ImVec4 color, int variant) {
    const int arms = 6;
    const float arm_length = size;
    ImU32 col = ImGui::ColorConvertFloat4ToU32(color);

    for (int i = 0; i < arms; i++) {
        float angle = rotation + (i * 3.14159f * 2.0f / arms);
        ImVec2 arm_end = ImVec2(
            center.x + cosf(angle) * arm_length,
            center.y + sinf(angle) * arm_length
        );

        // Main arm
        draw_list->AddLine(center, arm_end, col, size * 0.15f);

        // Side branches
        if (variant == 0 || variant == 2) {
            float branch_offset = 0.6f;
            float branch_angle = 0.5f;
            ImVec2 branch_base = ImVec2(
                center.x + cosf(angle) * arm_length * branch_offset,
                center.y + sinf(angle) * arm_length * branch_offset
            );

            ImVec2 branch_left = ImVec2(
                branch_base.x + cosf(angle + branch_angle) * arm_length * 0.3f,
                branch_base.y + sinf(angle + branch_angle) * arm_length * 0.3f
            );
            draw_list->AddLine(branch_base, branch_left, col, size * 0.1f);

            ImVec2 branch_right = ImVec2(
                branch_base.x + cosf(angle - branch_angle) * arm_length * 0.3f,
                branch_base.y + sinf(angle - branch_angle) * arm_length * 0.3f
            );
            draw_list->AddLine(branch_base, branch_right, col, size * 0.1f);
        }
    }

    draw_list->AddCircleFilled(center, size * 0.2f, col, 8);
}

inline void DrawMediumSnowflake(ImDrawList* draw_list, ImVec2 center, float size, float rotation, ImVec4 color) {
    ImU32 col = ImGui::ColorConvertFloat4ToU32(color);

    for (int i = 0; i < 4; i++) {
        float angle = rotation + (i * 3.14159f / 2.0f);
        ImVec2 arm_end = ImVec2(
            center.x + cosf(angle) * size,
            center.y + sinf(angle) * size
        );
        draw_list->AddLine(center, arm_end, col, size * 0.2f);
    }

    draw_list->AddCircleFilled(center, size * 0.25f, col, 6);
}

void Backend::DrawImGui(ID3D11DeviceContext * context, ID3D11RenderTargetView * targetview) const
{
    if (!context || !targetview) return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    PixelTime::Features::ESP::Render();

    static MainCategory main_cat = C_WEBSOCKET;
    static int sub_cat = S_MAIN;
    static float content_anim = 0.f;
    static MainCategory prev_main_cat = main_cat;
    static int prev_sub_cat = sub_cat;

    static bool ConsoleInitialized = false;
    static bool DelayComplete = false;
    static ImVec4 DecorationColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
    static bool configInitialized = false;
    static std::vector<std::string> configList;
    static int selectedConfigIndex = 0;
    static char configNameBuffer[128] = "";
    static int selectedEffect = 1; // Default to snowflakes
    static float window_rounding = 8.0f;
    static bool bEnableNexus = false;
    static bool bEnableSnowflakes = false;

    if (!configInitialized)
    {
        srand(static_cast<unsigned int>(time(nullptr)));
        struct DefaultTheme { const char* name; ImVec4 color; };
        const DefaultTheme defaultThemes[] = { { "Default",ImVec4(1.0f, 1.0f, 1.0f, 1.0f) },{ "Azure",ImVec4(0.0f, 0.5f, 1.0f, 1.0f) },{ "Emerald",ImVec4(0.3f, 0.8f, 0.4f, 1.0f) },{ "Amethyst",ImVec4(0.6f, 0.2f, 0.8f, 1.0f) },{ "Gold",ImVec4(1.0f, 0.84f, 0.0f, 1.0f) },{ "Magenta",ImVec4(1.0f, 0.0f, 1.0f, 1.0f) },{ "Cyan",ImVec4(0.0f, 1.0f, 1.0f, 1.0f) },{ "Arctic",ImVec4(0.85f, 0.95f, 1.0f, 1.0f) },{ "Crimson",ImVec4(0.86f, 0.08f, 0.23f, 1.0f) },{ "Lavender",ImVec4(0.9f, 0.7f, 1.0f, 1.0f) },{ "Orange",ImVec4(1.0f, 0.5f, 0.0f, 1.0f) } };

        ImVec4 tempGlow, tempTheme, tempDeco;
        for (const auto& theme : defaultThemes) {
            if (!ConfigManager::LoadNamedTheme(theme.name, tempGlow, tempTheme, tempDeco)) {
                ImVec4 primary = theme.color;
                ConfigManager::SaveNamedTheme(theme.name, primary, primary, primary);
            }
        }
       
        std::string defaultThemeName = ConfigManager::LoadDefaultTheme();
        if (!ConfigManager::LoadNamedTheme(defaultThemeName, GlowColor, ThemeColor, DecorationColor)) {
            ConfigManager::LoadNamedTheme("Default", GlowColor, ThemeColor, DecorationColor);
            defaultThemeName = "Default";
        }

        configList = ConfigManager::ListThemes();
        auto it = std::find(configList.begin(), configList.end(), defaultThemeName);
        selectedConfigIndex = (it != configList.end()) ? (int)std::distance(configList.begin(), it) : 0;
        selectedEffect = ConfigManager::LoadDefaultEffect();

        for (int i = 0; i < 150; i++) { BackgroundEffects::nexusParticles.push_back({ { (float)(rand() % (int)bancommand.WIDTH), (float)(rand() % (int)bancommand.HEIGHT) }, { (float)(rand() % 101 - 50), (float)(rand() % 101 - 50) } }); }
        configInitialized = true;
    }

    if (!ConsoleInitialized && !DelayComplete) { Sleep(1000); DelayComplete = true; }
    if (!ConsoleInitialized && DelayComplete) { AllocConsole(); freopen("CONOUT$", "w", stdout); freopen("CONOUT$", "w", stderr); freopen("CONIN$", "r", stdin); std::cout << "Menu has opened Successfully!\n"; ConsoleInitialized = true; }

    const float deltaTime = ImGui::GetIO().DeltaTime;
    const float openSpeed = 14.0f * deltaTime;
    const float closeSpeed = 9999.0f * deltaTime;

    if (bancommand.OpenMenu) { DimAlpha = Clamp(DimAlpha + openSpeed, 0.0f, TargetDimAlpha); MenuAlpha = Clamp(MenuAlpha + openSpeed, 0.0f, 1.0f); }
    else { DimAlpha = Clamp(DimAlpha - closeSpeed, 0.0f, TargetDimAlpha); MenuAlpha = Clamp(MenuAlpha - closeSpeed, 0.0f, 1.0f); }

    if (MenuAlpha > 0.0f && DimAlpha > 0.0f && Variables::Background) {
        ImGui::GetBackgroundDrawList()->AddRectFilled({ 0.f, 0.f }, { (float)bancommand.WIDTH, (float)bancommand.HEIGHT }, ImColor(0.0f, 0.0f, 0.0f, DimAlpha));
    }

    if (MenuAlpha > 0.0f)
    {
        if (prev_main_cat != main_cat || prev_sub_cat != sub_cat) {
            content_anim = 15.f;
            prev_main_cat = main_cat;
            prev_sub_cat = sub_cat;
        }
        content_anim = ImLerp(content_anim, 0.f, deltaTime * 10.f);

        const ImU32 main_bg_col = IM_COL32(10, 10, 12, (int)(180 * MenuAlpha)); // More transparent main background
        const ImU32 sidebar_bg_col = IM_COL32(5, 5, 5, (int)(180 * MenuAlpha)); // Darker, more transparent sidebar
        const ImU32 separator_col = IM_COL32(45, 45, 45, (int)(250 * MenuAlpha));

        ImGui::SetNextWindowSize(ImVec2(950, 600));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, main_bg_col);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, window_rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("NOVA", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar);
        {
            auto draw = ImGui::GetWindowDrawList();
            auto pos = ImGui::GetWindowPos();
            auto size = ImGui::GetWindowSize();
            auto bg_draw = ImGui::GetBackgroundDrawList();

            {
                const ImVec2 p_min = pos;
                const ImVec2 p_max = ImVec2(pos.x + size.x, pos.y + size.y);

                const ImU32 shadow_col = ImGui::ColorConvertFloat4ToU32(ImVec4(GlowColor.x, GlowColor.y, GlowColor.z, Variables::glow_intensity * MenuAlpha));
                bg_draw->AddShadowRect(p_min, p_max, shadow_col, Variables::glow_range, ImVec2(0, 0), ImDrawFlags_RoundCornersAll, window_rounding);


            }

            const float navBarWidth = 160.f;
            const float sidebar_padding = 8.f;

            // --- Left Navigation Pane (Full Height) ---
            ImGui::SetCursorPos({ 0, 0 });
            ImGui::BeginChild("##LeftPane", ImVec2(navBarWidth, size.y), false, ImGuiWindowFlags_NoScrollbar);
            {
                auto nav_draw = ImGui::GetWindowDrawList();
                auto nav_pos = ImGui::GetCursorScreenPos();
                nav_draw->AddRectFilled(nav_pos, ImVec2(nav_pos.x + navBarWidth, nav_pos.y + size.y), sidebar_bg_col, window_rounding, ImDrawFlags_RoundCornersLeft);

                ImGui::SetCursorPos({ sidebar_padding, sidebar_padding });
                ImGui::BeginChild("##NavContentWrapper", ImVec2(navBarWidth - sidebar_padding * 2, size.y - sidebar_padding * 2));
                {
                    auto wrapper_draw = ImGui::GetWindowDrawList();
                    auto wrapper_pos = ImGui::GetCursorScreenPos();
                    auto wrapper_size = ImGui::GetWindowSize();
                    wrapper_draw->AddRect(wrapper_pos, ImVec2(wrapper_pos.x + wrapper_size.x, wrapper_pos.y + wrapper_size.y), separator_col, 6.f);

                    ImGui::SetCursorPos({ 15, 15 });
                    ImGui::BeginChild("##NavButtons", ImVec2(ImGui::GetContentRegionAvail().x - 5, ImGui::GetContentRegionAvail().y - 5), false, ImGuiWindowFlags_NoScrollbar);
                    {
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.f, 8.f));

                        ImGui::CategoryHeader("Websocket", ThemeColor, MenuAlpha);
                        if (ImGui::SubCategoryButton("Main", sub_cat == S_MAIN && main_cat == C_WEBSOCKET, ThemeColor)) { main_cat = C_WEBSOCKET; sub_cat = S_MAIN; }
                        if (ImGui::SubCategoryButton("Account", sub_cat == S_ACCOUNT && main_cat == C_WEBSOCKET, ThemeColor)) { main_cat = C_WEBSOCKET; sub_cat = S_ACCOUNT; }
                        if (ImGui::SubCategoryButton("Profile", sub_cat == S_PROFILE && main_cat == C_WEBSOCKET, ThemeColor)) { main_cat = C_WEBSOCKET; sub_cat = S_PROFILE; }
                        if (ImGui::SubCategoryButton("Weapons", sub_cat == S_WEAPONS && main_cat == C_WEBSOCKET, ThemeColor)) { main_cat = C_WEBSOCKET; sub_cat = S_WEAPONS; }
                        if (ImGui::SubCategoryButton("Clans", sub_cat == S_CLANS && main_cat == C_WEBSOCKET, ThemeColor)) { main_cat = C_WEBSOCKET; sub_cat = S_CLANS; }
                        if (ImGui::SubCategoryButton("Misc", sub_cat == S_MISC_RANDOM && main_cat == C_WEBSOCKET, ThemeColor)) { main_cat = C_WEBSOCKET; sub_cat = S_MISC_RANDOM; }

                        ImGui::Dummy(ImVec2(0, 5));
                        ImGui::CategoryHeader("Gameplay", ThemeColor, MenuAlpha);
                        if (ImGui::SubCategoryButton("Spawner", sub_cat == S_SPOOFER && main_cat == C_GAMEPLAY, ThemeColor)) { main_cat = C_GAMEPLAY; sub_cat = S_SPOOFER; }
                        if (ImGui::SubCategoryButton("Mods", sub_cat == S_MODS && main_cat == C_GAMEPLAY, ThemeColor)) { main_cat = C_GAMEPLAY; sub_cat = S_MODS; }

                        ImGui::Dummy(ImVec2(0, 5));
                        ImGui::CategoryHeader("Miscellaneous", ThemeColor, MenuAlpha);
                        if (ImGui::SubCategoryButton("Gifting", sub_cat == S_GIFTING && main_cat == C_MISC, ThemeColor)) { main_cat = C_MISC; sub_cat = S_GIFTING; }
                        if (ImGui::SubCategoryButton("Console/Test", sub_cat == S_WEBSOCKET_CMD && main_cat == C_MISC, ThemeColor)) { main_cat = C_MISC; sub_cat = S_WEBSOCKET_CMD; }

                        ImGui::Dummy(ImVec2(0, 5));
                        ImGui::CategoryHeader("Settings", ThemeColor, MenuAlpha);
                        if (ImGui::SubCategoryButton("Account Info", sub_cat == S_ACCOUNT_INFO && main_cat == C_SETTINGS, ThemeColor)) { main_cat = C_SETTINGS; sub_cat = S_ACCOUNT_INFO; }
                        if (ImGui::SubCategoryButton("Theme", sub_cat == S_THEME && main_cat == C_SETTINGS, ThemeColor)) { main_cat = C_SETTINGS; sub_cat = S_THEME; }
                        if (ImGui::SubCategoryButton("Effects", sub_cat == S_EFFECTS && main_cat == C_SETTINGS, ThemeColor)) { main_cat = C_SETTINGS; sub_cat = S_EFFECTS; }
                        ImGui::PopStyleVar();
                    }
                    ImGui::EndChild();
                }
                ImGui::EndChild();
            }
            ImGui::EndChild();

            // Draw separator
            draw->AddLine(ImVec2(pos.x + navBarWidth, pos.y), ImVec2(pos.x + navBarWidth, pos.y + size.y), separator_col);

            // --- Right Content Area ---
            ImGui::SetCursorPos(ImVec2(navBarWidth, 0));
            ImGui::BeginChild("##ContentRegion", ImVec2(size.x - navBarWidth, size.y), false, ImGuiWindowFlags_NoBackground);
            {
                const float content_padding = 8.f;
                const float header_content_height = 65.f; // Height for the content (icons, text)
                const float separator_spacing = 8.f;      // Space between header content area and the separator line
                const float total_header_area_height = header_content_height + separator_spacing; // Total height of the dark top bar

                auto content_draw = ImGui::GetWindowDrawList();
                auto content_screen_pos = ImGui::GetCursorScreenPos(); // Top-left of the content region

                // 1. Draw the dark background for the entire header strip, extending down to where the separator will be.
                content_draw->AddRectFilled(
                    content_screen_pos,
                    ImVec2(content_screen_pos.x + ImGui::GetContentRegionAvail().x, content_screen_pos.y + total_header_area_height),
                    sidebar_bg_col,
                    window_rounding,
                    ImDrawFlags_RoundCornersTopRight
                );

                // 2. Render all header elements with absolute positions, vertically centered within the 'header_content_height'.
                {
                    const float inner_padding_x = 15.f;
                    // Adjust this value to fine-tune the vertical centering of all header elements.
                    const float vertical_offset = 5.0f; // Increased offset to move elements down for better centering.

                    // --- Left Side: Icon ---
                    ImGui::PushFont(Fonts::FontAwesome);
                    const char* icon_str = ICON_FA_USER;
                    float icon_scale = 2.0f;
                    ImGui::SetWindowFontScale(icon_scale);
                    ImVec2 icon_size = ImGui::CalcTextSize(icon_str);
                    ImGui::SetWindowFontScale(1.0f); // Reset scale

                    ImVec2 icon_pos_screen = ImVec2(
                        content_screen_pos.x + inner_padding_x,
                        content_screen_pos.y + (header_content_height - icon_size.y) / 2.0f + vertical_offset
                    );

                    content_draw->AddText(Fonts::FontAwesome, icon_size.y, icon_pos_screen, ImColor(ThemeColor), icon_str);
                    ImGui::PopFont();

                    // --- Left Side: Text (Welcome & Subscription) ---
                    float text_block_start_x_abs = icon_pos_screen.x + icon_size.x + 12.f;

                    std::string user_str = stdvoid::username.empty() ? "User" : stdvoid::username;
                    std::string welcome_str = "Welcome back, " + user_str;
                    std::string sub_str = "Subscription: " + stdvoid::subscriptionType + " (Expires: " + stdvoid::subscriptionExpiry + ")";

                    ImVec2 welcome_size = ImGui::CalcTextSize(welcome_str.c_str());
                    ImVec2 sub_size = ImGui::CalcTextSize(sub_str.c_str());

                    float total_text_block_height = welcome_size.y + sub_size.y;
                    float block_start_y_abs = content_screen_pos.y + (header_content_height - total_text_block_height) / 2.0f + vertical_offset;

                    ImVec2 welcome_pos_screen = ImVec2(text_block_start_x_abs, block_start_y_abs);
                    ImVec2 sub_pos_screen = ImVec2(text_block_start_x_abs, welcome_pos_screen.y + welcome_size.y);

                    ImU32 start_col = ImColor(ImMin(1.0f, ThemeColor.x * 1.3f), ImMin(1.0f, ThemeColor.y * 1.3f), ImMin(1.0f, ThemeColor.z * 1.3f), MenuAlpha);
                    ImU32 end_col = ImColor(ThemeColor.x * 0.7f, ThemeColor.y * 0.7f, ThemeColor.z * 0.7f, MenuAlpha);

                    ImGui::RenderGradientText(welcome_str.c_str(), welcome_pos_screen, start_col, end_col);
                    content_draw->AddText(sub_pos_screen, ImGui::GetColorU32(ImGuiCol_TextDisabled), sub_str.c_str());

                    // --- Right Side: NOVA+ Logo ---
                    const char* logo_text = (stdvoid::subscriptionType.find("+") != std::string::npos) ? "NOVA+" : "NOVA";
                    ImGui::PushFont(Fonts::Large);
                    ImGui::SetWindowFontScale(2.5f);
                    ImVec2 logo_size = ImGui::CalcTextSize(logo_text);
                    ImGui::SetWindowFontScale(1.0f);
                    ImGui::PopFont();

                    ImVec2 logo_pos_screen = ImVec2(
                        content_screen_pos.x + ImGui::GetContentRegionAvail().x - logo_size.x - inner_padding_x,
                        content_screen_pos.y + (header_content_height - logo_size.y) / 2.0f + vertical_offset
                    );

                    ImGui::PushFont(Fonts::Large);
                    ImGui::SetWindowFontScale(2.5f);
                    ImGui::RenderGradientText(logo_text, logo_pos_screen, start_col, end_col);
                    ImGui::SetWindowFontScale(1.0f);
                    ImGui::PopFont();

                    // --- Right Side: Time, Framerate, etc. ---
                    auto t = std::time(nullptr);
                    auto tm = *std::localtime(&t);
                    std::ostringstream time_ss;
                    time_ss << std::put_time(&tm, "%I:%M:%S %p");
                    std::string time_str = "Time: " + time_ss.str();
                    std::string framerate_str = "Framerate: " + std::to_string((int)ImGui::GetIO().Framerate);
                    std::string version_str = "Game Version: " + Variables::GameVersion;

                    ImVec2 time_size = ImGui::CalcTextSize(time_str.c_str());
                    ImVec2 framerate_size = ImGui::CalcTextSize(framerate_str.c_str());
                    ImVec2 version_size = ImGui::CalcTextSize(version_str.c_str());

                    float total_info_height = time_size.y + framerate_size.y + version_size.y;
                    float info_block_y_start = content_screen_pos.y + (header_content_height - total_info_height) / 2.f + vertical_offset;

                    float info_text_start_x = logo_pos_screen.x - 45.f;
                    ImU32 disabled_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);

                    content_draw->AddText(ImVec2(info_text_start_x - time_size.x, info_block_y_start), disabled_color, time_str.c_str());
                    content_draw->AddText(ImVec2(info_text_start_x - framerate_size.x, info_block_y_start + time_size.y), disabled_color, framerate_str.c_str());
                    content_draw->AddText(ImVec2(info_text_start_x - version_size.x, info_block_y_start + time_size.y + framerate_size.y), disabled_color, version_str.c_str());
                }

                // 3. Draw the separator line at the bottom of the dark strip.
                const float separator_y = content_screen_pos.y + total_header_area_height;
                content_draw->AddLine(
                    ImVec2(content_screen_pos.x, separator_y),
                    ImVec2(content_screen_pos.x + ImGui::GetContentRegionAvail().x, separator_y),
                    separator_col
                );

                // 4. Set cursor for the content below, accounting for the entire header area.
                const float content_start_y = total_header_area_height + content_padding;
                ImGui::SetCursorPos(ImVec2(content_padding, content_start_y - content_anim));

                const float contentWidth = ImGui::GetContentRegionAvail().x - content_padding;
                const float contentHeight = ImGui::GetContentRegionAvail().y - content_padding;
                const float childGap = 10.f;
                const float colWidth = (contentWidth - childGap) / 2.f;
                const float HALF_BUTTON_LINE = (colWidth - 20.f);
                const float QUART_BUTTON_LINE = (HALF_BUTTON_LINE - ImGui::GetStyle().ItemSpacing.x) / 2.f;

                switch (main_cat)
                {
                case C_WEBSOCKET:
                {
                    switch ((WebsocketSubCategory)sub_cat)
                    {
                    case S_MAIN:
                    {
                        ImGui::BeginGroup(); // Column 1
                        {
                            if (ImGui::BeginCustomChild("Currency", ImVec2(colWidth, 185)))
                            {
                                ImGui::Combo("Type", &Variables::CurrencyType, Lists::CurrencyList.data(), Lists::CurrencyList.size(), 4);
                                ImGui::Text("Amount");
                                ImGui::CustomInputInt("##currencyAmount", "", &Variables::CurrencyAmount, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                if (ImGui::CustomButton("##addCurrency", "Add Currency", QUART_BUTTON_LINE, 30)) { Variables::AddCurrency = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##spendCurrency", "Spend Currency", QUART_BUTTON_LINE, 30)) { Variables::SpendCurrency = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Miscellaneous", ImVec2(colWidth, contentHeight - 185 - childGap)))
                            {
                                float item_width = ImGui::GetContentRegionAvail().x;
                                ImGui::Text("Key Setter");
                                ImGui::CustomInputInt("##key_count", "", &Variables::KeyCount, 0, 0, ImGuiInputFlags_None, item_width);
                                if (ImGui::CustomButton("##set_keys", "Set Keys", item_width, 28)) { Variables::SetKeys = true; }
                                ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
                                ImGui::Text("Battle Pass Adder");
                                ImGui::CustomSliderInt("Battlepass Day Count", &Variables::PassDayCount, 1, 1000, "%d days", ImGuiSliderFlags_None);
                                ImGui::CustomSliderInt("Max Tier Number", &Variables::MaxTierNumber, 1, 100000000, "%d", ImGuiSliderFlags_None);
                                if (ImGui::CustomButton("##sendcustombattlepass", "Send Custom Battlepass", item_width, 30)) { Variables::CustomBattlepassSender = true; }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(0, childGap);
                        ImGui::BeginGroup(); // Column 2
                        {
                            if (ImGui::BeginCustomChild("Consumables", ImVec2(colWidth, 185)))
                            {
                                ImGui::Combo("Type", &Variables::ConsumableType, Lists::ConsumableList.data(), Lists::ConsumableList.size(), 4);
                                ImGui::Text("Amount");
                                ImGui::CustomInputInt("##consumableAmount", "", &Variables::ConsumableAmount, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                if (ImGui::CustomButton("##addConsumable", "Add Consumable", HALF_BUTTON_LINE, 30)) { Variables::AddConsumable = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Modules", ImVec2(colWidth, contentHeight - 185 - childGap)))
                            {
                                ImGui::Combo("Select Module", &Variables::ModuleType, Lists::ModuleList.data(), Lists::ModuleList.size(), 8);
                                ImGui::Text("Module Amount");
                                ImGui::CustomInputInt("##moduleAmount", "", &Variables::ModuleAmount, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                ImGui::CustomSliderInt("Level Increaser", &Variables::ModuleLevel, 1, 9, "%d", ImGuiSliderFlags_None);
                                if (ImGui::CustomButton("##addModule", "Add Module", QUART_BUTTON_LINE, 30)) { Variables::AddModule = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##addAllModule", "Add All", QUART_BUTTON_LINE, 30)) { Variables::AddAllModules = true; }
                                if (ImGui::CustomButton("##upgradeModule", "Upgrade Module", QUART_BUTTON_LINE, 30)) { Variables::CheckSlots[1] = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##upgradeAllModules", "Upgrade All", QUART_BUTTON_LINE, 30)) { Variables::CheckSlots[2] = true; }

                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    case S_ACCOUNT:
                    {
                        ImGui::BeginGroup(); // Column 1
                        {
                            if (ImGui::BeginCustomChild("Wins Adder", ImVec2(colWidth, 215)))
                            {
                                ImGui::Combo("Game Mode", &Variables::GameMode, Lists::GameModesList.data(), Lists::GameModesList.size(), 6);
                                ImGui::Text("Amount");
                                ImGui::CustomInputInt("##winsAmount", "", &Variables::WinsAmount, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                if (ImGui::CustomButton("##addWins", "Add Wins", HALF_BUTTON_LINE, 30)) { Variables::AddWin = true; }
                                ImGui::Text("Do not use values over 1000 as it may\nfreeze/lag the game, use smaller ones.");
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Level", ImVec2(colWidth, 125)))
                            {
                                ImGui::CustomSliderInt("Level", &Variables::AdderLevel, 1, 65, "%d", ImGuiSliderFlags_None);
                                if (ImGui::CustomButton("##setLevel", "Set Level", HALF_BUTTON_LINE, 30)) { Variables::SetLevel = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Name Changer", ImVec2(colWidth, 145)))
                            {
                                ImGui::Text("Player Name");
                                ImGui::CustomInputText("##accountNameBuffer", "", HALF_BUTTON_LINE, Variables::AccountNameBuffer, sizeof(Variables::AccountNameBuffer), ImGuiInputFlags_None);
                                if (ImGui::CustomButton("##changeAccountName", "Change Name", HALF_BUTTON_LINE, 30)) { Variables::ChangeAccountName = true; }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(0, childGap);
                        ImGui::BeginGroup(); // Column 2
                        {
                            if (ImGui::BeginCustomChild("Monthly Stats", ImVec2(colWidth, 350)))
                            {
                                ImGui::Text("Kills"); ImGui::CustomInputInt("##kills", "", &Variables::Kills, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                ImGui::Text("Deaths"); ImGui::CustomInputInt("##deaths", "", &Variables::Deaths, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                ImGui::Text("Head Shots"); ImGui::CustomInputInt("##headShots", "", &Variables::HeadShots, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                ImGui::Text("Kill Streak"); ImGui::CustomInputInt("##killStreak", "", &Variables::KillStreak, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                ImGui::Text("Win Streak"); ImGui::CustomInputInt("##winStreak", "", &Variables::WinStreak, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                if (ImGui::CustomButton("##updateStats", "Update Stats", HALF_BUTTON_LINE, 45)) { Variables::MonthlyStats = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Account Info", ImVec2(colWidth, 95)))
                            {
                                std::string PlayerLevelString = std::to_string(Variables::PlayerLevel);
                                ImGui::Text(OBF("Player ID: %s"), Variables::PlayerID.c_str()); ImGui::SameLine(); ImGui::SetCursorPosX(QUART_BUTTON_LINE + 20);
                                ImGui::Text(OBF("Player Nick: %s"), Variables::PlayerUsername.c_str());
                                ImGui::Text(OBF("Player Level: %s"), PlayerLevelString.c_str()); ImGui::SameLine(); ImGui::SetCursorPosX(QUART_BUTTON_LINE + 20);
                                ImGui::Text(OBF("Game Version: %s"), Variables::GameVersion.c_str());
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    case S_PROFILE:
                    {
                        ImGui::BeginGroup(); // Column 1
                        {
                            if (ImGui::BeginCustomChild("Profile Avatar", ImVec2(colWidth, 150)))
                            {
                                ImGui::Combo("Avatar", &Variables::ProfileAvatarType, Lists::AvatarNames.data(), Lists::AvatarNames.size(), 5);
                                if (ImGui::CustomButton("##addIndividualAvatar", "Add Individual", QUART_BUTTON_LINE, 30)) { Variables::AddIndividualAvatar = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##addAllAvatars", "Add All", QUART_BUTTON_LINE, 30)) { Variables::AddAllAvatars = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Profile Background", ImVec2(colWidth, 150)))
                            {
                                ImGui::Combo("Background", &Variables::ProfileBackgroundType, Lists::BackgroundNames.data(), Lists::BackgroundNames.size(), 4);
                                if (ImGui::CustomButton("##addIndividualBg", "Add Individual", QUART_BUTTON_LINE, 30)) { Variables::AddIndividualBackground = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##addAllBgs", "Add All", QUART_BUTTON_LINE, 30)) { Variables::AddAllBackgrounds = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Profile Misc", ImVec2(colWidth, 190)))
                            {
                                float item_width = ImGui::GetContentRegionAvail().x;
                                if (ImGui::CustomButton("##set_paying_user", "Set Paying User", item_width, 28)) { Variables::SetPayingUser = true; }
                                ImGui::Spacing(); ImGui::Text("Fix Loadouts (Also Fixes Default Guns on Profile)");
                                if (ImGui::CustomButton("##fix_loadouts", "Fix Loadouts", item_width, 28)) { Variables::LoadoutFixer = true; }
                                ImGui::Spacing(); ImGui::Text("Veteran Badge Setter");
                                if (ImGui::CustomButton("##add_veteran_badge", "Add Veteran Badge", item_width / 2 - 2, 28)) { Variables::AddBadge = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##remove_veteran_badge", "Remove Veteran Badge", item_width / 2 - 2, 28)) { Variables::RemoveBadge = true; }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(0, childGap);
                        ImGui::BeginGroup(); // Column 2
                        {
                            if (ImGui::BeginCustomChild("Profile Frame", ImVec2(colWidth, 150)))
                            {
                                ImGui::Combo("Frame", &Variables::ProfileFrameType, Lists::FrameNames.data(), Lists::FrameNames.size(), 5);
                                if (ImGui::CustomButton("##addIndividualFrame", "Add Individual", QUART_BUTTON_LINE, 30)) { Variables::AddIndividualFrame = true; }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##addAllFrames", "Add All", QUART_BUTTON_LINE, 30)) { Variables::AddAllFrames = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Player Skin", ImVec2(colWidth, 195)))
                            {
                                if (ImGui::CustomButton("##selectSkinFile", "Select PNG File...", HALF_BUTTON_LINE, 30)) { if (!SimpleFilePicker::is_ready) { std::thread(SimpleFilePicker::OpenDialogThread).detach(); } }
                                if (!Variables::SelectedSkinFileName.empty()) { ImGui::Text("Selected: %s", Variables::SelectedSkinFileName.c_str()); }
                                else { ImGui::Text("No file selected."); }
                                ImGui::Text("Skin Name");
                                ImGui::CustomInputText("##skinNameInput", "", colWidth - 20.f, Variables::SkinNameBuffer, sizeof(Variables::SkinNameBuffer), ImGuiInputFlags_None);
                                if (ImGui::CustomButton("##uploadSkin", "Upload Skin", HALF_BUTTON_LINE, 30)) { if (!Variables::SelectedSkinFilePath.empty() && strlen(Variables::SkinNameBuffer) > 0) { Variables::UploadCustomSkin = true; } }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    case S_WEAPONS:
                    {
                        if (!WeaponData::isReady) { if (ImGui::BeginCustomChild("Loading", ImVec2(contentWidth, contentHeight))) { if (WeaponData::didFail) { ImGui::Text("Failed to load weapon data."); } else { ImGui::Text("Loading weapon data..."); } } ImGui::EndCustomChild(); break; }
                        if (!WeaponData::allWeapons || !WeaponData::names || !WeaponData::galleryNumbersStr || !WeaponData::indicesStr || !WeaponData::allCraftableWeapons || !WeaponData::craftableNames) { if (ImGui::BeginCustomChild("Error", ImVec2(contentWidth, contentHeight))) { ImGui::Text("Data pointers are null!"); } ImGui::EndCustomChild(); break; }
                        if (WeaponData::allWeapons->empty()) { if (ImGui::BeginCustomChild("Empty", ImVec2(contentWidth, contentHeight))) { ImGui::Text("No weapons loaded!"); } ImGui::EndCustomChild(); break; }

                        static std::vector<std::string> namesRef; static std::vector<std::string> galleryRef; static std::vector<std::string> indexRef; static std::vector<std::string> craftableNamesRef; static bool refsCreated = false;
                        if (!refsCreated) { namesRef = *WeaponData::names; galleryRef = *WeaponData::galleryNumbersStr; indexRef = *WeaponData::indicesStr; craftableNamesRef = *WeaponData::craftableNames; refsCreated = true; }

                        int maxIdx = (int)namesRef.size() - 1; if (maxIdx < 0) maxIdx = 0;
                        Variables::WeaponAddStartIndex = Clamp(Variables::WeaponAddStartIndex, 0, maxIdx); Variables::WeaponAddEndIndex = Clamp(Variables::WeaponAddEndIndex, 0, maxIdx);
                        Variables::WeaponRemoveStartIndex = Clamp(Variables::WeaponRemoveStartIndex, 0, maxIdx); Variables::WeaponRemoveEndIndex = Clamp(Variables::WeaponRemoveEndIndex, 0, maxIdx);

                        ImGui::BeginGroup(); // Column 1
                        {
                            if (ImGui::BeginCustomChild("Weapon Adder", ImVec2(colWidth, contentHeight)))
                            {
                                if (ImGui::Combo("Add Type", &Variables::WeaponAddType, WeaponActionType.data(), (int)WeaponActionType.size())) { Variables::selectedWeaponAddComboIndex = -1; Variables::WeaponAddBuffer[0] = '\0'; }
                                std::vector<std::string>* currentList = nullptr; const char* searchLabel = "";
                                if (Variables::WeaponAddType == 0) { currentList = &namesRef; searchLabel = "Search by Name"; }
                                else if (Variables::WeaponAddType == 1) { currentList = &galleryRef; searchLabel = "Search by Gallery #"; }
                                else { currentList = &indexRef; searchLabel = "Search by Index"; }
                                if (Variables::selectedWeaponAddComboIndex >= (int)currentList->size()) { Variables::selectedWeaponAddComboIndex = -1; }
                                ImGui::SearchableCombo(searchLabel, &Variables::selectedWeaponAddComboIndex, *currentList, Variables::WeaponAddBuffer, sizeof(Variables::WeaponAddBuffer), HALF_BUTTON_LINE - 160);
                                const char* inputLabel = (Variables::WeaponAddType == 0) ? "Weapon Name:" : (Variables::WeaponAddType == 1) ? "Gallery Number:" : "Index:"; ImGui::Text(inputLabel);
                                ImGui::CustomInputText("##addWeaponInput", "", HALF_BUTTON_LINE, Variables::WeaponAddBuffer, sizeof(Variables::WeaponAddBuffer), ImGuiInputFlags_None);
                                if (ImGui::CustomButton("##addWeapon", "Add Weapon", QUART_BUTTON_LINE, 30)) { Variables::AddWeapon = true; } ImGui::SameLine();
                                if (ImGui::CustomButton("##addAllGuns", "Add All Guns", QUART_BUTTON_LINE, 30)) { Variables::AddAllWeapons = true; }
                                ImGui::Separator(); ImGui::Text("Range Adder");
                                int localStartAdd = Variables::WeaponAddStartIndex; int localEndAdd = Variables::WeaponAddEndIndex;
                                ImGui::CustomSliderInt("Start Index", &localStartAdd, 0, maxIdx, "%d", ImGuiSliderFlags_None); ImGui::CustomSliderInt("End Index", &localEndAdd, 0, maxIdx, "%d", ImGuiSliderFlags_None);
                                Variables::WeaponAddStartIndex = Clamp(localStartAdd, 0, maxIdx); Variables::WeaponAddEndIndex = Clamp(localEndAdd, 0, maxIdx);
                                if (ImGui::CustomButton("##addSelected", "Add Selected", QUART_BUTTON_LINE, 30)) { Variables::AddSelectedWeapons = true; } ImGui::SameLine();
                                if (ImGui::CustomButton("##addDlc", "Add DLC", QUART_BUTTON_LINE, 30)) { Variables::AddDlcWeapons = true; }
                                ImGui::Separator(); ImGui::Text("Weapon Options");
                                ImGui::CustomSliderInt("Gun Level", &Variables::WeaponAddLevel, 1, 65, "%d", ImGuiSliderFlags_None);
                                ImGui::Combo("Rarity", &Variables::WeaponAddRarity, WeaponRarities.data(), (int)WeaponRarities.size(), 4);
                                ImGui::CustomCheckbox("Default Rarity", &Variables::UseDefaultRarity);
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(0, childGap);
                        ImGui::BeginGroup(); // Column 2
                        {
                            if (ImGui::BeginCustomChild("Weapon Remover", ImVec2(colWidth, 345)))
                            {
                                if (ImGui::Combo("Remove Type", &Variables::WeaponRemoveType, WeaponActionType.data(), (int)WeaponActionType.size())) { Variables::selectedWeaponRemoveComboIndex = -1; Variables::WeaponRemoveBuffer[0] = '\0'; }
                                std::vector<std::string>* currentList = nullptr; const char* searchLabel = "";
                                if (Variables::WeaponRemoveType == 0) { currentList = &namesRef; searchLabel = "Search by Name"; }
                                else if (Variables::WeaponRemoveType == 1) { currentList = &galleryRef; searchLabel = "Search by Gallery#"; }
                                else { currentList = &indexRef; searchLabel = "Search by Index"; }
                                if (Variables::selectedWeaponRemoveComboIndex >= (int)currentList->size()) { Variables::selectedWeaponRemoveComboIndex = -1; }
                                ImGui::SearchableCombo(searchLabel, &Variables::selectedWeaponRemoveComboIndex, *currentList, Variables::WeaponRemoveBuffer, sizeof(Variables::WeaponRemoveBuffer), HALF_BUTTON_LINE - 160);
                                const char* inputLabel = (Variables::WeaponRemoveType == 0) ? "Weapon Name:" : (Variables::WeaponRemoveType == 1) ? "Gallery Number:" : "Index:"; ImGui::Text(inputLabel);
                                ImGui::CustomInputText("##removeWeaponInput", "", HALF_BUTTON_LINE, Variables::WeaponRemoveBuffer, sizeof(Variables::WeaponRemoveBuffer), ImGuiInputFlags_None);
                                if (ImGui::CustomButton("##removeWeapon", "Remove Weapon", HALF_BUTTON_LINE, 30)) { Variables::RemoveWeapon = true; }
                                ImGui::Separator(); ImGui::Text("Range Remover");
                                int localStartRemove = Variables::WeaponRemoveStartIndex; int localEndRemove = Variables::WeaponRemoveEndIndex;
                                ImGui::CustomSliderInt("Start Index", &localStartRemove, 0, maxIdx, "%d", ImGuiSliderFlags_None); ImGui::CustomSliderInt("End Index", &localEndRemove, 0, maxIdx, "%d", ImGuiSliderFlags_None);
                                Variables::WeaponRemoveStartIndex = Clamp(localStartRemove, 0, maxIdx); Variables::WeaponRemoveEndIndex = Clamp(localEndRemove, 0, maxIdx);
                                if (ImGui::CustomButton("##removeSelected", "Remove Selected", QUART_BUTTON_LINE, 30)) { Variables::RemoveSelectedWeapons = true; } ImGui::SameLine();
                                if (ImGui::CustomButton("##removeAllGuns", "Remove All", QUART_BUTTON_LINE, 30)) { Variables::RemoveAllWeapons = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Weapon Parts Adder", ImVec2(colWidth, 145)))
                            {
                                if (craftableNamesRef.empty()) { ImGui::Text("No craftable weapons found."); }
                                else {
                                    if (Variables::selectedCraftableWeaponIndex >= (int)craftableNamesRef.size()) { Variables::selectedCraftableWeaponIndex = -1; }
                                    ImGui::SearchableCombo("Craftable Weapon", &Variables::selectedCraftableWeaponIndex, craftableNamesRef, Variables::CraftableWeaponBuffer, sizeof(Variables::CraftableWeaponBuffer), HALF_BUTTON_LINE - 160);
                                    if (ImGui::CustomButton("##addParts", "Add Parts", QUART_BUTTON_LINE, 30)) { Variables::AddWeaponParts = true; } ImGui::SameLine();
                                    if (ImGui::CustomButton("##addAllParts", "Add All Parts", QUART_BUTTON_LINE, 30)) { Variables::AddAllWeaponParts = true; }
                                    ImGui::CustomSliderInt("Part Amount", &Variables::WeaponPartAmount, 1, 500, "%d", ImGuiSliderFlags_None);
                                }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    case S_CLANS:
                    {
                        ImGui::BeginGroup(); // Column 1
                        {
                            if (ImGui::BeginCustomChild("Account", ImVec2(colWidth, 187)))
                            {
                                ImGui::Combo("Clan Rank", &Variables::ClanRank, Lists::ClanRanks.data(), Lists::ClanRanks.size(), 4);
                                ImGui::Text("Rank Points"); ImGui::CustomInputInt("##rankPoints", "", &Variables::RankPoints, 0, 0, ImGuiInputFlags_None, HALF_BUTTON_LINE);
                                if (ImGui::CustomButton("##setClanRank", "Set Rank", HALF_BUTTON_LINE, 30)) { Variables::SetRank = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Upgrade Clan", ImVec2(colWidth, 130)))
                            {
                                ImGui::CustomSliderInt("Level", &Variables::ClanLevel, 2, 10, "%d", ImGuiSliderFlags_None);
                                if (ImGui::CustomButton("##setFort", "Set Fort Level", QUART_BUTTON_LINE, 30)) { Variables::SetClanFort = true; } ImGui::SameLine();
                                if (ImGui::CustomButton("##setTank", "Set Tank Level", QUART_BUTTON_LINE, 30)) { Variables::SetClanTank = true; }
                                ImGui::Text("You must be either officer or leader");
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Goblin Adder", ImVec2(colWidth, 150)))
                            {
                                ImGui::CustomSliderInt("Days", &Variables::GoblinDays, 1, 100, "%d", ImGuiSliderFlags_None);
                                if (ImGui::CustomButton("addpositivegoblin", "Add Days", QUART_BUTTON_LINE, 30)) { Variables::SetGoblinsPositive = true; } ImGui::SameLine();
                                if (ImGui::CustomButton("addnegativegoblin", "Remove Days", QUART_BUTTON_LINE, 30)) { Variables::SetGoblinsNegative = false; }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(0, childGap);
                        ImGui::BeginGroup(); // Column 2
                        {
                            if (ImGui::BeginCustomChild("Clan Name Changer", ImVec2(colWidth, 170)))
                            {
                                static ImVec4 sel_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                                ImGui::Text("Clan Name"); if (ImGui::ColorEdit3("##clannamecolorpicker", (float*)&sel_col)) {}
                                char code[9]; snprintf(code, sizeof(code), "[%02X%02X%02X]", (int)(sel_col.x * 255), (int)(sel_col.y * 255), (int)(sel_col.z * 255));
                                ImGui::CustomInputText("##clannamecolor", "", HALF_BUTTON_LINE, Variables::ClanNameColor, 5000, ImGuiInputFlags_None);
                                if (ImGui::CustomButton("##editClanName", "Edit Clan Name", HALF_BUTTON_LINE, 30))
                                {
                                    char final[21]; int rem = 20 - (int)strlen(code); if (rem > 0) snprintf(final, sizeof(final), "%s%.*s", code, rem, Variables::ClanNameColor); else strncpy(final, code, sizeof(final) - 1);
                                    final[sizeof(final) - 1] = '\0'; strncpy(Variables::ClanNameColor, final, sizeof(Variables::ClanNameColor) - 1); Variables::ClanNameColor[sizeof(Variables::ClanNameColor) - 1] = '\0'; Variables::EditClanName = true;
                                }
                                ImGui::Text("12 Letter Max");
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Clan Logo Editor", ImVec2(colWidth, 135)))
                            {
                                ImGui::Combo("Type", &Variables::LogoType, Lists::LogoList.data(), Lists::LogoList.size(), 4);
                                if (ImGui::CustomButton("##editClan", "Edit Clan Logo", HALF_BUTTON_LINE, 30)) { Variables::EditClanLogo = true; }
                            }
                            ImGui::EndCustomChild();

                            if (ImGui::BeginCustomChild("Clan War Features", ImVec2(colWidth, 175)))
                            {
                                //ImGui::CustomSliderInt("Valor Amount", &Variables::ValorAmount, 1, 499, "%d", ImGuiSliderFlags_None);
                                //ImGui::CustomSliderInt("Repeats", &Variables::ValorRepeats, 1, 500000, "%d", ImGuiSliderFlags_None);
                                if (ImGui::CustomButton("##addValor", "Add Valor", HALF_BUTTON_LINE, 30)) { Variables::AddValor = true; }
                                if (ImGui::CustomButton("##clanTaskCompleter", "Task Completer", HALF_BUTTON_LINE, 30)) { Variables::CompleteClanTasks = true; }
                                if (ImGui::CustomButton("bugclanfort", "Bug Clan Fort", HALF_BUTTON_LINE, 30)) { Variables::BugClanFort = true; }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    case S_MISC_RANDOM:
                    {
                        if (ImGui::BeginCustomChild("Random/No Place Just Yet", ImVec2(contentWidth, contentHeight)))
                        {
                            float item_width = ImGui::GetContentRegionAvail().x; float two_item_width = (item_width - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
                            ImGui::BeginGroup(); ImGui::Text("Sandbox Heart Editor"); ImGui::CustomInputInt("##heart_count", "", &Variables::SandboxHeartCount, 0, 0, ImGuiInputFlags_None, two_item_width); ImGui::EndGroup(); ImGui::SameLine();
                            ImGui::BeginGroup(); ImGui::Text("Sandbox Wings Editor"); ImGui::CustomInputInt("##wings_count", "", &Variables::SandboxWingsCount, 0, 0, ImGuiInputFlags_None, two_item_width); ImGui::EndGroup();
                            ImGui::Text("Sandbox Disco Editor"); ImGui::CustomInputInt("##disco_count", "", &Variables::SandboxDiscoCount, 0, 0, ImGuiInputFlags_None, item_width);
                            ImGui::Text("Sandbox Head Editor"); ImGui::CustomInputInt("##head_count", "", &Variables::SandboxHeadCount, 0, 0, ImGuiInputFlags_None, item_width);
                            ImGui::Text("Sandbox Bear Editor"); ImGui::CustomInputInt("##bear_count", "", &Variables::SandboxBearCount, 0, 0, ImGuiInputFlags_None, item_width);
                            if (ImGui::CustomButton("##set_heart", "Set Heart", item_width / 2 - 5, 28)) { Variables::SetSandboxHeart = true; } ImGui::SameLine();
                            if (ImGui::CustomButton("##set_wings", "Set Wings", item_width / 2 - 5, 28)) { Variables::SetSandboxWings = true; }
                            if (ImGui::CustomButton("##set_disco", "Set Disco", item_width / 3 - 5, 28)) { Variables::SetSandboxDisco = true; } ImGui::SameLine();
                            if (ImGui::CustomButton("##set_bear", "Set Bear", item_width / 3 - 5, 28)) { Variables::SetSandboxBear = true; } ImGui::SameLine();
                            if (ImGui::CustomButton("##set_head", "Set Head", item_width / 3 - 5, 28)) { Variables::SetSandboxHead = true; }
                        }
                        ImGui::EndCustomChild();
                    }
                    break;
                    }
                }
                break;
                case C_GAMEPLAY:
                {
                    switch ((GameplaySubCategory)sub_cat)
                    {
                    case S_SPOOFER: // This now contains the Spawner functionality
                    {
                        // Define column and row sizes for the 3-panel layout
                        float colWidth = (contentWidth - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
                        float rightChildHeight = (contentHeight - childGap) / 2.0f;

                        // --- COLUMN 1: KIT SPAWNER (Full Height Left) ---
                        ImGui::BeginGroup();
                        if (ImGui::BeginCustomChild("Kit Spawner", ImVec2(colWidth, contentHeight + 50)))
                        {
                            float item_width = ImGui::GetContentRegionAvail().x;

                            // --- DATA INITIALIZATION (needed for dropdowns) ---
                            static std::vector<std::string> weaponNamesRef;
                            static std::vector<std::string> gadgetNamesRef;
                            static bool dataRefsCreated = false;
                            if (!dataRefsCreated) {
                                if (WeaponData::isReady && WeaponData::names) { weaponNamesRef = *WeaponData::names; }
                                if (GiftingData::isReady && GiftingData::giftingCategories && GiftingData::giftingCategories->count("Gadget")) {
                                    for (const auto& item : (*GiftingData::giftingCategories)["Gadget"]) { gadgetNamesRef.push_back(item.name); }
                                }
                                dataRefsCreated = true;
                            }
                            if (Variables::KitItems.empty()) { Variables::KitItems.resize(6); }

                            // --- KIT SLOTS MANAGEMENT ---
                            ImGui::Text("Kit Slots (%d/%d):", (int)Variables::KitItems.size(), MAX_KIT_SLOTS);
                            ImGui::Spacing();
                            float half_width = (item_width - ImGui::GetStyle().ItemSpacing.x) / 2.0f;
                            if (ImGui::CustomButton("##addslot", "Add Slot", half_width, 28.f)) {
                                if (Variables::KitItems.size() < MAX_KIT_SLOTS) {
                                    Variables::KitItem newItem; newItem.type = 0; newItem.selectedIndex = -1; newItem.nameBuffer[0] = '\0';
                                    Variables::KitItems.push_back(newItem);
                                }
                                else { ImGui::InsertNotification({ ImGuiToastType::Warning, 3000, "Maximum 15 slots!" }); }
                            }
                            ImGui::SameLine();
                            if (ImGui::CustomButton("##deleteslot", "Delete Slot", half_width, 28.f)) {
                                if (Variables::KitItems.size() > 1) { Variables::KitItems.pop_back(); }
                                else { ImGui::InsertNotification({ ImGuiToastType::Warning, 3000, "Must have at least 1 slot!" }); }
                            }
                            ImGui::Spacing();ImGui::Spacing();

                            // --- SLOT SELECTION & CONFIGURATION ---
                            static int selectedSlotToEdit = 0;
                            if (selectedSlotToEdit >= (int)Variables::KitItems.size()) { selectedSlotToEdit = (int)Variables::KitItems.size() - 1; }
                            if (selectedSlotToEdit < 0) selectedSlotToEdit = 0;
                            ImGui::Spacing();
                            auto slotGetter = [](void* data, int idx) -> const char* {
                                auto* items = static_cast<std::vector<Variables::KitItem>*>(data);
                                if (idx < 0 || idx >= items->size()) return "";
                                static char buffer[256];
                                const auto& item = (*items)[idx];
                                const char* typeName = (item.type == 0) ? "Weapon" : (item.type == 1) ? "Gadget" : "Consumable";
                                if (strlen(item.nameBuffer) > 0) { snprintf(buffer, sizeof(buffer), "Slot %d: %s - %s", idx + 1, typeName, item.nameBuffer); }
                                else { snprintf(buffer, sizeof(buffer), "Slot %d: %s", idx + 1, typeName); }
                                return buffer;
                                };
                            ImGui::SetNextItemWidth(item_width);
                            ImGui::Combo("Select Slot", &selectedSlotToEdit, slotGetter, &Variables::KitItems, (int)Variables::KitItems.size());
                            ImGui::Spacing();

                            if (selectedSlotToEdit >= 0 && selectedSlotToEdit < (int)Variables::KitItems.size()) {
                                ImGui::Text("Configure Slot %d:", selectedSlotToEdit + 1); ImGui::Spacing();
                                const char* itemTypes[] = { "Weapon", "Gadget", "Consumable" };
                                const char* consumableTypes[] = { "Medkit", "ArmorPlate" };
                                auto& currentSlot = Variables::KitItems[selectedSlotToEdit];
                                ImGui::SetNextItemWidth(item_width);
                                if (ImGui::Combo("Slot Type", &currentSlot.type, itemTypes, IM_ARRAYSIZE(itemTypes))) { currentSlot.selectedIndex = -1; currentSlot.nameBuffer[0] = '\0'; }
                                ImGui::Spacing(); ImGui::Text("Item:");
                                if (currentSlot.type == 0) { // Weapon
                                    if (WeaponData::isReady && !weaponNamesRef.empty()) {
                                        ImGui::SearchableCombo("Weapons", &currentSlot.selectedIndex, weaponNamesRef, currentSlot.nameBuffer, sizeof(currentSlot.nameBuffer), HALF_BUTTON_LINE - 160);
                                    }
                                    else { ImGui::TextDisabled("Loading weapons..."); }
                                }
                                else if (currentSlot.type == 1) { // Gadget
                                    if (GiftingData::isReady && !gadgetNamesRef.empty()) {
                                        ImGui::SearchableCombo("Gadgets", &currentSlot.selectedIndex, gadgetNamesRef, currentSlot.nameBuffer, sizeof(currentSlot.nameBuffer), HALF_BUTTON_LINE - 160);
                                    }
                                    else { ImGui::TextDisabled("Loading gadgets..."); }
                                }
                                else if (currentSlot.type == 2) { // Consumable
                                    ImGui::SetNextItemWidth(item_width);
                                    ImGui::Combo("Consumables", &currentSlot.selectedIndex, consumableTypes, IM_ARRAYSIZE(consumableTypes));
                                }
                            }
                             ImGui::Spacing();

                            // --- SPAWN OPTIONS ---
                            ImGui::Text("Spawn Kit On:"); ImGui::Spacing();
                            ImGui::CustomCheckbox("Self", &Variables::SpawnKitOnSelf);
                            ImGui::CustomCheckbox("Teammates", &Variables::SpawnKitOnTeammates);
                            ImGui::CustomCheckbox("Everyone", &Variables::SpawnKitOnEveryone);
                            ImGui::Spacing();
                            ImGui::CustomInputInt("##mapindex", "Map Index", &Variables::MapIndex, 0, 0, ImGuiInputFlags_None, item_width);
                            ImGui::CustomInputInt("##playerlimit", "PlayerLimit", &Variables::PlayerLimit, 0, 0, ImGuiInputFlags_None, item_width);
                           // ImGui::CustomInputInt("##mapindex111", "SpoofLimit", &Variables::SpoofLimit, 0, 0, ImGuiInputFlags_None, item_width);
                            if (ImGui::CustomButton("##spawnkit", "Spawn Kit", item_width, 35)) { Variables::SpawnItemKit = true; }
                            if (ImGui::CustomButton("##spawnrng", "Spawn RNG", item_width, 35)) { Variables::SpawnRandomGuns = true; }
                           // if (ImGui::CustomButton("##CrashTest", "crash", item_width, 35)) { Variables::NovaSpamCrash = true; }
                           // ImGui::Text("Press N to Spawn kit, Player MUST be");
                           // ImGui::Text("Rendered in for it to spawn on them!");
                        }
                        ImGui::EndCustomChild();
                        ImGui::EndGroup();

                        ImGui::SameLine();

                        // --- COLUMN 2: (Two stacked children on the Right) ---
                        ImGui::BeginGroup();
                        {
                            // --- TOP RIGHT CHILD: ITEM SPAWNER ---
                            if (ImGui::BeginCustomChild("Item Spawner", ImVec2(colWidth, rightChildHeight)))
                            {
                                float item_width = ImGui::GetContentRegionAvail().x;
                                static const char* spawnerCategories[] = { "Weapon", "Gadget", "Consumable" }; static int selectedSpawnerCategory = 0; ImGui::SetNextItemWidth(item_width); ImGui::Combo("Category", &selectedSpawnerCategory, spawnerCategories, IM_ARRAYSIZE(spawnerCategories)); ImGui::Spacing();
                                if (selectedSpawnerCategory == 0) { if (!WeaponData::isReady || !WeaponData::names) { ImGui::TextDisabled("Loading..."); } else { static std::vector<std::string> weaponNamesRef; if (weaponNamesRef.empty()) { weaponNamesRef = *WeaponData::names; } static int selectedWeaponSpawnerIndex = -1; static char weaponSpawnerBuffer[256] = ""; ImGui::SearchableCombo("Weapon", &selectedWeaponSpawnerIndex, weaponNamesRef, weaponSpawnerBuffer, sizeof(weaponSpawnerBuffer), HALF_BUTTON_LINE - 160); ImGui::CustomInputText("##weaponspawnerinput", "Weapon Name", item_width, weaponSpawnerBuffer, sizeof(weaponSpawnerBuffer), ImGuiInputFlags_None); float half_width = (item_width - ImGui::GetStyle().ItemSpacing.x) / 2.0f; if (ImGui::CustomButton("##spawnweapon", "Spawn on Self", half_width, 30)) { if (strlen(weaponSpawnerBuffer) > 0) { const WeaponData::WeaponInfo* weapon = WeaponData::FindByName(weaponSpawnerBuffer); if (weapon) { int weaponNum = weapon->Index / 1000; std::string prefab = "Weapon" + std::to_string(weaponNum); strncpy(Variables::spawner_prefab_buffer, prefab.c_str(), sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 2; Variables::spawner_ammo_in_clip = 999; Variables::spawner_max_ammo = 999; Variables::SpawnItem = true; } } } ImGui::SameLine(); if (ImGui::CustomButton("##spawnweaponteam", "Spawn on Team", half_width, 30)) { if (strlen(weaponSpawnerBuffer) > 0) { const WeaponData::WeaponInfo* weapon = WeaponData::FindByName(weaponSpawnerBuffer); if (weapon) { int weaponNum = weapon->Index / 1000; std::string prefab = "Weapon" + std::to_string(weaponNum); strncpy(Variables::spawner_prefab_buffer, prefab.c_str(), sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 2; Variables::spawner_ammo_in_clip = 999; Variables::spawner_max_ammo = 999; Variables::SpawnItemTeammate = true; } } } if (ImGui::CustomButton("##spawnweaponall", "Spawn on Everyone", item_width, 30)) { if (strlen(weaponSpawnerBuffer) > 0) { const WeaponData::WeaponInfo* weapon = WeaponData::FindByName(weaponSpawnerBuffer); if (weapon) { int weaponNum = weapon->Index / 1000; std::string prefab = "Weapon" + std::to_string(weaponNum); strncpy(Variables::spawner_prefab_buffer, prefab.c_str(), sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 2; Variables::spawner_ammo_in_clip = 999; Variables::spawner_max_ammo = 999; Variables::SpawnItemAll = true; } } } } }
                                else if (selectedSpawnerCategory == 1) { if (!GiftingData::isReady) { ImGui::TextDisabled("Loading..."); } else { static std::vector<std::string> gadgetNames; if (gadgetNames.empty() && GiftingData::giftingCategories->count("Gadget")) { for (const auto& item : (*GiftingData::giftingCategories)["Gadget"]) { gadgetNames.push_back(item.name); } } static int selectedGadgetIndex = -1; static char gadgetSearchBuffer[256] = ""; ImGui::SearchableCombo("Gadget", &selectedGadgetIndex, gadgetNames, gadgetSearchBuffer, sizeof(gadgetSearchBuffer), HALF_BUTTON_LINE - 160); ImGui::Text("Gadget: %s", (selectedGadgetIndex >= 0 && selectedGadgetIndex < gadgetNames.size()) ? gadgetNames[selectedGadgetIndex].c_str() : "None selected"); float half_width = (item_width - ImGui::GetStyle().ItemSpacing.x) / 2.0f; if (ImGui::CustomButton("##spawngadget", "Spawn on Self", half_width, 30)) { if (selectedGadgetIndex >= 0) { strncpy(Variables::spawner_prefab_buffer, gadgetNames[selectedGadgetIndex].c_str(), sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 1; Variables::spawner_ammo_in_clip = 999; Variables::spawner_max_ammo = 999; Variables::SpawnItem = true; } } ImGui::SameLine(); if (ImGui::CustomButton("##spawngadgetteam", "Spawn on Team", half_width, 30)) { if (selectedGadgetIndex >= 0) { strncpy(Variables::spawner_prefab_buffer, gadgetNames[selectedGadgetIndex].c_str(), sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 1; Variables::spawner_ammo_in_clip = 999; Variables::spawner_max_ammo = 999; Variables::SpawnItemTeammate = true; } } if (ImGui::CustomButton("##spawngadgetall", "Spawn on Everyone", item_width, 30)) { if (selectedGadgetIndex >= 0) { strncpy(Variables::spawner_prefab_buffer, gadgetNames[selectedGadgetIndex].c_str(), sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 1; Variables::spawner_ammo_in_clip = 999; Variables::spawner_max_ammo = 999; Variables::SpawnItemAll = true; } } } }
                                else if (selectedSpawnerCategory == 2) { static const char* consumableTypes[] = { "Medkit", "ArmorPlate" }; static int selectedConsumableType = 0; ImGui::SetNextItemWidth(item_width); ImGui::Combo("Consumable Type", &selectedConsumableType, consumableTypes, IM_ARRAYSIZE(consumableTypes)); ImGui::Spacing(); float half_width = (item_width - ImGui::GetStyle().ItemSpacing.x) / 2.0f; if (ImGui::CustomButton("##spawnconsumable", "Spawn on Self", half_width, 30)) { const char* prefabName = (selectedConsumableType == 0) ? "Medkit" : "ArmorPlate"; strncpy(Variables::spawner_prefab_buffer, prefabName, sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 3; Variables::SpawnItem = true; } ImGui::SameLine(); if (ImGui::CustomButton("##spawnconsumableteam", "Spawn on Team", half_width, 30)) { const char* prefabName = (selectedConsumableType == 0) ? "Medkit" : "ArmorPlate"; strncpy(Variables::spawner_prefab_buffer, prefabName, sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 3; Variables::SpawnItemTeammate = true; } if (ImGui::CustomButton("##spawnconsumableall", "Spawn on Everyone", item_width, 30)) { const char* prefabName = (selectedConsumableType == 0) ? "Medkit" : "ArmorPlate"; strncpy(Variables::spawner_prefab_buffer, prefabName, sizeof(Variables::spawner_prefab_buffer) - 1); Variables::spawner_selected_type_index = 3; Variables::SpawnItemAll = true; } }
                            }
                            ImGui::EndCustomChild();

                            // --- BOTTOM RIGHT CHILD: KIT PRESETS ---
                            if (ImGui::BeginCustomChild("Kit Presets", ImVec2(colWidth, rightChildHeight - 60)))
                            {
                                float item_width = ImGui::GetContentRegionAvail().x;
                                static std::vector<std::string> kitPresetList;
                                static int selectedKitPresetIndex = 0;
                                static char newKitPresetNameBuffer[128] = "";
                                static bool presetsLoaded = false;
                                if (!presetsLoaded) { kitPresetList = ConfigManager::ListKitPresets(); presetsLoaded = true; }

                               
                                auto getter = [](void* d, int i) -> const char* { auto* v = static_cast<std::vector<std::string>*>(d); if (i >= 0 && i < v->size()) return v->at(i).c_str(); return ""; };
                                if (!kitPresetList.empty()) {
                                    if (selectedKitPresetIndex >= kitPresetList.size()) selectedKitPresetIndex = 0;
                                    ImGui::SetNextItemWidth(item_width);
                                    ImGui::Combo("Kit Presets:", &selectedKitPresetIndex, getter, &kitPresetList, (int)kitPresetList.size());
                                }
                                else { ImGui::TextDisabled("No presets saved."); }

                                float third_width = (item_width - ImGui::GetStyle().ItemSpacing.x * 2) / 3.0f;
                                if (ImGui::CustomButton("##loadkitpreset", "Load", third_width, 28.f)) {
                                    if (!kitPresetList.empty()) {
                                        if (ConfigManager::LoadKitPreset(kitPresetList[selectedKitPresetIndex], Variables::KitItems)) { ImGui::InsertNotification({ ImGuiToastType::Success, 3000, "Kit preset loaded!" }); }
                                        else { ImGui::InsertNotification({ ImGuiToastType::Error, 3000, "Failed to load kit preset." }); }
                                    }
                                }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##refreshkitpreset", "Refresh", third_width, 28.f)) { kitPresetList = ConfigManager::ListKitPresets(); }
                                ImGui::SameLine();
                                if (ImGui::CustomButton("##deletekitpreset", "Delete", third_width, 28.f)) {
                                    if (!kitPresetList.empty()) {
                                        ConfigManager::DeleteKitPreset(kitPresetList[selectedKitPresetIndex]);
                                        kitPresetList = ConfigManager::ListKitPresets();
                                        if (selectedKitPresetIndex >= kitPresetList.size()) selectedKitPresetIndex = 0;
                                        ImGui::InsertNotification({ ImGuiToastType::Success, 3000, "Kit preset deleted!" });
                                    }
                                }
                                ImGui::Spacing();
                                ImGui::CustomInputText("##newkitpresetname", "Preset Name", item_width, newKitPresetNameBuffer, sizeof(newKitPresetNameBuffer), ImGuiInputFlags_None);
                                if (ImGui::CustomButton("##savekitpreset", "Save Current Kit as Preset", item_width, 28.f)) {
                                    if (strlen(newKitPresetNameBuffer) > 0) {
                                        ConfigManager::SaveKitPreset(newKitPresetNameBuffer, Variables::KitItems);
                                        kitPresetList = ConfigManager::ListKitPresets();
                                        newKitPresetNameBuffer[0] = '\0';
                                        ImGui::InsertNotification({ ImGuiToastType::Success, 3000, "Kit preset saved!" });
                                    }
                                    else { ImGui::InsertNotification({ ImGuiToastType::Error, 3000, "Please enter a preset name!" }); }
                                }
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    case S_MODS:
                    {
                        ImGui::BeginGroup(); // Column 1
                        {
                            if (ImGui::BeginCustomChild("Visuals", ImVec2(colWidth, contentHeight - 50)))
                            {
                                float item_width = ImGui::GetContentRegionAvail().x;
                               ImGui::Text("Visuals"); ImGui::CustomCheckbox("Enable ESP", &Variables::ESP_Enabled); ImGui::Spacing();
                                ImGui::CustomCheckbox("Box ESP", &Variables::ESP_Box);  const char* boxTypes[] = { "Full", "Corner" }; ImGui::SetNextItemWidth(item_width); ImGui::Combo("Box Type", &Variables::ESP_BoxType, boxTypes, IM_ARRAYSIZE(boxTypes));
                                ImGui::CustomCheckbox("Snaplines", &Variables::ESP_Snaplines);  const char* snaplinePositions[] = { "Bottom", "Center", "Top" }; ImGui::SetNextItemWidth(item_width); ImGui::Combo("Snapline Position", &Variables::ESP_SnaplinePos, snaplinePositions, IM_ARRAYSIZE(snaplinePositions)); 
                                ImGui::CustomCheckbox("Player Names", &Variables::ESP_Names);
                                
                                ImGui::CustomCheckbox("Show Teammates", &Variables::ESP_Teammates);
                                ImGui::Text("Gameplay Mods");
                                ImGui::CustomCheckbox("Triggerbot", &Variables::Triggerbot_Enabled);

                                ImGui::CustomCheckbox("Fly", &Variables::EnableFly);
                                ImGui::Spacing();  
                                ImGui::Text("Fly Speed");
                                ImGui::SliderFloat("##flyspeed", &Variables::FlySpeed, 0.1f, 10.0f, "%.1f"); 
                                ImGui::Spacing();
                                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Controls: WASD, Up: Space, Down: Ctrl");
                            }
                            ImGui::EndCustomChild();
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(0, childGap);
                        ImGui::BeginGroup(); // Column 2
                        {
                            if (ImGui::BeginCustomChild("Account Spoofer", ImVec2(colWidth, (contentHeight / 2.f) - (childGap / 2.f) + 130)))
                            {
                                const float buttonWidth = ImGui::GetContentRegionAvail().x - 10.f;
                                const float halfButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

                                ImGui::Text("Player ID to Spoof"); ImGui::CustomInputText("##spoofidinput", "", buttonWidth, Variables::SpoofIDBuffer, 20, ImGuiInputTextFlags_None);
                                if (ImGui::CustomButton("##GetPlayerProgress", "Steal Progress", buttonWidth, 30)) { Variables::SpoofID = atoi(Variables::SpoofIDBuffer); Variables::GetPlayerProgress = true; }
                                if (ImGui::CustomButton("##ApplyPlayerProgress", "Apply Progress", buttonWidth, 30)) { Variables::ApplyPlayerProgress = true; }

                                ImGui::Separator();
                                const char* slotItems[] = { "None", "Weapons", "Currency", "Username", "Custom Slots" };
                                ImGui::Combo("Progress to Edit", &Variables::selectedSlotIndex, slotItems, IM_ARRAYSIZE(slotItems));
                                ImGui::Spacing();

                                if (Variables::selectedSlotIndex == 1) { if (Variables::savedPlayerProgressJson.empty()) { ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "You must steal progress first!"); } else { ImGui::Text("Set All Weapon Levels"); ImGui::CustomInputInt("##weaplevel", "", &Variables::weaponEditLevel, 0, 0, ImGuiInputFlags_None, halfButtonWidth); ImGui::Text("Set All Weapon Rarities"); ImGui::CustomInputInt("##weaprarity", "", &Variables::weaponEditRarity, 0, 0, ImGuiInputFlags_None, halfButtonWidth); } }
                                else if (Variables::selectedSlotIndex == 2) { ImGui::Text("Coins"); ImGui::CustomInputInt("##coins", "", &Variables::currencyEditCoins, 0, 0, ImGuiInputFlags_None, halfButtonWidth); ImGui::Text("Gems"); ImGui::CustomInputInt("##gems", "", &Variables::currencyEditGems, 0, 0, ImGuiInputFlags_None, halfButtonWidth); }
                                else if (Variables::selectedSlotIndex == 3) { if (Variables::savedPlayerProgressJson.empty()) { ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "You must steal progress first!"); } else { ImGui::Text("Username"); ImGui::CustomInputText("##usernameedit", "", halfButtonWidth, Variables::usernameEditBuffer, 100, ImGuiInputTextFlags_None); } }
                                else if (Variables::selectedSlotIndex == 4) { ImGui::Text("Slot Json:"); ImGui::CustomInputText("##customslotsinput", "", buttonWidth, Variables::customSlotsBuffer, sizeof(Variables::customSlotsBuffer), ImGuiInputFlags_None); ImGui::TextWrapped("Note: Please only use Custom Slot if you know what you are doing! This will not ban you, but could make you restart."); }
                                if (Variables::selectedSlotIndex > 0) { if (ImGui::CustomButton("##applyslotchanges", "Apply Edited Progress", buttonWidth, 30)) { Variables::applySlotChanges = true; } }

                                ImGui::Separator();
                                if (ImGui::CustomButton("##resetSlots", "Reset All Progress", 200, 30)) { Variables::ResetSlots = true; } ImGui::SameLine(); ImGui::CustomCheckbox("Safe Mode", &Variables::SafeMode);
                            }
                            ImGui::EndCustomChild();

                            
                        }
                        ImGui::EndGroup();
                    }
                    break;
                    }
                }
                break;
                case C_MISC:
                {
                    switch ((MiscSubCategory)sub_cat)
                    {
                    case S_GIFTING:
                    {
                        //if (stdvoid::subscriptionType.find("+") == std::string::npos) { if (ImGui::BeginCustomChild("Access Denied", ImVec2(contentWidth, contentHeight))) { ImGui::Text("This is for Nova+ users only."); ImGui::Text("Please contact Leminare if you wish to upgrade."); } ImGui::EndCustomChild(); }
                        //else if (!GiftingData::isReady || !WeaponData::isReady) { if (ImGui::BeginCustomChild("Loading", ImVec2(contentWidth, contentHeight))) { ImGui::Text("Loading gifting data..."); } ImGui::EndCustomChild(); }
                        //else
                        //{
                            static int selectedGiftingCategoryIndex = 0; static int selectedGiftingItemIndex = -1; static int giftingItemAmount = 1; static char giftingItemSearchBuffer[128] = ""; static std::map<int, int> currentGift; static std::vector<std::string> giftingPresetList; static int selectedGiftingPresetIndex = 0; static char newGiftingPresetNameBuffer[128] = ""; static char importGiftingPresetBuffer[100000] = ""; static std::vector<std::string> localGiftingCategories; static bool localListInitialized = false;
                            if (GiftingData::isReady && !localListInitialized) { localGiftingCategories.push_back("Weapons"); localGiftingCategories.push_back("Weapon Parts"); localGiftingCategories.insert(localGiftingCategories.end(), GiftingData::categoryNames->begin(), GiftingData::categoryNames->end()); localListInitialized = true; }
                            static bool presetsLoaded = false; if (!presetsLoaded) { giftingPresetList = ConfigManager::ListGiftingPresets(); presetsLoaded = true; }
                            auto getter = [](void* data, int idx) -> const char* { auto* vec = static_cast<std::vector<std::string>*>(data); if (vec && idx >= 0 && idx < (int)vec->size()) { return (*vec)[idx].c_str(); } return ""; };
                            const float top_child_height = 290.f;

                            ImGui::BeginGroup(); // Column 1
                            {
                                if (ImGui::BeginCustomChild("Gift Maker", ImVec2(colWidth, top_child_height)))
                                {
                                    if (ImGui::Combo("Category", &selectedGiftingCategoryIndex, getter, &localGiftingCategories, (int)localGiftingCategories.size())) { selectedGiftingItemIndex = -1; giftingItemSearchBuffer[0] = '\0'; const std::string& categoryName = localGiftingCategories[selectedGiftingCategoryIndex]; if (categoryName == "Weapons") giftingItemAmount = 1; else if (categoryName == "Weapon Parts") giftingItemAmount = 250; else if (categoryName == "ModulePoint") giftingItemAmount = 2500; else if (categoryName == "Pet") giftingItemAmount = 255; else if (categoryName == "Free Upgrade" || categoryName == "Currency") giftingItemAmount = 100; else giftingItemAmount = 1; }
                                    const std::string& currentCategoryName = localGiftingCategories[selectedGiftingCategoryIndex];
                                    std::vector<std::string> itemNames; if (currentCategoryName == "Weapons") { if (WeaponData::names) itemNames = *WeaponData::names; }
                                    else if (currentCategoryName == "Weapon Parts") { if (WeaponData::craftableNames) itemNames = *WeaponData::craftableNames; }
                                    else if (GiftingData::giftingCategories->count(currentCategoryName)) { for (const auto& item : (*GiftingData::giftingCategories)[currentCategoryName]) { itemNames.push_back(item.name); } }
                                    if (currentCategoryName == "ModulePoint") { if (ImGui::CustomButton("##addAllModulesToGift", "Add All Modules", colWidth - 20.f, 30)) { if (GiftingData::giftingCategories->count("ModulePoint")) { for (const auto& item : (*GiftingData::giftingCategories)["ModulePoint"]) { currentGift[std::stoi(item.id)] = giftingItemAmount; } } } }
                                    else { ImGui::SearchableCombo("Item", &selectedGiftingItemIndex, itemNames, giftingItemSearchBuffer, sizeof(giftingItemSearchBuffer), colWidth - 20.f - 160.f); }
                                    ImGui::CustomInputInt("Amount", "", &giftingItemAmount, 1, 100000, ImGuiInputFlags_None, 150);
                                    if (ImGui::CustomButton("##addToGift", "Add To Gift", 150, 30)) { if (selectedGiftingItemIndex >= 0 && selectedGiftingItemIndex < itemNames.size()) { int item_id_to_add = -1; if (currentCategoryName == "Weapons") { const auto* weapon = WeaponData::FindByName(itemNames[selectedGiftingItemIndex]); if (weapon) item_id_to_add = weapon->Index; } else if (currentCategoryName == "Weapon Parts") { const std::string& name_to_find = itemNames[selectedGiftingItemIndex]; for (const auto& craftable_weapon : *WeaponData::allCraftableWeapons) { if (craftable_weapon.Name == name_to_find) { item_id_to_add = craftable_weapon.Index; break; } } } else { if (GiftingData::giftingCategories->count(currentCategoryName)) { const auto& items = (*GiftingData::giftingCategories)[currentCategoryName]; if (selectedGiftingItemIndex < items.size()) { item_id_to_add = std::stoi(items[selectedGiftingItemIndex].id); } } } if (item_id_to_add != -1) { currentGift[item_id_to_add] = giftingItemAmount; } } }
                                    ImGui::SameLine(); if (ImGui::CustomButton("##clearGift", "Clear Gift", 150, 30)) { currentGift.clear(); }
                                    ImGui::Separator(); ImGui::Text("Current Gift:");
                                    std::string giftContentStr; for (auto it = currentGift.begin(); it != currentGift.end(); ++it) { giftContentStr += std::to_string(it->first) + ":" + std::to_string(it->second); if (std::next(it) != currentGift.end()) giftContentStr += ", "; }
                                    std::string fullStringToDisplay = "[" + giftContentStr + "]"; float textRegionHeight = ImGui::GetTextLineHeightWithSpacing() * 1.5f; ImGui::BeginChild("##GiftTextScroller", ImVec2(0, textRegionHeight), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar); ImGui::TextUnformatted(fullStringToDisplay.c_str()); ImGui::EndChild();
                                    ImGui::Separator(); if (ImGui::CustomButton("##addgiftpass", "Add Gift Pass", 150, 30)) { Variables::currentGiftItems.clear(); for (const auto& pair : currentGift) { Variables::currentGiftItems.push_back(std::to_string(pair.first) + ":" + std::to_string(pair.second)); } Variables::GiftingPassSender = true; }
                                    ImGui::SameLine();
                                    if (ImGui::CustomButton("##addtestgift", "Test Purchased", 150, 30))
                                    {
                                        Variables::currentGiftItems.clear();
                                        for (const auto& pair : currentGift)
                                        {
                                            Variables::currentGiftItems.push_back(std::to_string(pair.first) + ":" + std::to_string(pair.second));
                                        }
                                        Variables::GiftTester = true;
                                    }
                                }

                                ImGui::EndCustomChild();
                            }
                            ImGui::EndGroup();
                            ImGui::SameLine(0, childGap);
                            ImGui::BeginGroup(); // Column 2
                            {
                                if (ImGui::BeginCustomChild("Gift Settings", ImVec2(colWidth, top_child_height)))
                                {
                                    if (!giftingPresetList.empty()) { if (selectedGiftingPresetIndex >= giftingPresetList.size()) selectedGiftingPresetIndex = 0; ImGui::Combo("Presets", &selectedGiftingPresetIndex, getter, &giftingPresetList, (int)giftingPresetList.size()); }
                                    else { ImGui::TextDisabled("No presets saved."); }
                                    float half_width = (colWidth - 20.f - ImGui::GetStyle().ItemSpacing.x) / 2.f;
                                    if (ImGui::CustomButton("##load_preset", "Load Preset", half_width, 28)) { if (!giftingPresetList.empty() && selectedGiftingPresetIndex < giftingPresetList.size()) { std::string data = ConfigManager::LoadGiftingPreset(giftingPresetList[selectedGiftingPresetIndex]); currentGift.clear(); size_t start_pos = 0; while (start_pos < data.length()) { size_t comma_pos = data.find(',', start_pos); if (comma_pos == std::string::npos) comma_pos = data.length(); std::string segment = data.substr(start_pos, comma_pos - start_pos); size_t colon_pos = segment.find(':'); if (colon_pos != std::string::npos) { try { currentGift[std::stoi(segment.substr(0, colon_pos))] = std::stoi(segment.substr(colon_pos + 1)); } catch (...) {} } start_pos = comma_pos + 1; } } }
                                    ImGui::SameLine(); if (ImGui::CustomButton("##delete_preset", "Delete Preset", half_width, 28)) { if (!giftingPresetList.empty()) { ConfigManager::DeleteGiftingPreset(giftingPresetList[selectedGiftingPresetIndex]); giftingPresetList = ConfigManager::ListGiftingPresets(); selectedGiftingPresetIndex = 0; } }
                                    ImGui::Separator(); ImGui::CustomInputText("##newgiftingpreset", "Preset Name", colWidth - 20.f, newGiftingPresetNameBuffer, sizeof(newGiftingPresetNameBuffer), 0);
                                    if (ImGui::CustomButton("##savegiftingpreset", "Save as New Preset", colWidth - 20.f, 28)) { if (strlen(newGiftingPresetNameBuffer) > 0) { std::string data; for (auto it = currentGift.begin(); it != currentGift.end(); ++it) { data += std::to_string(it->first) + ":" + std::to_string(it->second); if (std::next(it) != currentGift.end()) data += ","; } ConfigManager::SaveGiftingPreset(newGiftingPresetNameBuffer, data); giftingPresetList = ConfigManager::ListGiftingPresets(); newGiftingPresetNameBuffer[0] = '\0'; } }
                                    ImGui::Separator(); ImGui::Text("Import / Export");
                                    ImGui::CustomInputText("##importGiftPreset", "", colWidth - 20.f, importGiftingPresetBuffer, sizeof(importGiftingPresetBuffer), 0);
                                    if (ImGui::CustomButton("##uploadPreset", "Import from Text", half_width, 28)) { std::string importStr(importGiftingPresetBuffer); size_t bracket_start = importStr.find('['); size_t bracket_end = importStr.find(']'); if (bracket_start != std::string::npos && bracket_end != std::string::npos) { std::string name = importStr.substr(0, bracket_start); std::string data = importStr.substr(bracket_start + 1, bracket_end - bracket_start - 1); ConfigManager::SaveGiftingPreset(name, data); giftingPresetList = ConfigManager::ListGiftingPresets(); } }
                                    ImGui::SameLine(); if (ImGui::CustomButton("##exportPreset", "Export to Clipboard", half_width, 28)) { if (!giftingPresetList.empty() && selectedGiftingPresetIndex < giftingPresetList.size()) { std::string name = giftingPresetList[selectedGiftingPresetIndex]; std::string data = ConfigManager::LoadGiftingPreset(name); std::string exportStr = name + "[" + data + "]"; ImGui::SetClipboardText(exportStr.c_str()); } }
                                }
                                ImGui::EndCustomChild();
                            }
                            ImGui::EndGroup();

                            // Bottom child spans both columns
                            if (ImGui::BeginCustomChild("Gifting Notes/Instructions", ImVec2(contentWidth, contentHeight - top_child_height - childGap)))
                            {
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 1.0f, 0.6f, 1.0f)); ImGui::TextWrapped("NOTE: Do NOT add an item to the gift if the other person ALREADY owns it. Things like modules and currency are fine, but do NOT do weapons, wear, or gadgets!"); ImGui::PopStyleColor();
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 0.4f, 1.0f)); ImGui::TextWrapped("NOTE 2: For Currency its HIGHLY Recommended to not go over 10k. If you want to send over 10k go to the Main Adder tab and select 'Coins and Gems'. EACH ONE OF These give 2k Coins, Gems, PP Tickets, and Coupons. Sending 50 of these for 100k of each is undetected, and any amount is fine!"); ImGui::PopStyleColor();
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 0.6f, 0.2f, 1.0f)); ImGui::TextWrapped("NOTE 3: Do NOT include any item you already own. The best way to set this up is make a new lvl 15 account, don't add anything to it, and send your gifts from it. If you already own an item you try to gift, it will just say 'purchased' and not let you buy it."); ImGui::PopStyleColor();
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.1f, 0.4f, 0.1f, 1.0f)); ImGui::TextWrapped("INSTRUCTIONS: Get the gift you want to send ready, then press 'Add Gift Pass'. This adds it to your Pixel Pass. Go there and the gift will be $1. Click the gift icon on it and select your friend. Then buy it. You have successfully gifted your friend/customer!"); ImGui::PopStyleColor();
                            }
                            ImGui::EndCustomChild();
                      //  }
                    }
                    break;
                    case S_WEBSOCKET_CMD:
                    {
                        if (ImGui::BeginCustomChild("Socket", ImVec2(contentWidth, contentHeight)))
                        {
                            ImGui::Text("Event Name"); ImGui::CustomInputText("##eventName", "", contentWidth - 20.f, Variables::EventInput, 100, ImGuiInputFlags_None);
                            ImGui::Text("Command"); ImGui::CustomInputText("##command", "", contentWidth - 20.f, Variables::CommandInput, 1000000, ImGuiInputFlags_None); ImGui::Spacing();
                            if (ImGui::CustomButton("##sendCommand", "Send Command", contentWidth - 20.f, 30)) { Variables::SendCommand = true; }
                            if (ImGui::CustomButton("##reload", "Reload Socket", contentWidth - 20.f, 30)) { Variables::ReloadSocket = true; }
                            //ImGui::CustomCheckbox("Rape Players", &Variables::PlayerDown);
                            if (ImGui::CustomButton("##offeritemtypedump", "Dump OIT's", contentWidth - 20.f, 30)) { Variables::DumpOfferItemTypes = true; }
                            if (ImGui::CustomButton("##offeritemtypedump1111", "test", contentWidth - 20.f, 30)) { Variables::GiftTest = true; }
                           // if (ImGui::CustomButton("##1", "newtest", contentWidth - 20.f, 30)) { Variables::DumpShadersOnce = true; } ImGui::Spacing();
                            ImGui::CustomCheckbox("Auto-Reload", &Variables::AutoReload);
                            ImGui::Text("Do not use custom commands if you do not know what you are doing.");
                        }
                        ImGui::EndCustomChild();
                    }
                    break;
                    }
                }
                break;
                case C_SETTINGS:
                {
                    switch ((SettingsSubCategory)sub_cat)
                    {
                    case S_ACCOUNT_INFO:
                    {
                        // --- Existing Account Info Child ---
                        if (ImGui::BeginCustomChild("Account Information", ImVec2(contentWidth, 235)))
                        {
                            ImGui::Text("Username:"); ImGui::TextColored(ImColor(ThemeColor.x, ThemeColor.y, ThemeColor.z, MenuAlpha).Value, stdvoid::username.c_str()); ImGui::Separator(); ImGui::Spacing();
                            ImGui::Text("Subscription Type:"); ImGui::TextColored(ImColor(ThemeColor.x, ThemeColor.y, ThemeColor.z, MenuAlpha).Value, stdvoid::subscriptionType.c_str()); ImGui::Separator(); ImGui::Spacing();
                            ImGui::Text("Subscription Expiry:"); ImGui::TextColored(ImColor(ThemeColor.x, ThemeColor.y, ThemeColor.z, MenuAlpha).Value, stdvoid::subscriptionExpiry.c_str()); ImGui::Separator(); ImGui::Spacing();
                            if (ImGui::CustomButton("##logout", "Logout", 200, 30)) { Security::ClearCredentialsFromRegistry(); exit(0); } ImGui::SameLine(); ImGui::TextDisabled("(This will close the game)");
                        }
                        ImGui::EndCustomChild();

                        // --- NEW: Token Manager Child ---
                        ImGui::Spacing();
                        if (ImGui::BeginCustomChild("Token Manager", ImVec2(contentWidth, 160)))
                        {
                            // Input Field
                            // We use a static buffer for ImGui Input, then assign it to your std::string variable
                            static char tokenBuffer[512] = "";
                            ImGui::Text("Token Input:");
                            ImGui::SameLine();
                            if (ImGui::CustomInputText("##tokeninput", "Paste Token Here", contentWidth -20, tokenBuffer, sizeof(tokenBuffer), 0)) {
                                Variables::AUTH_PlayerToken = tokenBuffer;
                            }

                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();

                            // Output Token Button
                            if (ImGui::CustomButton("##outputtoken", "Output Token", contentWidth - 20, 35)) {
                                Variables::OutputTokenTrigger = true;
                            }
                            ImGui::SameLine();
                            ImGui::TextDisabled("(Check Console)");

                            ImGui::Spacing();

                            // Login Button
                            if (ImGui::CustomButton("##logintoken", "Login with Token", contentWidth - 20, 35)) {
                                Variables::TokenLogin = true;
                            }
                            ImGui::SameLine();
                            ImGui::TextDisabled("(Resets Connection)");
                        }
                        ImGui::EndCustomChild();
                    }
                    break;
                    case S_THEME:
                    {
                        if (ImGui::BeginCustomChild("Theme & Configs", ImVec2(contentWidth, contentHeight)))
                        {
                            ImGui::Text("Theme Colors");
                            ImGui::ColorEdit4("Glow Color", &GlowColor.x, ImGuiColorEditFlags_NoInputs);
                            ImGui::ColorEdit4("Theme Color", &ThemeColor.x, ImGuiColorEditFlags_NoInputs);
                            ImGui::ColorEdit4("Decoration Color", &DecorationColor.x, ImGuiColorEditFlags_NoInputs);

                            ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
                            ImGui::Text("Glow Settings");
                            ImGui::SliderFloat("Glow Range", &Variables::glow_range, 5.0f, 100.0f, "%.0f");
                            ImGui::SliderFloat("Glow Intensity", &Variables::glow_intensity, 0.0f, 1.0f, "%.2f");

                            ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
                            ImGui::Text("Config Management");
                            auto getter = [](void* d, int i) -> const char* { auto* v = static_cast<std::vector<std::string>*>(d); if (i >= 0 && i < (int)v->size()) return v->at(i).c_str(); return ""; };
                            if (!configList.empty()) { if (selectedConfigIndex >= (int)configList.size()) selectedConfigIndex = 0; ImGui::Combo("    ", &selectedConfigIndex, getter, &configList, (int)configList.size()); }
                            else { ImGui::TextDisabled("No configs saved."); }
                            float button_width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                            if (ImGui::CustomButton("##loadconfigbutton", "Load Config", button_width, 28.f)) { if (!configList.empty() && selectedConfigIndex < (int)configList.size()) ConfigManager::LoadNamedTheme(configList[selectedConfigIndex], GlowColor, ThemeColor, DecorationColor); }
                            ImGui::SameLine(); if (ImGui::CustomButton("##refreshbutton", "Refresh", button_width, 28.f)) { configList = ConfigManager::ListThemes(); }
                            ImGui::CustomInputText("##newconfigname", "New Config Name", HALF_BUTTON_LINE, configNameBuffer, sizeof(configNameBuffer), ImGuiInputFlags_None);
                            if (ImGui::CustomButton("##savenewconfigbutton", "Save New Config", button_width, 28.f)) { if (strlen(configNameBuffer) > 0) { ConfigManager::SaveNamedTheme(configNameBuffer, GlowColor, ThemeColor, DecorationColor); configList = ConfigManager::ListThemes(); memset(configNameBuffer, 0, sizeof(configNameBuffer)); } }
                            ImGui::SameLine(); if (ImGui::CustomButton("##applydefaultconfig", "Apply Default Config", button_width, 28.f)) { if (!configList.empty() && selectedConfigIndex < (int)configList.size()) { ConfigManager::SaveDefaultTheme(configList[selectedConfigIndex]); } }
                            const std::vector<std::string> defaultThemeNames = { "Default", "Azure", "Emerald", "Amethyst", "Gold", "Magenta", "Cyan", "Arctic", "Crimson", "Lavender", "Orange" };
                            bool is_custom_theme = !configList.empty() && selectedConfigIndex < (int)configList.size() && std::find(defaultThemeNames.begin(), defaultThemeNames.end(), configList[selectedConfigIndex]) == defaultThemeNames.end();
                            if (is_custom_theme) { if (ImGui::CustomButton("##deleteconfig", "Delete Config", ImGui::GetContentRegionAvail().x, 28.f)) { ConfigManager::DeleteNamedTheme(configList[selectedConfigIndex]); configList = ConfigManager::ListThemes(); if (selectedConfigIndex >= (int)configList.size()) selectedConfigIndex = 0; std::string defaultThemeName = ConfigManager::LoadDefaultTheme(); if (!ConfigManager::LoadNamedTheme(defaultThemeName, GlowColor, ThemeColor, DecorationColor)) { ConfigManager::LoadNamedTheme("Default", GlowColor, ThemeColor, DecorationColor); defaultThemeName = "Default"; } auto it = std::find(configList.begin(), configList.end(), defaultThemeName); if (it != configList.end()) selectedConfigIndex = (int)std::distance(configList.begin(), it); } }
                        }
                        ImGui::EndCustomChild();
                    }
                    break;
                    case S_EFFECTS:
                    {
                        if (ImGui::BeginCustomChild("Background Effects", ImVec2(contentWidth, contentHeight)))
                        {
                            ImGui::Text("Background Effect"); ImGui::Spacing(); ImGui::CustomCheckbox("Enable Dim Overlay", &Variables::Background);  ImGui::SetNextItemWidth(-1); ImGui::CustomSliderFloat("Dim Opacity", &TargetDimAlpha, 0.0f, 1.0f, "%.2f"); ImGui::Spacing();
                            float button_width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f; ImGui::Text("Effect Type");
                            const char* effectNames[] = { "Nexus", "Snowflakes", "None" };
                            ImGui::Combo("      ", &selectedEffect, effectNames, IM_ARRAYSIZE(effectNames));
                            if (ImGui::CustomButton("##setdefault", "Set as Default", button_width, 28.f)) { ConfigManager::SaveDefaultEffect(selectedEffect); }
                        }
                        ImGui::EndCustomChild();
                    }
                    break;
                    }
                }
                break;
                }
            }
            ImGui::EndChild(); // End ContentRegion
        }
        ImGui::End();
        ImGui::PopStyleVar(2); // Pop WindowRounding, WindowPadding
        ImGui::PopStyleColor(); // Pop WindowBg
    }

    if (MenuAlpha > 0.f)
    {
        auto bg_draw_list = ImGui::GetBackgroundDrawList();
        auto time = ImGui::GetTime();
        ImColor decoration_color(DecorationColor.x, DecorationColor.y, DecorationColor.z, DecorationColor.w * MenuAlpha);
        const float deltaTime = ImGui::GetIO().DeltaTime;

        if (selectedEffect == 0) bEnableNexus = true; else bEnableNexus = false;
        if (selectedEffect == 1) bEnableSnowflakes = true; else bEnableSnowflakes = false;

        if (bEnableNexus)
        {
            float dist = 175.f; float pulse = (sinf(time * 4.0f) + 1.0f) * 0.5f;
            ImVec4 color_main = decoration_color.Value;
            ImVec4 color_glow = ImVec4(color_main.x, color_main.y, color_main.z, color_main.w * 0.4f);
            ImVec4 color_bright = ImVec4(ImMin(1.0f, color_main.x + 0.3f), ImMin(1.0f, color_main.y + 0.3f), ImMin(1.0f, color_main.z + 0.3f), color_main.w);
            for (size_t i = 0; i < BackgroundEffects::nexusParticles.size(); ++i) {
                auto& p1 = BackgroundEffects::nexusParticles[i];
                p1.pos.x += p1.velocity.x * deltaTime; p1.pos.y += p1.velocity.y * deltaTime;
                if (p1.pos.x < 0 || p1.pos.x > bancommand.WIDTH) { p1.velocity.x *= -1; p1.pos.x = Clamp(p1.pos.x, 0.f, (float)bancommand.WIDTH); }
                if (p1.pos.y < 0 || p1.pos.y > bancommand.HEIGHT) { p1.velocity.y *= -1; p1.pos.y = Clamp(p1.pos.y, 0.f, (float)bancommand.HEIGHT); }
                float d_m = std::hypot(p1.pos.x - ImGui::GetMousePos().x, p1.pos.y - ImGui::GetMousePos().y);
                if (d_m < dist) { float alpha_factor = (1.f - d_m / dist); bg_draw_list->AddLine(p1.pos, ImGui::GetMousePos(), ImColor(color_glow.x, color_glow.y, color_glow.z, color_glow.w * alpha_factor * MenuAlpha), 3.0f + pulse * 3.0f); bg_draw_list->AddLine(p1.pos, ImGui::GetMousePos(), ImColor(color_bright.x, color_bright.y, color_bright.z, color_bright.w * alpha_factor * MenuAlpha), 1.5f); }
                for (size_t j = i + 1; j < BackgroundEffects::nexusParticles.size(); ++j) {
                    auto& p2 = BackgroundEffects::nexusParticles[j];
                    float d_p = std::hypot(p1.pos.x - p2.pos.x, p1.pos.y - p2.pos.y);
                    if (d_p < dist) { float alpha_factor = (1.f - d_p / dist) * 0.6f; bg_draw_list->AddLine(p1.pos, p2.pos, ImColor(color_glow.x, color_glow.y, color_glow.z, color_glow.w * alpha_factor * MenuAlpha), 2.0f + pulse * 2.0f); bg_draw_list->AddLine(p1.pos, p2.pos, ImColor(color_bright.x, color_bright.y, color_bright.z, color_bright.w * alpha_factor * MenuAlpha), 1.0f); }
                }
            }
        }
        // CLEAN COZY SNOWFALL - Bigger flakes: dots, 4-point, and 6-point
        if (bEnableSnowflakes) {
            static bool initialized = false;
            static float wind_time = 0.0f;

            // AUTO-INITIALIZE
            if (!initialized || snow_particles.empty()) {
                snow_particles.clear();
                snow_particles.reserve(1000);

                for (int i = 0; i < 1000; i++) {
                    SnowParticle flake;
                    flake.pos = ImVec2(
                        (float)(rand() % (int)bancommand.WIDTH),
                        (float)(rand() % (int)bancommand.HEIGHT)
                    );

                    flake.depth = 0.2f + ((float)rand() / RAND_MAX) * 0.8f;

                    // BIGGER SIZE distribution: 60% dots, 25% 4-point, 15% 6-point
                    float size_roll = (float)rand() / RAND_MAX;
                    if (size_roll < 0.60f) {
                        // Small dots (60%) - BIGGER now!
                        flake.size = 1.5f + ((float)rand() / RAND_MAX) * 1.5f; // 1.5-3.0px (was 1.0-2.2)
                    }
                    else if (size_roll < 0.85f) {
                        // Medium 4-point (25%) - BIGGER
                        flake.size = 3.2f + ((float)rand() / RAND_MAX) * 1.3f; // 3.2-4.5px
                    }
                    else {
                        // Large 6-point (15%) - BIGGER
                        flake.size = 4.8f + ((float)rand() / RAND_MAX) * 1.7f; // 4.8-6.5px
                    }

                    flake.speed = 40.0f + (flake.size * 12.0f) + ((float)rand() / RAND_MAX) * 30.0f;
                    flake.sway_speed = 0.5f + ((float)rand() / RAND_MAX) * 1.2f;
                    flake.sway_offset = ((float)rand() / RAND_MAX) * 6.28f;
                    flake.wind_resistance = 0.3f + ((float)rand() / RAND_MAX) * 0.7f;

                    snow_particles.push_back(flake);
                }

                initialized = true;
            }

            // STRONG WIND SYSTEM
            wind_time += deltaTime;

            float base_wind = 25.0f;
            float gust_1 = sinf(wind_time * 0.3f) * 20.0f;
            float gust_2 = sinf(wind_time * 0.8f) * 12.0f;
            float gust_3 = cosf(wind_time * 0.5f) * 8.0f;
            float total_wind = base_wind + gust_1 + gust_2 + gust_3;
            float mega_gust = sinf(wind_time * 0.15f) > 0.7f ? sinf(wind_time * 2.0f) * 15.0f : 0.0f;
            total_wind += mega_gust;

            for (auto& flake : snow_particles) {
                // Heavy gravity
                flake.pos.y += flake.speed * deltaTime;

                // Strong horizontal wind
                float wind_push = total_wind * flake.wind_resistance * flake.depth;
                flake.pos.x += wind_push * deltaTime;

                // Diagonal swirling
                float swirl = sinf(time * flake.sway_speed + flake.sway_offset) * 12.0f;
                flake.pos.x += swirl * deltaTime;

                // Upward lift during gusts
                if (mega_gust > 5.0f) {
                    flake.pos.y -= mega_gust * 0.3f * flake.wind_resistance * deltaTime;
                }

                // Wrapping with full coverage
                if (flake.pos.y > bancommand.HEIGHT + 10) {
                    flake.pos.y = -10;
                    flake.pos.x = (float)(rand() % (int)bancommand.WIDTH);
                }
                if (flake.pos.x > bancommand.WIDTH + 10) {
                    flake.pos.x = -10;
                    flake.pos.y = (float)(rand() % (int)bancommand.HEIGHT);
                }
                if (flake.pos.x < -10) {
                    flake.pos.x = bancommand.WIDTH + 10;
                    flake.pos.y = (float)(rand() % (int)bancommand.HEIGHT);
                }

                // Opacity with flickering
                float flicker = 0.9f + sinf(time * 3.0f + flake.sway_offset) * 0.1f;
                float opacity = (0.65f + (flake.depth * 0.35f)) * flicker;
                ImU32 snow_color = IM_COL32(255, 255, 255, (int)(opacity * 255 * MenuAlpha));

                // CLEAN RENDERING: Dots -> 4-point -> 6-point (NO 8-point!)
                if (flake.size >= 4.8f) {
                    // LARGE (15%): Clean 6-point star
                    float arm_len = flake.size * 0.65f;
                    ImVec2 center = flake.pos;

                    // 6 evenly spaced arms (60° apart)
                    for (int i = 0; i < 6; i++) {
                        float angle = (i * 3.14159f / 3.0f);
                        ImVec2 end = ImVec2(
                            center.x + cosf(angle) * arm_len,
                            center.y + sinf(angle) * arm_len
                        );
                        bg_draw_list->AddLine(center, end, snow_color, 1.2f); // Slightly thicker
                    }

                    // Center dot
                    bg_draw_list->AddCircleFilled(center, flake.size * 0.18f, snow_color, 8);

                }
                else if (flake.size >= 3.2f) {
                    // MEDIUM (25%): Simple clean 4-point star (+ shape)
                    float arm_len = flake.size * 0.7f;
                    ImVec2 center = flake.pos;

                    // Horizontal line
                    bg_draw_list->AddLine(
                        ImVec2(center.x - arm_len, center.y),
                        ImVec2(center.x + arm_len, center.y),
                        snow_color, 1.1f
                    );
                    // Vertical line
                    bg_draw_list->AddLine(
                        ImVec2(center.x, center.y - arm_len),
                        ImVec2(center.x, center.y + arm_len),
                        snow_color, 1.1f
                    );

                    // Center dot
                    bg_draw_list->AddCircleFilled(center, flake.size * 0.2f, snow_color, 8);

                }
                else {
                    // SMALL (60%): Clean dots - BIGGER and more visible!
                    bg_draw_list->AddCircleFilled(flake.pos, flake.size, snow_color, 8);
                }
            }
        }
        else {
            // Clear when disabled
            if (!snow_particles.empty()) {
                snow_particles.clear();
            }
        }
    }
       

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 5.f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(25.f / 255.f, 25.f / 255.f, 25.f / 255.f, 100.f / 255.f));
    ImGui::RenderNotifications();
    ImGui::PopStyleVar(1);
    ImGui::PopStyleColor(1);
    ImGui::EndFrame();
    ImGui::Render();

    context->OMSetRenderTargets(1, &targetview, NULL);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
