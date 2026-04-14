#pragma once

#include "../imgui.hpp"
#include "../imgui_internal.hpp"
#include "../../../../Cheat/Menu/Font/FontAwesome.hpp"
#include "../../../../Cheat/Menu/Font/Byte.hpp"

#include <cstdint>
#include <vector>
#include <string>
#include <chrono>
#include <functional>
#include <cstdarg>

// --- Configuration ---
constexpr int NOTIFY_MAX_MSG_LENGTH = 4096;
constexpr float NOTIFY_PADDING_X = 20.f;
constexpr float NOTIFY_PADDING_Y = 20.f;
constexpr float NOTIFY_PADDING_MESSAGE_Y = 10.f;
constexpr int NOTIFY_FADE_IN_OUT_TIME = 150;
constexpr int NOTIFY_DEFAULT_DISMISS = 3000;
constexpr float NOTIFY_BASE_ALPHA = 0.8f; // Base opacity for the notification background
constexpr bool NOTIFY_USE_SEPARATOR = true;
constexpr bool NOTIFY_USE_DISMISS_BUTTON = false;
constexpr int NOTIFY_RENDER_LIMIT = 5;
constexpr bool NOTIFY_RENDER_OUTSIDE_MAIN_WINDOW = true;
constexpr float NOTIFY_ACCENT_BAR_WIDTH = 5.f;

static const ImGuiWindowFlags NOTIFY_DEFAULT_TOAST_FLAGS =
ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDecoration |
ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus |
ImGuiWindowFlags_NoFocusOnAppearing;

#define NOTIFY_NULL_OR_EMPTY(str) (!str || !strlen(str))
#define NOTIFY_FORMAT(fn, format, ...) if (format) { \
    va_list args; va_start(args, format); fn(format, args, ##__VA_ARGS__); va_end(args); \
}

enum class ImGuiToastType : uint8_t {
    None, Success, Warning, Error, Info, COUNT
};

enum class ImGuiToastPhase : uint8_t {
    FadeIn, Wait, FadeOut, Expired, COUNT
};

enum class ImGuiToastPos : uint8_t {
    TopLeft, TopCenter, TopRight, BottomLeft, BottomCenter, BottomRight, Center, COUNT
};

class ImGuiToast {
private:
    ImGuiWindowFlags flags = NOTIFY_DEFAULT_TOAST_FLAGS;
    ImGuiToastType type = ImGuiToastType::None;
    std::string title;
    std::string content;
    int dismissTime = NOTIFY_DEFAULT_DISMISS;
    std::chrono::system_clock::time_point creationTime = std::chrono::system_clock::now();
    std::function<void()> onButtonPress = nullptr;
    std::string buttonLabel;

    void setText(std::string& target, const char* format, va_list args) {
        char buffer[NOTIFY_MAX_MSG_LENGTH];
        vsnprintf(buffer, sizeof(buffer), format, args);
        target = buffer;
    }

public:
    ImGuiToast(ImGuiToastType type, int dismissTime = NOTIFY_DEFAULT_DISMISS)
        : type(type), dismissTime(dismissTime) {
    }

    ImGuiToast(ImGuiToastType type, const char* format, ...)
        : ImGuiToast(type) {
        NOTIFY_FORMAT([this](const char* fmt, va_list args) {
            setText(content, fmt, args);
            }, format);
    }

    ImGuiToast(ImGuiToastType type, int dismissTime, const char* format, ...)
        : ImGuiToast(type, dismissTime) {
        NOTIFY_FORMAT([this](const char* fmt, va_list args) {
            setText(content, fmt, args);
            }, format);
    }

    ImGuiToast(ImGuiToastType type, int dismissTime, const char* buttonLabel,
        const std::function<void()>& onButtonPress, const char* format, ...)
        : ImGuiToast(type, dismissTime) {
        NOTIFY_FORMAT([this](const char* fmt, va_list args) {
            setText(content, fmt, args);
            }, format);
        this->onButtonPress = onButtonPress;
        this->buttonLabel = buttonLabel;
    }

    void setTitle(const char* format, ...) {
        NOTIFY_FORMAT([this](const char* fmt, va_list args) {
            setText(title, fmt, args);
            }, format);
    }

    void setContent(const char* format, ...) {
        NOTIFY_FORMAT([this](const char* fmt, va_list args) {
            setText(content, fmt, args);
            }, format);
    }

    void setType(const ImGuiToastType& type) { this->type = type; }
    void setWindowFlags(const ImGuiWindowFlags& flags) { this->flags = flags; }
    void setOnButtonPress(std::function<void()>&& onButtonPress) {
        this->onButtonPress = std::move(onButtonPress);
    }
    void setButtonLabel(const char* label) { buttonLabel = label; }

