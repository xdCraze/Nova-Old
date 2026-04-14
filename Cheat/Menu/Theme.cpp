#include "Theme.hpp" // Include the header with the extern declaration
#include <corecrt_math.h>

// This is the one and only DEFINITION of the global variable.
// The linker will now be able to find this and connect it to any
// code that uses it.
void AddGlowyIcon(ImDrawList* draw_list, const ImVec2& pos, ImU32 base_color, const char* icon)
{
    if ((base_color & IM_COL32_A_MASK) == 0)
        return;

    const ImU32 glow_color_base = base_color & 0x00FFFFFF; // Color without alpha
    const ImU32 original_alpha = (base_color >> 24);
    const float offset = 1.0f; // The pixel offset that creates the blur/glow effect

    // Draw the blurred glow layers BEHIND the main icon by offsetting them
    // This creates the actual "glow" spread that was missing before.

    // 1. Outer, softer bloom (more transparent)
    ImU32 soft_glow_alpha = (ImU32)((float)original_alpha * 0.18f); // Soft alpha
    ImU32 soft_glow_color = glow_color_base | (soft_glow_alpha << 24);
    draw_list->AddText(ImVec2(pos.x + offset, pos.y), soft_glow_color, icon);
    draw_list->AddText(ImVec2(pos.x - offset, pos.y), soft_glow_color, icon);
    draw_list->AddText(ImVec2(pos.x, pos.y + offset), soft_glow_color, icon);
    draw_list->AddText(ImVec2(pos.x, pos.y - offset), soft_glow_color, icon);

    // 2. Inner, brighter corona (more opaque)
    ImU32 bright_glow_alpha = (ImU32)((float)original_alpha * 0.30f); // Brighter alpha
    ImU32 bright_glow_color = glow_color_base | (bright_glow_alpha << 24);
    draw_list->AddText(ImVec2(pos.x + offset, pos.y), bright_glow_color, icon);
    draw_list->AddText(ImVec2(pos.x - offset, pos.y), bright_glow_color, icon);
    draw_list->AddText(ImVec2(pos.x, pos.y + offset), bright_glow_color, icon);
    draw_list->AddText(ImVec2(pos.x, pos.y - offset), bright_glow_color, icon);

    // 3. Core Icon (sharp and bright) - drawn last, on top, and with no offset
    draw_list->AddText(pos, base_color, icon);
}
 void AddGlowLine(ImDrawList* draw_list, ImVec2 start_pos, ImVec2 end_pos, ImU32 color, float thickness)
 {
     if ((color & IM_COL32_A_MASK) == 0)
         return;

     // --- AESTHETIC PARAMETERS (Tuned to precisely match your reference) ---
     const float glow_height = 18.0f; // The vertical size of the glow's gradient.
     const float glow_extension = 6.0f;  // How many pixels the glow extends past the line's ends.
     const int   glow_top_alpha = 60;    // The alpha of the glow at its brightest point (out of 255). Subtle.

     // Deconstruct the color to create the gradient
     const ImU32 col_r = (color >> 0) & 0xFF;
     const ImU32 col_g = (color >> 8) & 0xFF;
     const ImU32 col_b = (color >> 16) & 0xFF;

     // The two colors for our vertical gradient
     const ImU32 glow_color_top = IM_COL32(col_r, col_g, col_b, glow_top_alpha);
     const ImU32 glow_color_bottom = IM_COL32(col_r, col_g, col_b, 0); // Fades to fully transparent

     // --- 1. Draw the Glow (as a Gradient-Filled Rectangle) ---
     // This is drawn first, so it's underneath the core line.
     ImVec2 glow_p_min = { start_pos.x - glow_extension, start_pos.y - (thickness / 2.0f) };
     ImVec2 glow_p_max = { end_pos.x + glow_extension, start_pos.y + glow_height };

     draw_list->AddRectFilledMultiColor(
         glow_p_min,
         glow_p_max,
         glow_color_top,    // Top-left
         glow_color_top,    // Top-right
         glow_color_bottom, // Bottom-right
         glow_color_bottom  // Bottom-left
     );

     // --- 2. Draw the Sharp Core Line (on top) ---
     // This provides the crisp, defined look from your image.
     draw_list->AddLine(start_pos, end_pos, color, thickness);
 }