
// ================================================================================
// Origin: @imguisource_bot
// Community:
//  - ImGui Source: @ImGui_Source_FIXNEY
//  - shit src 🧨: @il2cpp_src
// ================================================================================

#define IMGUI_DEFINE_MATH_OPERATORS
#include "menu.hpp"
#include "bar.hpp"
#include "cfg.hpp"
#include "litvin_assets.hpp"
#include "theme/theme.hpp"
#include "widgets/widgets.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "Android_draw/draw.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdlib>

namespace ui::menu {
    using namespace style;
    using namespace widgets;

    static float ma = 0.f;
    static int tab = 0;
    static int stab = 0;
    static bool drag = false;
    static ImVec2 doff = ImVec2(0, 0);
    static float scr_tgt = 0.f;
    static float scr_cur = 0.f;
    static float ta = 1.f;
    static bool tsw = false;
    static int ttab = 0;
    static int tstab = 0;

    static const char* vstabs[] = {"ESP", "Other"};
    static constexpr int vstc = sizeof(vstabs) / sizeof(vstabs[0]);

    static float lrp(float a, float b, float t) { return a + (b - a) * t; }

    static void draw_icon_centered(ImDrawList* dl, const litvin_assets::IconTex& icon,
                                   ImVec2 center, float w, float h, ImU32 tint) {
        if (!icon.id) return;
        ImVec2 pmin(center.x - w * 0.5f, center.y - h * 0.5f);
        ImVec2 pmax(center.x + w * 0.5f, center.y + h * 0.5f);
        dl->AddImage(icon.id, pmin, pmax, ImVec2(0, 0), ImVec2(1, 1), tint);
    }

    static void draw_f_logo(ImDrawList* dl, ImVec2 center, float size, ImU32 color) {
        const float h  = size * 0.5f;
        const float cx = center.x;
        const float cy = center.y;
        const float sw = size * 0.185f;   // stem thickness
        const float il = size * 0.13f;    // italic lean (top shifts right)
        const float lx = cx - size * 0.30f; // stem left-bottom x

        // Vertical stem (italic quad)
        const ImVec2 stem[4] = {
            ImVec2(lx,          cy + h),
            ImVec2(lx + sw,     cy + h),
            ImVec2(lx + sw + il, cy - h),
            ImVec2(lx + il,     cy - h),
        };
        dl->AddConvexPolyFilled(stem, 4, color);

        // Helper: x on stem's right edge at a given y
        auto stem_rx = [&](float y) -> float {
            float t = (cy + h - y) / (2.f * h); // 0=bottom, 1=top
            return lx + sw + il * t;
        };

        // Top bar — long slanted parallelogram
        const float top_y   = cy - h;
        const float tbar_by = cy - h * 0.32f;  // bar bottom y
        const ImVec2 top_bar[4] = {
            ImVec2(lx + il,              top_y),    // TL (stem top-left)
            ImVec2(cx + size * 0.44f,   top_y),    // TR (extends far right)
            ImVec2(cx + size * 0.28f,   tbar_by),  // BR (angled right cut)
            ImVec2(stem_rx(tbar_by),    tbar_by),  // BL (stem right edge)
        };
        dl->AddConvexPolyFilled(top_bar, 4, color);

        // Middle arm
        const float mid_ty = cy - h * 0.05f;
        const float mid_by = cy + h * 0.22f;
        const ImVec2 mid_bar[4] = {
            ImVec2(stem_rx(mid_ty),     mid_ty),
            ImVec2(cx + size * 0.19f,  mid_ty),
            ImVec2(cx + size * 0.10f,  mid_by),
            ImVec2(stem_rx(mid_by),     mid_by),
        };
        dl->AddConvexPolyFilled(mid_bar, 4, color);
    }

