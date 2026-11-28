
// ================================================================================
// Эксклюзив от @imguisource_bot
// Канал: @ImGui_Source_FIXNEY (ImGui Source)
// Резерв: @il2cpp_src (shit src 🧨)
// ================================================================================

#define IMGUI_DEFINE_MATH_OPERATORS
#include "menu.hpp"
#include "bar.hpp"
#include "cfg.hpp"
#include "theme/theme.hpp"
#include "widgets/widgets.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "Android_draw/draw.h"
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

    // Material 3 Dimensions
    static float mw = 1040.f;
    static float mh = 660.f;
    static float sw = 210.f;
    static float hh = 68.f;
    static float fh = 42.f;
    static float sth = 48.f;

    static const char* tabs[] = {"Visuals", "Settings", "Info"};
    static constexpr int tc = sizeof(tabs) / sizeof(tabs[0]);

    static const char* vstabs[] = {"ESP", "Effects"};
    static constexpr int vstc = sizeof(vstabs) / sizeof(vstabs[0]);

    static float lrp(float a, float b, float t) { return a + (b - a) * t; }

    // Floating Fatalium Material 3 Watermark Pill
    static void render_watermark() {
        ImDrawList* fg = ImGui::GetForegroundDrawList();
        ImGuiIO& io = ImGui::GetIO();

        char time_str[32];
        time_t now = time(nullptr);
        tm* ltm = localtime(&now);
        snprintf(time_str, sizeof(time_str), "%02d:%02d:%02d", ltm->tm_hour, ltm->tm_min, ltm->tm_sec);

        char wm_buf[128];
        snprintf(wm_buf, sizeof(wm_buf), "FATALIUM  |  %.0f FPS  |  %s", io.Framerate, time_str);

        ImGui::PushFont(fontMedium);
        ImVec2 tsz = ImGui::CalcTextSize(wm_buf);
        ImVec2 pos(28.f, 28.f);
        float padX = 18.f;
        float padY = 10.f;

        ImVec2 rmin = pos;
        ImVec2 rmax = ImVec2(pos.x + tsz.x + padX * 2.f + 16.f, pos.y + tsz.y + padY * 2.f);

        // M3 Elevation Shadow (Soft Pill Shadow)
        fg->AddRectFilled(ImVec2(rmin.x - 3, rmin.y - 1), ImVec2(rmax.x + 3, rmax.y + 6), IM_COL32(0, 0, 0, 110), 22.f);
        fg->AddRectFilled(ImVec2(rmin.x - 6, rmin.y - 2), ImVec2(rmax.x + 6, rmax.y + 12), IM_COL32(0, 0, 0, 50), 24.f);

        // M3 Navigation Island Surface (#172019)
        fg->AddRectFilled(rmin, rmax, col(clr::sidebar, 0.96f), 20.f);
        fg->AddRect(rmin, rmax, col(clr::border, 0.9f), 20.f, 0, 1.2f);

        // Pulsing Fatalium Live Dot
        float dotX = rmin.x + padX + 2.f;
        float dotY = (rmin.y + rmax.y) * 0.5f;
        fg->AddCircleFilled(ImVec2(dotX, dotY), 4.0f, col(clr::accent, 0.95f));

        // Typography: Authentic Herokid text
        fg->AddText(ImVec2(dotX + 12.f, rmin.y + padY), col(clr::text, 0.95f), wm_buf);
        ImGui::PopFont();
    }

    // Material 3 Ambient Elevation Shadow
    static void shadow(ImVec2 p, ImVec2 s, float a) {
        if (a < 0.01f) return;
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        bg->AddRectFilled(ImVec2(p.x - 3.f, p.y - 1.f), ImVec2(p.x + s.x + 3.f, p.y + s.y + 7.f), IM_COL32(0, 0, 0, (int)(85 * a)), 28.f);
        bg->AddRectFilled(ImVec2(p.x - 8.f, p.y - 2.f), ImVec2(p.x + s.x + 8.f, p.y + s.y + 16.f), IM_COL32(0, 0, 0, (int)(55 * a)), 32.f);
        bg->AddRectFilled(ImVec2(p.x - 16.f, p.y - 4.f), ImVec2(p.x + s.x + 16.f, p.y + s.y + 26.f), IM_COL32(0, 0, 0, (int)(30 * a)), 36.f);
        bg->AddRectFilled(ImVec2(p.x - 26.f, p.y - 6.f), ImVec2(p.x + s.x + 26.f, p.y + s.y + 38.f), IM_COL32(0, 0, 0, (int)(15 * a)), 42.f);
    }

    static void esp_tab(float a) {
        checkbox("2D Box", &cfg::esp::box, a);
        separator(a);
        checkbox("Skeleton", &cfg::esp::skeleton, a);
        separator(a);
        combo("Bone Layout", &cfg::esp::skeleton_layout, {"Standard", "Alternate"}, a);
        separator(a);
        slider("Skeleton Width", &cfg::esp::skeleton_thickness, 0.5f, 4.f, a, "%.1f");
        separator(a);
        colorpick("Skeleton Color", &cfg::esp::skeleton_col, a);
        separator(a);
        checkbox("Player Name", &cfg::esp::name, a);
        separator(a);
        checkbox("Health Bar", &cfg::esp::health, a);
        separator(a);
        checkbox("Distance", &cfg::esp::distance, a);
        separator(a);
        combo("Box Style", &cfg::esp::box_type, {"Full", "Corner"}, a);
        separator(a);
        slider("Box Rounding", &cfg::esp::box_rounding, 0.f, 10.f, a, "%.0f");
        separator(a);
        colorpick("Box Color", &cfg::esp::box_col, a);
        separator(a);
        colorpick("Name Color", &cfg::esp::name_col, a);
        separator(a);
        colorpick("Health Color", &cfg::esp::health_col, a);
        separator(a);
        colorpick("Distance Color", &cfg::esp::distance_col, a);
    }

    static void effects_tab(float a) {
        if (a < 0.01f) return;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImDrawList* dl = w->DrawList;
        ImVec2 p = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 60.f * S;

        dl->AddRectFilled(p, ImVec2(p.x + ww, p.y + h), col(clr::panel, a), 18.f);
        dl->AddRect(p, ImVec2(p.x + ww, p.y + h), col(clr::border, a), 18.f, 0, 1.2f);

        ImGui::PushFont(fontMedium);
        const char* txt = "No active effects";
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
            case 1: effects_tab(a); break;
        }
    }

    static void settings_tab(float a) {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImDrawList* dl = w->DrawList;
        ImVec2 p = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;

        float pad = 16.f * S;
        float h = 36.f * S;
        float gap = 8.f * S;

        // Card 1: Screen Resolution
        dl->AddRectFilled(p, ImVec2(p.x + ww, p.y + h), col(clr::panel, a), 18.f);
        dl->AddRect(p, ImVec2(p.x + ww, p.y + h), col(clr::border, a), 18.f, 0, 1.2f);

        ImGui::PushFont(fontMedium);
        float ty = p.y + (h - fontMedium->FontSize) * 0.5f;
        dl->AddText(ImVec2(p.x + pad, ty), col(clr::text, a), "Resolution");

        char resVal[32];
        snprintf(resVal, sizeof(resVal), "%.0fx%.0f", g_sw, g_sh);
        ImVec2 vs = ImGui::CalcTextSize(resVal);
        dl->AddText(ImVec2(p.x + ww - pad - vs.x, ty), col(clr::accent, a), resVal);
        ImGui::PopFont();

        ImGui::Dummy(ImVec2(0, h + gap));

        // Card 2: FPS
        ImVec2 p2(p.x, p.y + h + gap);
        dl->AddRectFilled(p2, ImVec2(p2.x + ww, p2.y + h), col(clr::panel, a), 18.f);
        dl->AddRect(p2, ImVec2(p2.x + ww, p2.y + h), col(clr::border, a), 18.f, 0, 1.2f);

        ImGui::PushFont(fontMedium);
        dl->AddText(ImVec2(p2.x + pad, p2.y + (h - fontMedium->FontSize) * 0.5f), col(clr::text, a), "Framerate");
        char buf[32];
        snprintf(buf, sizeof(buf), "%.0f FPS", ImGui::GetIO().Framerate);
        vs = ImGui::CalcTextSize(buf);
        dl->AddText(ImVec2(p2.x + ww - pad - vs.x, p2.y + (h - fontMedium->FontSize) * 0.5f), col(clr::accent, a), buf);
        ImGui::PopFont();

        ImGui::Dummy(ImVec2(0, h + gap));

        // Slider for Menu Size / Scale
        slider("Menu Scale", &cfg::menu::scale, 0.6f, 1.6f, a, "%.2fx");

        separator(a);
        button("Exit Application", a, []() { exit(0); });
    }

    static void info_tab(float a) {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImDrawList* dl = w->DrawList;
        ImVec2 p = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;

        float pad = 16.f * S;
        float h = 44.f * S;
        float gap = 8.f * S;

        // Card 1: App Info
        dl->AddRectFilled(p, ImVec2(p.x + ww, p.y + h), col(clr::panel, a), 18.f);
        dl->AddRect(p, ImVec2(p.x + ww, p.y + h), col(clr::border, a), 18.f, 0, 1.2f);

        ImGui::PushFont(fontMedium);
        dl->AddText(ImVec2(p.x + pad, p.y + 8.f * S), col(clr::text_dim, a), "CLIENT");
        dl->AddText(ImVec2(p.x + pad, p.y + 24.f * S), col(clr::text, a), "Fatalium Native Overlay");

        ImVec2 bsz = ImGui::CalcTextSize("Active");
        float bx = p.x + ww - pad - bsz.x - 18.f;
        float by = p.y + (h - 24.f * S) * 0.5f;
        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bsz.x + 18.f, by + 24.f * S), col(clr::badge_green, a), 12.f);
        dl->AddRect(ImVec2(bx, by), ImVec2(bx + bsz.x + 18.f, by + 24.f * S), col(clr::accent, a * 0.4f), 12.f, 0, 1.0f);
        dl->AddText(ImVec2(bx + 9.f, by + (24.f * S - bsz.y) * 0.5f), col(clr::accent, a), "Active");
        ImGui::PopFont();

        ImGui::Dummy(ImVec2(0, h + gap));

        // Card 2: Version & Team
        ImVec2 p2(p.x, p.y + h + gap);
        dl->AddRectFilled(p2, ImVec2(p2.x + ww, p2.y + h), col(clr::panel, a), 18.f);
        dl->AddRect(p2, ImVec2(p2.x + ww, p2.y + h), col(clr::border, a), 18.f, 0, 1.2f);

        ImGui::PushFont(fontMedium);
        dl->AddText(ImVec2(p2.x + pad, p2.y + 8.f * S), col(clr::text_dim, a), "DEVELOPED BY");
        dl->AddText(ImVec2(p2.x + pad, p2.y + 24.f * S), col(clr::text, a), "FataliumLLC");

        ImVec2 vs = ImGui::CalcTextSize("1.0 (M3)");
        dl->AddText(ImVec2(p2.x + ww - pad - vs.x, p2.y + (h - vs.y) * 0.5f), col(clr::accent, a), "1.0 (M3)");
        ImGui::PopFont();

        ImGui::Dummy(ImVec2(0, h + gap));
    }

    static void subtabs(ImDrawList* dl, ImVec2 amin, ImVec2 amax, float a) {
        if (tab != 0) return;

        float pad = 12.f;
        float tw = (amax.x - amin.x - pad * 2) / vstc;

        for (int i = 0; i < vstc; i++) {
            float tx = amin.x + pad + i * tw;
            float ty = amin.y + 6.f;
            float w = tw - 8.f;
            float h = sth - 12.f;

            ImVec2 tmin(tx, ty);
            ImVec2 tmax(tx + w, ty + h);

            bool sel = (stab == i);
            bool hov = ImGui::IsMouseHoveringRect(tmin, tmax);

            float sa = anim("st_" + std::to_string(i), sel ? 1.f : 0.f, 15.f);
            float ha = anim("sth_" + std::to_string(i), hov && !sel ? 0.35f : 0.f, 15.f);

            // M3 Pill Subtabs with active glow
            if (sa > 0.01f) {
                dl->AddRectFilled(tmin, tmax, col(clr::active_nav, sa * a), 16.f);
                dl->AddRect(tmin, tmax, col(clr::accent, sa * a * 0.5f), 16.f, 0, 1.2f);
            } else if (ha > 0.01f) {
                dl->AddRectFilled(tmin, tmax, col(clr::panel, ha * a), 16.f);
            }

            ImVec4 tc = anim_col("stt_" + std::to_string(i), sel ? clr::accent : clr::text_dim, 15.f);

            ImGui::PushFont(fontMedium);
            ImVec2 tsz = ImGui::CalcTextSize(vstabs[i]);
            float ttx = tx + (w - tsz.x) * 0.5f;
            float tty = ty + (h - tsz.y) * 0.5f;
            dl->AddText(ImVec2(ttx, tty), col(tc, a), vstabs[i]);
            ImGui::PopFont();

            if (hov && ImGui::IsMouseClicked(0) && !popup() && !tsw && stab != i) {
                ttab = tab;
                tstab = i;
                tsw = true;
            }
        }
    }

    void render() {
        bar::render();

        // Render Floating Fatalium M3 Watermark
        render_watermark();

        float dt = ImGui::GetIO().DeltaTime;
        ma = lrp(ma, bar::g_open ? 1.f : 0.f, ImClamp(12.f * dt, 0.f, 1.f));

        if (ma > 0.01f) {
            ImDrawList* bg = ImGui::GetBackgroundDrawList();
            int da = (int)(200 * ma * bar::game_alpha());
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

        float ca = ma * ta;
        content_alpha = 1.f;

        // Material 3 Window Surface
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ma);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 28.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

        float cur_scale = ImClamp(cfg::menu::scale, 0.5f, 2.0f);
        float cur_mw = mw * cur_scale;
        float cur_mh = mh * cur_scale;
        float cur_sw = sw * cur_scale;

        ImVec2 wsz(cur_mw, cur_mh);
        ImGui::SetNextWindowSize(wsz, ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2((g_sw - cur_mw) * 0.5f, (g_sh - cur_mh) * 0.5f), ImGuiCond_Once);

        ImGuiWindowFlags wf = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove;

        if (ImGui::Begin("##m", nullptr, wf)) {
            ImVec2 wp = ImGui::GetWindowPos();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImGuiIO& io = ImGui::GetIO();
            ImVec2 mp = io.MousePos;

            shadow(wp, wsz, ma);

            // M3 Elevated Card Surface (#0F1511)
            dl->AddRectFilled(wp, ImVec2(wp.x + wsz.x, wp.y + wsz.y), col(clr::bg, ma), 28.f);
            dl->AddRect(wp, ImVec2(wp.x + wsz.x, wp.y + wsz.y), col(clr::border, ma), 28.f, 0, 1.2f);

            // M3 Header (FataliumLLC Title Bar)
            dl->AddRectFilled(ImVec2(wp.x, wp.y), ImVec2(wp.x + wsz.x, wp.y + hh), col(clr::sidebar, ma), 28.f, ImDrawFlags_RoundCornersTop);
            dl->AddLine(ImVec2(wp.x, wp.y + hh), ImVec2(wp.x + wsz.x, wp.y + hh), col(clr::border, ma), 1.2f);

            // Herokid Title: "FataliumLLC"
            ImGui::PushFont(fontBold);
            dl->AddText(ImVec2(wp.x + 24, wp.y + hh * 0.5f - fontBold->FontSize * 0.5f), col(clr::text, ma), "Fatalium");
            ImVec2 fsz = ImGui::CalcTextSize("Fatalium");
            dl->AddText(ImVec2(wp.x + 24 + fsz.x, wp.y + hh * 0.5f - fontBold->FontSize * 0.5f), col(clr::accent, ma), "LLC");
            ImGui::PopFont();

            // M3 Tonal Status Badge in Header
            ImGui::PushFont(fontDesc);
            const char* stxt = "Ready";
            ImVec2 stsz = ImGui::CalcTextSize(stxt);
            float badgeW = stsz.x + 28.f;
            float badgeH = 28.f;
            float badgeX = wp.x + wsz.x - badgeW - 24.f;
            float badgeY = wp.y + (hh - badgeH) * 0.5f;

            dl->AddRectFilled(ImVec2(badgeX, badgeY), ImVec2(badgeX + badgeW, badgeY + badgeH), col(clr::badge_green, ma), 14.f);
            dl->AddRect(ImVec2(badgeX, badgeY), ImVec2(badgeX + badgeW, badgeY + badgeH), col(clr::accent, ma * 0.35f), 14.f, 0, 1.0f);
            dl->AddCircleFilled(ImVec2(badgeX + 12.f, badgeY + badgeH * 0.5f), 4.0f, col(clr::accent, ma));
            dl->AddText(ImVec2(badgeX + 22.f, badgeY + (badgeH - stsz.y) * 0.5f), col(clr::accent, ma), stxt);
            ImGui::PopFont();

            // M3 Footer Bar
            dl->AddRectFilled(ImVec2(wp.x, wp.y + wsz.y - fh), ImVec2(wp.x + wsz.x, wp.y + wsz.y), col(clr::sidebar, ma), 28.f, ImDrawFlags_RoundCornersBottom);
            dl->AddLine(ImVec2(wp.x, wp.y + wsz.y - fh), ImVec2(wp.x + wsz.x, wp.y + wsz.y - fh), col(clr::border, ma), 1.2f);

            ImGui::PushFont(fontDesc);
            time_t now = time(nullptr);
            tm* ltm = localtime(&now);
            char tb[32];
            snprintf(tb, sizeof(tb), "%02d:%02d:%02d", ltm->tm_hour, ltm->tm_min, ltm->tm_sec);
            dl->AddText(ImVec2(wp.x + 20, wp.y + wsz.y - fh + (fh - fontDesc->FontSize) * 0.5f), col(clr::text_dim, ma), "SYSTEM TIME");
            ImVec2 lsz = ImGui::CalcTextSize("SYSTEM TIME  ");
            dl->AddText(ImVec2(wp.x + 20 + lsz.x, wp.y + wsz.y - fh + (fh - fontDesc->FontSize) * 0.5f), col(clr::accent, ma), tb);

            const char* devInfo = "SUPERUSER ACCESS GRANTED";
            ImVec2 dsz = ImGui::CalcTextSize(devInfo);
            dl->AddText(ImVec2(wp.x + wsz.x - dsz.x - 24, wp.y + wsz.y - fh + (fh - fontDesc->FontSize) * 0.5f), col(clr::text_dim, ma), devInfo);
            ImGui::PopFont();

            // M3 Navigation Island Sidebar
            ImVec2 smin(wp.x, wp.y + hh);
            ImVec2 smax(wp.x + cur_sw, wp.y + wsz.y - fh);

            dl->AddRectFilled(smin, smax, col(clr::sidebar, ma));
            dl->AddLine(ImVec2(smax.x, smin.y), ImVec2(smax.x, smax.y), col(clr::border, ma), 1.2f);

            float tsy = smin.y + 18;
            float th = 48.f;
            float tg = 8.f;
            float tp = 18.f;

            for (int i = 0; i < tc; i++) {
                float ty = tsy + i * (th + tg);
                float tx = smin.x + 12;
                float tw = cur_sw - 24;

                ImVec2 tmin(tx, ty);
                ImVec2 tmax(tx + tw, ty + th);

                bool sel = (tab == i);
                bool hov = ImGui::IsMouseHoveringRect(tmin, tmax);

                float sa = anim("t_" + std::to_string(i), sel ? 1.f : 0.f, 15.f);
                float ha = anim("th_" + std::to_string(i), hov && !sel ? 0.35f : 0.f, 15.f);

                // M3 Navigation Item (Pill Indicator)
                if (sa > 0.01f) {
                    dl->AddRectFilled(tmin, tmax, col(clr::active_nav, sa * ma), 22.f);
                    dl->AddRect(tmin, tmax, col(clr::accent, sa * ma * 0.45f), 22.f, 0, 1.2f);
                    dl->AddCircleFilled(ImVec2(tx + 14.f, ty + th * 0.5f), 3.5f, col(clr::accent, sa * ma));
                } else if (ha > 0.01f) {
                    dl->AddRectFilled(tmin, tmax, col(clr::panel, ha * ma), 22.f);
                }

                ImVec4 ttc = anim_col("tt_" + std::to_string(i), sel ? clr::accent : clr::text_dim, 15.f);

                ImGui::PushFont(fontMedium);
                float ny = ty + (th - fontMedium->FontSize) * 0.5f;
                dl->AddText(ImVec2(tx + (sel ? tp + 8.f : tp), ny), col(ttc, ma), tabs[i]);
                ImGui::PopFont();

                if (hov && ImGui::IsMouseClicked(0) && ma > 0.5f && !tsw) {
                    if (!popup() && tab != i) {
                        ttab = i;
                        tstab = 0;
                        tsw = true;
                    }
                    close();
                }
            }

            // Content Area & Subtabs
            float csx = wp.x + cur_sw + 1;
            float cex = wp.x + wsz.x;

            float hst = (tab == 0) ? 1.f : 0.f;
            float sah = sth * hst;

            ImVec2 stmin(csx, wp.y + hh);
            ImVec2 stmax(cex, stmin.y + sah);

            if (tab == 0) {
                dl->AddRectFilled(stmin, stmax, col(clr::subtab_bg, ma));
                dl->AddLine(ImVec2(stmin.x, stmax.y), ImVec2(stmax.x, stmax.y), col(clr::border, ma), 1.2f);
                subtabs(dl, stmin, stmax, ma);
            }

            float cp = 18.f;
            float sbw = 14.f;
            float sbg = 8.f;

            content_w = cex - csx - cp * 2 - sbg - sbw;

            float cw = content_w;
            float csy = stmax.y + cp;
            float ch = (wp.y + wsz.y - fh) - csy - cp;

            ImVec2 cpos = ImVec2(csx + cp, csy);
            ImVec2 cmax = ImVec2(cpos.x + cw, cpos.y + ch);

            ImGui::SetCursorScreenPos(cpos);

            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ca);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));

            ImGui::PushClipRect(cpos, cmax, true);

            content_alpha = ta;

            ImGui::BeginChild("##c", ImVec2(cw, ch), false, ImGuiWindowFlags_NoScrollbar);

            float sm = ImGui::GetScrollMaxY();

            bool chov = ImGui::IsMouseHoveringRect(cpos, cmax);
            if (chov && !popup()) {
                float wh = io.MouseWheel;
                if (wh != 0.f) scr_tgt -= wh * 60.f;
            }
            scr_tgt = ImClamp(scr_tgt, 0.f, ImMax(sm, 0.f));

            scr_cur = lrp(scr_cur, scr_tgt, ImClamp(16.f * dt, 0.f, 1.f));
            if (fabsf(scr_cur - scr_tgt) < 0.5f) scr_cur = scr_tgt;

            ImGui::SetScrollY(scr_cur);

            switch (tab) {
                case 0: visuals_tab(ma); break;
                case 1: settings_tab(ma); break;
                case 2: info_tab(ma); break;
            }

            sm = ImGui::GetScrollMaxY();
            scr_tgt = ImClamp(scr_tgt, 0.f, ImMax(sm, 0.f));

            ImGui::EndChild();
            ImGui::PopClipRect();

            ImGui::PopStyleColor(1);
            ImGui::PopStyleVar(2);

            // M3 Rounded Scrollbar
            float sbx = cmax.x + sbg;
            float sby = cpos.y;
            float sbh = ch;

            if (sm > 0.f) {
                dl->AddRectFilled(ImVec2(sbx, sby), ImVec2(sbx + sbw, sby + sbh), col(clr::sidebar, ma), 7.f);

                float sr = ch / (ch + sm);
                float gh = sbh * sr;
                gh = ImMax(gh, 36.f);

                float sn = scr_tgt / sm;
                float gy = sby + (sbh - gh) * sn;

                dl->AddRectFilled(ImVec2(sbx + 2, gy + 2), ImVec2(sbx + sbw - 2, gy + gh - 2), col(clr::accent, ma * 0.8f), 5.f);

                float sb_hitbox_pad = 25.f;
                ImRect sbr(ImVec2(sbx - sb_hitbox_pad, sby), ImVec2(sbx + sbw + 10.f, sby + sbh));
                bool sbhov = ImGui::IsMouseHoveringRect(sbr.Min, sbr.Max);
                static bool sbd = false;
                static float sbds = 0.f;

                if (sbhov && ImGui::IsMouseClicked(0) && !popup()) {
                    sbd = true;
                    sbds = mp.y - gy;
                }
                if (!ImGui::IsMouseDown(0)) sbd = false;

                if (sbd && sm > 0.f) {
                    float ngy = mp.y - sbds;
                    float nn = (ngy - sby) / (sbh - gh);
                    nn = ImClamp(nn, 0.f, 1.f);
                    scr_tgt = nn * sm;
                    scr_cur = scr_tgt;
                }
            }

            // Window drag behavior
            bool inm = (mp.x >= wp.x && mp.x <= wp.x + wsz.x && mp.y >= wp.y && mp.y <= wp.y + wsz.y);

            if (inm && !popup() && ImGui::IsMouseClicked(0)) {
                bool ont = false;
                for (int i = 0; i < tc; i++) {
                    float ty = tsy + i * (th + tg);
                    float tx = smin.x + 12;
                    float tw = cur_sw - 24;
                    if (mp.x >= tx && mp.x <= tx + tw && mp.y >= ty && mp.y <= ty + th) {
                        ont = true;
                        break;
                    }
                }

                bool inst = (tab == 0 && mp.y >= stmin.y && mp.y <= stmax.y && mp.x >= stmin.x);
                bool inca = (mp.x >= cpos.x && mp.x <= cmax.x && mp.y >= cpos.y && mp.y <= cmax.y);
                bool insb = (mp.x >= sbx - 25.f && mp.x <= sbx + sbw + 10.f && mp.y >= sby && mp.y <= sby + sbh);

                if (!ont && !inca && !insb && !inst) {
                    drag = true;
                    doff = ImVec2(mp.x - wp.x, mp.y - wp.y);
                }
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