    const char* getTitle() const { return title.c_str(); }
    const char* getDefaultTitle() const {
        if (!title.empty()) return title.c_str();
        switch (type) {
        case ImGuiToastType::Success: return "Success";
        case ImGuiToastType::Warning: return "Warning";
        case ImGuiToastType::Error:   return "Error";
        case ImGuiToastType::Info:    return "Info";
        default:                      return nullptr;
        }
    }

    ImGuiToastType getType() const { return type; }

    // Using modern, clean colors
    ImVec4 getColor() const {
        switch (type) {
        case ImGuiToastType::Success: return { 0.1f, 0.8f, 0.2f, 1.0f }; // Bright Green
        case ImGuiToastType::Warning: return { 1.0f, 0.8f, 0.0f, 1.0f }; // Amber
        case ImGuiToastType::Error:   return { 0.9f, 0.2f, 0.2f, 1.0f }; // Soft Red
        case ImGuiToastType::Info:    return { 0.2f, 0.6f, 1.0f, 1.0f }; // Clear Blue
        default:                      return { 1.0f, 1.0f, 1.0f, 1.0f }; // White
        }
    }

    const char* getIcon() const {
        switch (type) {
        case ImGuiToastType::Success: return ICON_FA_CIRCLE_CHECK;
        case ImGuiToastType::Warning: return ICON_FA_TRIANGLE_EXCLAMATION;
        case ImGuiToastType::Error:   return ICON_FA_CIRCLE_EXCLAMATION;
        case ImGuiToastType::Info:    return ICON_FA_CIRCLE_INFO;
        default:                      return nullptr;
        }
    }

    const char* getContent() const { return content.c_str(); }
    std::chrono::nanoseconds getElapsedTime() const {
        return std::chrono::system_clock::now() - creationTime;
    }

    ImGuiToastPhase getPhase() const {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(getElapsedTime()).count();
        if (elapsed > NOTIFY_FADE_IN_OUT_TIME + dismissTime + NOTIFY_FADE_IN_OUT_TIME)
            return ImGuiToastPhase::Expired;
        if (elapsed > NOTIFY_FADE_IN_OUT_TIME + dismissTime)
            return ImGuiToastPhase::FadeOut;
        if (elapsed > NOTIFY_FADE_IN_OUT_TIME)
            return ImGuiToastPhase::Wait;
        return ImGuiToastPhase::FadeIn;
    }

    float getFadePercent() const {
        const ImGuiToastPhase phase = getPhase();
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(getElapsedTime()).count();
        if (phase == ImGuiToastPhase::FadeIn)
            return ((float)elapsed / (float)NOTIFY_FADE_IN_OUT_TIME);
        if (phase == ImGuiToastPhase::FadeOut)
            return (1.f - (((float)elapsed - (float)NOTIFY_FADE_IN_OUT_TIME - (float)dismissTime) / (float)NOTIFY_FADE_IN_OUT_TIME));
        return 1.f;
    }

    ImGuiWindowFlags getWindowFlags() const { return flags; }
    const std::function<void()>& getOnButtonPress() const { return onButtonPress; }
    const char* getButtonLabel() const { return buttonLabel.c_str(); }
};

namespace ImGui {

    inline std::vector<ImGuiToast> notifications;

    inline void InsertNotification(const ImGuiToast& toast) {
        notifications.push_back(toast);
    }

    inline void RemoveNotification(int index) {
        notifications.erase(notifications.begin() + index);
    }

