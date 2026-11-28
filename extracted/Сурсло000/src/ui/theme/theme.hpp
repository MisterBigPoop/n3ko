
// ================================================================================
// --------------------------------------------------
// * Telegram Bot: @imguisource_bot
// * ImGui Source: t.me/ImGui_Source_FIXNEY
// * shit src 🧨: t.me/il2cpp_src
// --------------------------------------------------
// ================================================================================

#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include <string>
#include <unordered_map>

inline float g_sw, g_sh;

namespace ui {

namespace clr {
    inline ImVec4 bg           = ImVec4(0.13f, 0.13f, 0.13f, 1.f);      // #212121 outer panel
    inline ImVec4 bg_two       = ImVec4(0.06f, 0.06f, 0.065f, 1.f);
    inline ImVec4 sidebar      = ImVec4(0.035f, 0.035f, 0.035f, 1.f);   // #090909 inner cards
    inline ImVec4 panel        = ImVec4(0.035f, 0.035f, 0.035f, 1.f);   // #090909
    inline ImVec4 widget       = ImVec4(0.10f, 0.10f, 0.11f, 1.f);      // #1A1A1C toggle track off / controls
    inline ImVec4 track_on     = ImVec4(0.30f, 0.30f, 0.33f, 1.f);      // #4D4D54 toggle track on
    inline ImVec4 knob         = ImVec4(0.97f, 0.97f, 0.97f, 1.f);      // #F7F7F7 pill knob
    inline ImVec4 accent       = ImVec4(0.96f, 0.96f, 0.96f, 1.f);      // #F5F5F5 monochrome white
    inline ImVec4 accent_light = ImVec4(1.00f, 1.00f, 1.00f, 1.f);
    inline ImVec4 accent_dark  = ImVec4(0.75f, 0.75f, 0.78f, 1.f);
    inline ImVec4 text         = ImVec4(0.96f, 0.96f, 0.96f, 1.f);
    inline ImVec4 text_light   = ImVec4(0.97f, 0.97f, 0.97f, 1.f);
    inline ImVec4 text_dim     = ImVec4(0.45f, 0.45f, 0.47f, 1.f);
    inline ImVec4 separator    = ImVec4(0.16f, 0.16f, 0.17f, 1.f);      // #29292B row divider
    inline ImVec4 border       = ImVec4(1.f, 1.f, 1.f, 0.06f);
    inline ImVec4 border_light = ImVec4(1.f, 1.f, 1.f, 0.12f);
    inline ImVec4 border_dark  = ImVec4(0.f, 0.f, 0.f, 1.f);
    inline ImVec4 subtab_bg    = ImVec4(0.035f, 0.035f, 0.035f, 1.f);
}

namespace style {
    inline std::unordered_map<std::string, float> anims;
    inline std::unordered_map<std::string, ImVec4> anim_colors;
    inline float content_w = 0.f;
    inline float content_alpha = 1.f;
    inline float ui_scale = 1.f;
    inline bool suppress_clicks = false;
    inline bool popup_open = false;
    inline std::string active_popup = "";
    inline constexpr float S = 2.5f;

    void tick();
    float anim(const std::string& id, float tgt, float spd = 12.f);
    ImVec4 anim_col(const std::string& id, const ImVec4& tgt, float spd = 12.f);
    ImU32 col(const ImVec4& c, float a = 1.f);
    bool popup();
    void close();
    void popups();
}

}


