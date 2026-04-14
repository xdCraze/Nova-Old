#pragma once
#include "ImGui/imgui.hpp" // Or wherever you have imgui.h, needed for ImVec4

// Declare ThemeColor as an external variable.
// This tells any file including this header that the variable exists
// somewhere else, and the linker will find its actual definition later.
inline ImVec4 ThemeColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); //white
inline ImVec4 GlowColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
inline float MenuAlpha = 0.0f;

extern void AddGlowLine(ImDrawList* , ImVec2 , ImVec2 , ImU32 , float );
extern void AddGlowyIcon(ImDrawList*, const ImVec2&, ImU32, const char*);