    inline void RenderNotifications() {
        ImGui::PushFont(Fonts::FontAwesome);
        const ImVec2 mainWindowSize = GetMainViewport()->Size;
        float height = 0.f;

        for (size_t i = 0; i < notifications.size(); ++i) {
            auto& currentToast = notifications[i];

            if (currentToast.getPhase() == ImGuiToastPhase::Expired) {
                RemoveNotification(i);
                --i;
                continue;
            }

#if NOTIFY_RENDER_LIMIT > 0
            if (i >= NOTIFY_RENDER_LIMIT) break;
#endif

            // Get notification details
            const char* icon = currentToast.getIcon();
            const char* title = currentToast.getTitle();
            const char* content = currentToast.getContent();
            const char* defaultTitle = currentToast.getDefaultTitle();
            const float opacity = currentToast.getFadePercent();

            // Colors
            ImVec4 typeColor = currentToast.getColor();
            typeColor.w = opacity;

            ImVec4 textColor = { 1.0f, 1.0f, 1.0f, opacity };
            ImVec4 titleColor = { 1.0f, 1.0f, 1.0f, opacity };

            // Generate a unique window name
            char windowName[50];
#ifdef _WIN32
            sprintf_s(windowName, "##TOAST%zu", i);
#else
            snprintf(windowName, sizeof(windowName), "##TOAST%zu", i);
#endif

            // Position
#if NOTIFY_RENDER_OUTSIDE_MAIN_WINDOW
            ImVec2 workPos = GetMainViewport()->WorkPos;
            ImVec2 workSize = GetMainViewport()->WorkSize;
            SetNextWindowPos(ImVec2(workPos.x + workSize.x - NOTIFY_PADDING_X, workPos.y + workSize.y - NOTIFY_PADDING_Y - height), ImGuiCond_Always, ImVec2(1.0f, 1.0f));
#else
            ImVec2 mainWindowPos = GetMainViewport()->Pos;
            SetNextWindowPos(ImVec2(mainWindowPos.x + mainWindowSize.x - NOTIFY_PADDING_X, mainWindowPos.y + mainWindowSize.y - NOTIFY_PADDING_Y - height), ImGuiCond_Always, ImVec2(1.0f, 1.0f));
#endif

            // Style
            SetNextWindowBgAlpha(NOTIFY_BASE_ALPHA * opacity);
            PushStyleVar(ImGuiStyleVar_WindowRounding, 5.0f);
            PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.12f, 0.12f, 1.0f)); // Dark background

            if (!NOTIFY_USE_DISMISS_BUTTON && !currentToast.getOnButtonPress()) {
                currentToast.setWindowFlags(NOTIFY_DEFAULT_TOAST_FLAGS | ImGuiWindowFlags_NoInputs);
            }

            Begin(windowName, nullptr, currentToast.getWindowFlags());
            {
                BringWindowToDisplayFront(GetCurrentWindow());

                // --- Accent Bar ---
                ImDrawList* drawList = GetWindowDrawList();
                ImVec2 pos = GetWindowPos();
                ImVec2 size = GetWindowSize();
                drawList->AddRectFilled(pos, ImVec2(pos.x + NOTIFY_ACCENT_BAR_WIDTH, pos.y + size.y), GetColorU32(typeColor), GetStyle().WindowRounding, ImDrawFlags_RoundCornersLeft);

                // Set horizontal padding
                const float textPadding = NOTIFY_ACCENT_BAR_WIDTH + 15.0f;
                SetCursorPosX(textPadding);

                // --- THIS IS THE FIX ---
                // Provide a stable width for text wrapping that is NOT dependent on the window's auto-size.
                PushTextWrapPos(GetMainViewport()->Size.x / 4.0f);

                bool hasTitle = !NOTIFY_NULL_OR_EMPTY(title) || !NOTIFY_NULL_OR_EMPTY(defaultTitle);

                // --- Title and Icon ---
                if (hasTitle) {
                    if (!NOTIFY_NULL_OR_EMPTY(icon)) {
                        PushStyleColor(ImGuiCol_Text, typeColor);
                        TextUnformatted(icon);
                        PopStyleColor();
                        SameLine();
                    }
                    PushStyleColor(ImGuiCol_Text, titleColor);
                    TextUnformatted(defaultTitle ? defaultTitle : title);
                    PopStyleColor();
                }

                // --- Separator ---
#if NOTIFY_USE_SEPARATOR
                if (hasTitle && !NOTIFY_NULL_OR_EMPTY(content)) {
                    Separator();
                }
#endif

                // --- Content ---
                if (!NOTIFY_NULL_OR_EMPTY(content)) {
                    // We don't need to set the cursor pos again if it follows the separator
                    if (!hasTitle || !NOTIFY_USE_SEPARATOR)
                    {
                        SetCursorPosX(textPadding);
                    }
                    PushStyleColor(ImGuiCol_Text, textColor);
                    TextUnformatted(content);
                    PopStyleColor();
                }

                // --- Button ---
                if (currentToast.getOnButtonPress()) {
                    if (Button(currentToast.getButtonLabel())) {
                        currentToast.getOnButtonPress()();
                    }
                }

                // --- Dismiss Button ---
#if NOTIFY_USE_DISMISS_BUTTON
// (You can implement a custom dismiss button here if needed)
#endif

                PopTextWrapPos();
            }

            height += GetWindowHeight() + NOTIFY_PADDING_MESSAGE_Y;
            End();

            PopStyleColor();
            PopStyleVar(2);
        }
        PopFont();
    }
}