    static void draw_k_logo(ImDrawList* dl, ImVec2 center, float size, ImU32 color) {
        const float w = size * 0.76f;
        const float h = size * 0.88f;
        const float t = size * 0.18f;
        const float x0 = center.x - w * 0.5f;
        const float x1 = center.x + w * 0.5f;
        const float y0 = center.y - h * 0.5f;
        const float y1 = center.y + h * 0.5f;
        const float ym = center.y;

        // Vertical left stem
        dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + t, y1), color, t * 0.22f);

        // Upper angled arm
        const ImVec2 upper[4] = {
            ImVec2(x1 - t * 1.18f, y0),
            ImVec2(x1, y0),
            ImVec2(x0 + t * 1.10f, ym + t * 0.18f),
            ImVec2(x0 + t * 0.88f, ym - t * 0.58f),
        };
        dl->AddConvexPolyFilled(upper, 4, color);

        // Lower angled leg
        const ImVec2 lower[4] = {
            ImVec2(center.x - t * 0.30f, ym - t * 0.12f),
            ImVec2(center.x + t * 0.48f, ym - t * 0.52f),
            ImVec2(x1, y1),
            ImVec2(x1 - t * 1.18f, y1),
        };
        dl->AddConvexPolyFilled(lower, 4, color);
    }

    static void render_watermark(float sc, float ga) {
        if (ga < 0.01f) return;

        ImDrawList* fg = ImGui::GetForegroundDrawList();
        ImGuiIO& io = ImGui::GetIO();

        time_t now = time(0);
        tm* ltm = localtime(&now);
        char fps_buf[32];
        char time_buf[32];
        snprintf(fps_buf, sizeof(fps_buf), "%.0f FPS", io.Framerate);
        snprintf(time_buf, sizeof(time_buf), "%02d:%02d:%02d", ltm->tm_hour, ltm->tm_min, ltm->tm_sec);

        const char* title = "Fatalium";

        ImGui::PushFont(fontDesc);
        ImVec2 sz_title = ImGui::CalcTextSize(title);
        ImVec2 sz_fps = ImGui::CalcTextSize(fps_buf);
        ImVec2 sz_time = ImGui::CalcTextSize(time_buf);

        float pad_out = 6.f * sc;
        float gap = 6.f * sc;
        float box_h = 38.f * sc;
        float logo_box_w = box_h;
        float text_pad_x = 14.f * sc;
        float sep_gap = 12.f * sc;

        float info_w = text_pad_x * 2.f + sz_title.x + sz_fps.x + sz_time.x + sep_gap * 4.f;
        float total_w = pad_out * 2.f + logo_box_w + gap + info_w;
        float total_h = pad_out * 2.f + box_h;

        ImVec2 wp(18.f * sc, 18.f * sc);
        ImVec2 wmax(wp.x + total_w, wp.y + total_h);

        // Outer #212121 container
        fg->AddRectFilled(wp, wmax, IM_COL32(33, 33, 33, (int)(245 * ga)), 14.f * sc);

        // Left #090909 logo card
        ImVec2 lmin(wp.x + pad_out, wp.y + pad_out);
        ImVec2 lmax(lmin.x + logo_box_w, lmin.y + box_h);
        fg->AddRectFilled(lmin, lmax, IM_COL32(9, 9, 9, (int)(255 * ga)), 10.f * sc);
        {
            const float inset = box_h * 0.19f;
            fg->AddImage(litvin_assets::g_logo.id,
                         ImVec2(lmin.x + inset, lmin.y + inset),
                         ImVec2(lmax.x - inset, lmax.y - inset),
                         ImVec2(0, 0), ImVec2(1, 1),
                         IM_COL32(255, 255, 255, (int)(255 * ga)));
        }

        // Right #090909 info card
        ImVec2 imin(lmax.x + gap, wp.y + pad_out);
        ImVec2 imax(imin.x + info_w, imin.y + box_h);
        fg->AddRectFilled(imin, imax, IM_COL32(9, 9, 9, (int)(255 * ga)), 10.f * sc);

        float cy = (imin.y + imax.y) * 0.5f;
        float ty = cy - fontDesc->FontSize * 0.5f;
        float x = imin.x + text_pad_x;

        fg->AddText(ImVec2(x, ty), IM_COL32(245, 245, 245, (int)(255 * ga)), title);
        x += sz_title.x + sep_gap;
        fg->AddLine(ImVec2(x, imin.y + 9.f * sc), ImVec2(x, imax.y - 9.f * sc),
                    IM_COL32(41, 41, 43, (int)(255 * ga)), 1.f);
        x += sep_gap;

        fg->AddText(ImVec2(x, ty), IM_COL32(195, 195, 200, (int)(255 * ga)), fps_buf);
        x += sz_fps.x + sep_gap;
        fg->AddLine(ImVec2(x, imin.y + 9.f * sc), ImVec2(x, imax.y - 9.f * sc),
                    IM_COL32(41, 41, 43, (int)(255 * ga)), 1.f);
        x += sep_gap;

        fg->AddText(ImVec2(x, ty), IM_COL32(195, 195, 200, (int)(255 * ga)), time_buf);
        ImGui::PopFont();
    }

    static void shadow(ImVec2 p, ImVec2 s, float a, float r) {
        if (a < 0.01f) return;
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        bg->AddRectFilled(ImVec2(p.x - 4.f, p.y - 4.f), ImVec2(p.x + s.x + 4.f, p.y + s.y + 4.f), IM_COL32(0, 0, 0, (int)(45 * a)), r + 4.f);
        bg->AddRectFilled(ImVec2(p.x - 10.f, p.y - 10.f), ImVec2(p.x + s.x + 10.f, p.y + s.y + 10.f), IM_COL32(0, 0, 0, (int)(25 * a)), r + 8.f);
    }

    static void esp_tab(float a) {
        checkbox("Box", &cfg::esp::box, a);
        separator(a);
        checkbox("Skeleton", &cfg::esp::skeleton, a);
        separator(a);
        checkbox("Name", &cfg::esp::name, a);
        separator(a);
        checkbox("Health bar", &cfg::esp::health, a);
        separator(a);
        checkbox("Distance", &cfg::esp::distance, a);
        separator(a);
        combo("Box type", &cfg::esp::box_type, {"Full", "Corner"}, a);
        separator(a);
        slider("Box rounding", &cfg::esp::box_rounding, 0.f, 10.f, a, "%.0f");
        separator(a);
        colorpick("Box color", &cfg::esp::box_col, a);
        separator(a);
        colorpick("Skeleton color", &cfg::esp::skeleton_col, a);
        separator(a);
        colorpick("Name color", &cfg::esp::name_col, a);
        separator(a);
        colorpick("Health color", &cfg::esp::health_col, a);
        separator(a);
        colorpick("Distance color", &cfg::esp::distance_col, a);
    }

    static void other_tab(float a) {
        if (a < 0.01f) return;

        float s = ui_scale;
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImDrawList* dl = w->DrawList;
        ImVec2 p = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 120.f * s;

        ImGui::PushFont(fontMedium);
        const char* txt = "nothing here yet...";
        ImVec2 tsz = ImGui::CalcTextSize(txt);
        float tx = p.x + (ww - tsz.x) * 0.5f;
        float ty = p.y + (h - tsz.y) * 0.5f;
        dl->AddText(ImVec2(tx, ty), col(clr::text_dim, a), txt);
        ImGui::PopFont();

        ImGui::Dummy(ImVec2(0, h));
    }

    static void visuals_tab(float a) {
        switch (stab) {
            case 0: esp_tab(a); break;
            case 1: other_tab(a); break;
        }
    }

    static void info_row(const char* label, const char* value, float a) {
        float s = ui_scale;
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImDrawList* dl = w->DrawList;
        ImVec2 p = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 68.f * s;
        float pad_l = 24.f * s;
        float pad_r = 28.f * s;

        ImGui::PushFont(fontMedium);
        float ty = p.y + (h - fontMedium->FontSize) * 0.5f;
        dl->AddText(ImVec2(p.x + pad_l, ty), col(clr::text, a), label);
        ImVec2 vsz = ImGui::CalcTextSize(value);
        dl->AddText(ImVec2(p.x + ww - pad_r - vsz.x, ty), col(clr::text_dim, a), value);
        ImGui::PopFont();

        ImGui::Dummy(ImVec2(ww, h));
    }

    static void settings_tab(float a) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.0f x %.0f", g_sw, g_sh);
        info_row("Screen", buf, a);
        separator(a);

        snprintf(buf, sizeof(buf), "%.0f", ImGui::GetIO().Framerate);
        info_row("FPS", buf, a);
        separator(a);

        button("Exit", a, []() { exit(0); });
    }

    void render() {
        bar::render();

        float sc = std::min(g_sw / 1920.f, g_sh / 1080.f);
        if (sc < 0.4f) sc = 0.4f;
        ui_scale = sc;

        litvin_assets::ensure_loaded();
        render_watermark(sc, bar::game_alpha());

        float dt = ImGui::GetIO().DeltaTime;
        if (dt <= 0.f || dt > 0.1f) dt = 0.016f;
        ma = lrp(ma, bar::g_open ? 1.f : 0.f, ImClamp(12.f * dt, 0.f, 1.f));

        if (ma > 0.01f) {
            ImDrawList* bg = ImGui::GetBackgroundDrawList();
            int da = (int)(175 * ma * bar::game_alpha());
            bg->AddRectFilled(ImVec2(0, 0), ImVec2(g_sw, g_sh), IM_COL32(0, 0, 0, da));
        }

        if (ma < 0.01f) return;

        tick();

        if (tsw) {
            ta = lrp(ta, 0.f, ImClamp(18.f * dt, 0.f, 1.f));
            if (ta < 0.05f) {
                tab = ttab;
                stab = tstab;
                tsw = false;
                scr_tgt = 0.f;
                scr_cur = 0.f;
            }
        } else {
            ta = lrp(ta, 1.f, ImClamp(14.f * dt, 0.f, 1.f));
        }

        content_alpha = 1.f;

        // Exact litvin panel dimensions: 1110 x 712 in 1920x1080 space
        float mw = 1110.f * sc;
        float mh = 712.f * sc;

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ma);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

        ImVec2 wsz(mw, mh);
        ImGui::SetNextWindowSize(wsz, ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2((g_sw - mw) * 0.5f, (g_sh - mh) * 0.5f), ImGuiCond_Once);

        ImGuiWindowFlags wf = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove;

        if (ImGui::Begin("##m", nullptr, wf)) {
            ImVec2 wp = ImGui::GetWindowPos();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImGuiIO& io = ImGui::GetIO();
            ImVec2 mp = io.MousePos;

            shadow(wp, wsz, ma, 23.f * sc);

            // Outer #212121 container (rounding = 23)
            dl->AddRectFilled(wp, ImVec2(wp.x + wsz.x, wp.y + wsz.y), col(clr::bg, ma), 23.f * sc);

            // Left sidebar card: (13, 13) -> (140, 699), rounding = 17, #090909
            ImVec2 sb_min(wp.x + 13.f * sc, wp.y + 13.f * sc);
            ImVec2 sb_max(wp.x + 140.f * sc, wp.y + 699.f * sc);
            dl->AddRectFilled(sb_min, sb_max, col(clr::sidebar, ma), 17.f * sc);

            // 2 sidebar tabs matching bycmd's actual tabs: Visuals (users) and Settings (gear)
            struct SideTab {
                float cy;
                float icon_w;
                float icon_h;
                const litvin_assets::IconTex* icon;
            };
            const SideTab side_tabs[2] = {
                {176.f * sc, 56.f * sc, 48.f * sc, &litvin_assets::g_users},
                {288.f * sc, 58.f * sc, 52.f * sc, &litvin_assets::g_gear},
            };

            float ind_y = anim("sb_ind_y", wp.y + side_tabs[tab].cy, 16.f);
            dl->AddRectFilled(
                ImVec2(wp.x + 18.f * sc, ind_y - 16.5f * sc),
                ImVec2(wp.x + 21.f * sc, ind_y + 16.5f * sc),
                IM_COL32(242, 242, 242, (int)(255 * ma)),
                1.5f * sc
            );

            // Larger centered logo in the upper section of the sidebar.
            {
                const float logo_size = 78.f * sc;
                const ImVec2 center(
                    (sb_min.x + sb_max.x) * 0.5f,
                    (sb_min.y + (wp.y + 134.f * sc)) * 0.5f
                );
                if (litvin_assets::g_logo.id) {
                    dl->AddImage(litvin_assets::g_logo.id,
                                 ImVec2(center.x - logo_size * 0.5f, center.y - logo_size * 0.5f),
                                 ImVec2(center.x + logo_size * 0.5f, center.y + logo_size * 0.5f),
                                 ImVec2(0, 0), ImVec2(1, 1),
                                 IM_COL32(255, 255, 255, (int)(255 * ma)));
                }
            }

            bool any_header_hit = false;
            for (int i = 0; i < 2; i++) {
                float cy = wp.y + side_tabs[i].cy;
                ImVec2 hmin(sb_min.x, cy - 42.f * sc);
                ImVec2 hmax(sb_max.x, cy + 42.f * sc);
                bool hov = ImGui::IsMouseHoveringRect(hmin, hmax);
                bool sel = (tab == i);

                float sa = anim("sb_s_" + std::to_string(i), sel ? 1.f : 0.f, 14.f);
                ImU32 tint = IM_COL32(
                    (int)lrp(142.f, 245.f, sa),
                    (int)lrp(142.f, 245.f, sa),
                    (int)lrp(147.f, 245.f, sa),
                    (int)(255 * ma)
                );
                draw_icon_centered(dl, *side_tabs[i].icon,
                                   ImVec2(wp.x + 76.5f * sc, cy),
                                   side_tabs[i].icon_w, side_tabs[i].icon_h, tint);

                if (hov && ImGui::IsMouseClicked(0) && ma > 0.5f && !tsw) {
                    any_header_hit = true;
                    if (!popup() && tab != i) {
                        ttab = i;
                        tstab = 0;
                        tsw = true;
                    }
                    close();
                }
            }

            // Top header row: y = 13..70 (H = 57), rounding = 12, #090909
            // 1. Logo card: x = 153..210 (57x57)
            ImVec2 logo_min(wp.x + 153.f * sc, wp.y + 13.f * sc);
            ImVec2 logo_max(wp.x + 210.f * sc, wp.y + 70.f * sc);
            dl->AddRectFilled(logo_min, logo_max, col(clr::panel, ma), 12.f * sc);
            {
                const float inset = 8.f * sc;
                dl->AddImage(litvin_assets::g_logo.id,
                             ImVec2(logo_min.x + inset, logo_min.y + inset),
                             ImVec2(logo_max.x - inset, logo_max.y - inset),
                             ImVec2(0, 0), ImVec2(1, 1),
                             IM_COL32(255, 255, 255, (int)(255 * ma)));
            }

            // 2. Search bar card: x = 223..958 (735x57)
            ImVec2 srch_min(wp.x + 223.f * sc, wp.y + 13.f * sc);
            ImVec2 srch_max(wp.x + 958.f * sc, wp.y + 70.f * sc);
            dl->AddRectFilled(srch_min, srch_max, col(clr::panel, ma), 12.f * sc);
            draw_icon_centered(dl, litvin_assets::g_search,
                               ImVec2(srch_min.x + 31.f * sc, (srch_min.y + srch_max.y) * 0.5f),
                               26.f * sc, 26.f * sc,
                               IM_COL32(130, 130, 135, (int)(255 * ma)));
            ImGui::PushFont(fontMedium);
            float srch_ty = (srch_min.y + srch_max.y - fontMedium->FontSize) * 0.5f;
            dl->AddText(ImVec2(srch_min.x + 56.f * sc, srch_ty),
                        IM_COL32(105, 105, 110, (int)(255 * ma)),
                        tab == 0 ? (stab == 0 ? "Visuals / ESP" : "Visuals / Other") : "Settings");
            ImGui::PopFont();

            // 3. Close card: x = 970..1027 (57x57)
            ImVec2 cls_min(wp.x + 970.f * sc, wp.y + 13.f * sc);
            ImVec2 cls_max(wp.x + 1027.f * sc, wp.y + 70.f * sc);
            bool cls_hov = ImGui::IsMouseHoveringRect(cls_min, cls_max);
            dl->AddRectFilled(cls_min, cls_max, col(clr::panel, ma), 12.f * sc);
            draw_icon_centered(dl, litvin_assets::g_close,
                               ImVec2((cls_min.x + cls_max.x) * 0.5f, (cls_min.y + cls_max.y) * 0.5f),
                               28.f * sc, 28.f * sc,
                               cls_hov ? IM_COL32(245, 245, 245, (int)(255 * ma))
                                       : IM_COL32(130, 130, 135, (int)(255 * ma)));
            if (cls_hov && ImGui::IsMouseClicked(0) && !popup()) {
                any_header_hit = true;
                bar::set_open(false);
            }

            // 4. Toolbar gear card: x = 1039..1096 (57x57)
            ImVec2 gear_min(wp.x + 1039.f * sc, wp.y + 13.f * sc);
            ImVec2 gear_max(wp.x + 1096.f * sc, wp.y + 70.f * sc);
            bool gear_hov = ImGui::IsMouseHoveringRect(gear_min, gear_max);
            dl->AddRectFilled(gear_min, gear_max, col(clr::panel, ma), 12.f * sc);
            draw_icon_centered(dl, litvin_assets::g_toolbar_gear,
                               ImVec2((gear_min.x + gear_max.x) * 0.5f, (gear_min.y + gear_max.y) * 0.5f),
                               32.f * sc, 30.f * sc,
                               (tab == 1 || gear_hov) ? IM_COL32(245, 245, 245, (int)(255 * ma))
                                                      : IM_COL32(130, 130, 135, (int)(255 * ma)));
            if (gear_hov && ImGui::IsMouseClicked(0) && !popup() && !tsw) {
                any_header_hit = true;
                if (tab != 1) {
                    ttab = 1;
                    tstab = 0;
                    tsw = true;
                }
                close();
            }

            // Subtab row (when tab == 0): y = 83..139 (H = 56), cards 209x56, rounding = 11
            float content_top_rel = 83.f * sc;
            if (tab == 0) {
                content_top_rel = 155.f * sc;
                float st_x = wp.x + 153.f * sc;
                float st_y = wp.y + 83.f * sc;
                float st_w = 209.f * sc;
                float st_h = 56.f * sc;
                float st_gap = 13.f * sc;

                for (int i = 0; i < vstc; i++) {
                    ImVec2 tmin(st_x + i * (st_w + st_gap), st_y);
                    ImVec2 tmax(tmin.x + st_w, tmin.y + st_h);
                    bool sel = (stab == i);
                    bool hov = ImGui::IsMouseHoveringRect(tmin, tmax);

                    float sa = anim("st_" + std::to_string(i), sel ? 1.f : 0.f, 14.f);
                    dl->AddRectFilled(tmin, tmax, col(clr::panel, ma), 11.f * sc);
                    if (sa > 0.01f) {
                        dl->AddRectFilled(
                            ImVec2(tmin.x + st_w * 0.30f, tmax.y - 3.f * sc),
                            ImVec2(tmax.x - st_w * 0.30f, tmax.y),
                            IM_COL32(245, 245, 245, (int)(255 * ma * sa)),
                            1.5f * sc
                        );
                    }

                    ImVec4 tc = anim_col("stt_" + std::to_string(i), sel ? clr::text : clr::text_dim, 14.f);
                    ImGui::PushFont(fontMedium);
                    ImVec2 tsz = ImGui::CalcTextSize(vstabs[i]);
                    dl->AddText(
                        ImVec2(tmin.x + (st_w - tsz.x) * 0.5f, tmin.y + (st_h - tsz.y) * 0.5f),
                        col(tc, ma), vstabs[i]
                    );
                    ImGui::PopFont();

                    if (hov && ImGui::IsMouseClicked(0) && !popup() && !tsw && stab != i) {
                        any_header_hit = true;
                        ttab = tab;
                        tstab = i;
                        tsw = true;
                    }
                }
            }

            // Main content card: x = 153..1096 (W = 943), y = content_top_rel..699, rounding = 13, #090909
            ImVec2 card_min(wp.x + 153.f * sc, wp.y + content_top_rel);
            ImVec2 card_max(wp.x + 1096.f * sc, wp.y + 699.f * sc);
            dl->AddRectFilled(card_min, card_max, col(clr::panel, ma), 13.f * sc);

            float card_w = card_max.x - card_min.x;
            float card_h = card_max.y - card_min.y;
            content_w = card_w;

            ImGui::SetCursorScreenPos(card_min);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ma * ta);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
            ImGui::PushClipRect(card_min, card_max, true);

            content_alpha = ta;
            ImGui::BeginChild("##c", ImVec2(card_w, card_h), false, ImGuiWindowFlags_NoScrollbar);

            float sm = ImGui::GetScrollMaxY();
            bool chov = ImGui::IsMouseHoveringRect(card_min, card_max);

            // Touch-drag scrolling + mouse wheel scrolling
            static bool touch_scrolling = false;
            static float touch_start_y = 0.f;
            static float scroll_start_y = 0.f;

            if (chov && !popup()) {
                float wh = io.MouseWheel;
                if (wh != 0.f) scr_tgt -= wh * 60.f;
            }

            if (sm > 0.f && !popup()) {
                if (chov && ImGui::IsMouseClicked(0)) {
                    touch_start_y = mp.y;
                    scroll_start_y = scr_tgt;
                    touch_scrolling = false;
                }
                if (ImGui::IsMouseDown(0) && (chov || touch_scrolling)) {
                    float dy = mp.y - touch_start_y;
                    if (fabsf(dy) > 10.f * sc) {
                        touch_scrolling = true;
                        scr_tgt = scroll_start_y - dy;
                        scr_cur = scr_tgt;
                    }
                }
            }
            suppress_clicks = touch_scrolling;
            if (!ImGui::IsMouseDown(0)) {
                touch_scrolling = false;
            }

            scr_tgt = ImClamp(scr_tgt, 0.f, ImMax(sm, 0.f));
            scr_cur = lrp(scr_cur, scr_tgt, ImClamp(16.f * dt, 0.f, 1.f));
            if (fabsf(scr_cur - scr_tgt) < 0.5f) scr_cur = scr_tgt;

            ImGui::SetScrollY(scr_cur);

            switch (tab) {
                case 0: visuals_tab(ma); break;
                case 1: settings_tab(ma); break;
            }

            sm = ImGui::GetScrollMaxY();
            scr_tgt = ImClamp(scr_tgt, 0.f, ImMax(sm, 0.f));

            ImGui::EndChild();
            ImGui::PopClipRect();
            ImGui::PopStyleColor(1);
            ImGui::PopStyleVar(2);

            // Subtle scrollbar indicator inside right edge of content card
            if (sm > 0.f) {
                float sb_w = 4.f * sc;
                float sb_x = card_max.x - 8.f * sc;
                float sb_top = card_min.y + 10.f * sc;
                float sb_h = card_h - 20.f * sc;
                float sr = card_h / (card_h + sm);
                float gh = ImMax(sb_h * sr, 36.f * sc);
                float sn = scr_tgt / sm;
                float gy = sb_top + (sb_h - gh) * sn;
                dl->AddRectFilled(
                    ImVec2(sb_x, gy),
                    ImVec2(sb_x + sb_w, gy + gh),
                    IM_COL32(90, 90, 96, (int)(180 * ma)),
                    sb_w * 0.5f
                );
            }

            // Drag window by outer frame or non-button header areas
            bool inm = (mp.x >= wp.x && mp.x <= wp.x + wsz.x && mp.y >= wp.y && mp.y <= wp.y + wsz.y);
            bool inca = (mp.x >= card_min.x && mp.x <= card_max.x && mp.y >= card_min.y && mp.y <= card_max.y);

            if (inm && !popup() && ImGui::IsMouseClicked(0) && !any_header_hit && !inca) {
                drag = true;
                doff = ImVec2(mp.x - wp.x, mp.y - wp.y);
            }

            if (drag) {
                if (ImGui::IsMouseDown(0)) {
                    ImVec2 np = ImVec2(mp.x - doff.x, mp.y - doff.y);
                    np.x = ImClamp(np.x, 0.f, g_sw - wsz.x);
                    np.y = ImClamp(np.y, 0.f, g_sh - wsz.y);
                    ImGui::SetWindowPos("##m", np);
                } else {
                    drag = false;
                }
            }

            if (popup()) drag = false;
        }
        ImGui::End();
        ImGui::PopStyleColor(1);
        ImGui::PopStyleVar(4);

        popups();
    }
}
