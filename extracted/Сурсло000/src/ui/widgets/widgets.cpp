
// ================================================================================
// Telegram:
// - Bot: https://t.me/imguisource_bot
// - ImGui Source: https://t.me/ImGui_Source_FIXNEY
// - shit src 🧨: https://t.me/il2cpp_src
// ================================================================================

#define IMGUI_DEFINE_MATH_OPERATORS
#include "widgets.hpp"
#include "Android_draw/draw.h"
#include <cmath>
#include <algorithm>
#include <functional>

namespace ui {

namespace style {
    static float dt = 0.016f;
    static bool clicked = false;

    static float lrp(float a, float b, float t) { return a + (b - a) * t; }
    static ImVec4 lrp_col(const ImVec4& a, const ImVec4& b, float t) {
        return ImVec4(lrp(a.x, b.x, t), lrp(a.y, b.y, t), lrp(a.z, b.z, t), lrp(a.w, b.w, t));
    }

    void tick() {
        clicked = false;
        static float lt = 0.f;
        float ct = ImGui::GetTime();
        if (lt > 0.f) {
            dt = ct - lt;
            dt = ImClamp(dt, 0.001f, 0.1f);
        }
        lt = ct;
    }

    float anim(const std::string& id, float tgt, float spd) {
        auto it = anims.find(id);
        if (it == anims.end()) {
            anims[id] = tgt;
            return tgt;
        }
        float t = ImClamp(spd * dt, 0.f, 1.f);
        it->second = lrp(it->second, tgt, t);
        if (fabsf(it->second - tgt) < 0.001f) it->second = tgt;
        return it->second;
    }

    ImVec4 anim_col(const std::string& id, const ImVec4& tgt, float spd) {
        auto it = anim_colors.find(id);
        if (it == anim_colors.end()) {
            anim_colors[id] = tgt;
            return tgt;
        }
        float t = ImClamp(spd * dt, 0.f, 1.f);
        it->second = lrp_col(it->second, tgt, t);
        return it->second;
    }

    ImU32 col(const ImVec4& c, float a) {
        return IM_COL32((int)(c.x * 255), (int)(c.y * 255), (int)(c.z * 255), (int)(c.w * 255 * a * content_alpha));
    }

    bool popup() { return popup_open || !active_popup.empty(); }
    void close() { active_popup = ""; popup_open = false; }

    void popups() {
        if (active_popup.empty()) return;
        float pa = anim(active_popup + "_pa", 1.f, 18.f);
        if (pa < 0.01f) { active_popup = ""; return; }
        if (pa > 0.15f && ImGui::IsMouseClicked(0) && !clicked) {
            active_popup = "";
            popup_open = false;
        }
    }
}

namespace widgets {
    using namespace style;

    static float sc() { return ui_scale > 0.01f ? ui_scale : 1.f; }

    bool checkbox(const char* name, bool* v, float a) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        const float s = sc();
        std::string ids = std::string("cb_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 68.f * s;
        float pad_l = 24.f * s;
        float pad_r = 28.f * s;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov = ImGui::IsMouseHoveringRect(r.Min, r.Max) && !popup();
        bool press = hov && ImGui::IsMouseReleased(0) && !clicked && !suppress_clicks;
        if (press) { *v = !*v; clicked = true; }

        float ca = anim(ids + "_c", *v ? 1.f : 0.f, 14.f);

        ImDrawList* dl = w->DrawList;

        // Pill toggle switch matching litvin/native_menu.cpp (72x38, r=19, knob 30x30, r=15)
        float tw = 72.f * s;
        float th = 38.f * s;
        float tx = r.Max.x - pad_r - tw;
        float ty = r.GetCenter().y - th * 0.5f;

        ImVec4 trk_col = lrp_col(clr::widget, clr::track_on, ca);
        dl->AddRectFilled(ImVec2(tx, ty), ImVec2(tx + tw, ty + th), col(trk_col, a), th * 0.5f);

        float k_sz = 30.f * s;
        float k_pad = 4.f * s;
        float kx_off = tx + k_pad;
        float kx_on = tx + tw - k_pad - k_sz;
        float kx = lrp(kx_off, kx_on, ca);
        float ky = ty + k_pad;

        dl->AddRectFilled(ImVec2(kx, ky), ImVec2(kx + k_sz, ky + k_sz), col(clr::knob, a), k_sz * 0.5f);

        ImGui::PushFont(fontMedium);
        ImVec4 tc = anim_col(ids + "_tc", *v ? clr::text : ImVec4(0.72f, 0.72f, 0.74f, 1.f), 12.f);
        float text_y = r.GetCenter().y - fontMedium->FontSize * 0.5f;
        dl->AddText(ImVec2(r.Min.x + pad_l, text_y), col(tc, a), name);
        ImGui::PopFont();

        return press;
    }

    static std::unordered_map<ImGuiID, bool> sl_active;
    static std::unordered_map<ImGuiID, bool> sl_locked;

    bool slider(const char* name, float* v, float mn, float mx, float a, const char* fmt) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        const float s = sc();
        std::string ids = std::string("sl_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 76.f * s;
        float pad_l = 24.f * s;
        float pad_r = 28.f * s;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        float bh = 8.f * s;
        float by = r.Max.y - 16.f * s - bh;
        ImRect bar(ImVec2(r.Min.x + pad_l, by), ImVec2(r.Max.x - pad_r, by + bh));
        ImRect bar_hit(ImVec2(bar.Min.x - 8.f * s, bar.Min.y - 14.f * s), ImVec2(bar.Max.x + 8.f * s, bar.Max.y + 14.f * s));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov = false, held = false;
        ImGui::ButtonBehavior(bar_hit, id, &hov, &held, ImGuiButtonFlags_None);

        if (held && !popup()) {
            if (sl_active.find(id) == sl_active.end()) {
                sl_active[id] = false;
                sl_locked[id] = false;
            }

            ImVec2 drag = ImGui::GetMouseDragDelta(0, 0.f);
            float dx = fabsf(drag.x);
            float dy = fabsf(drag.y);

            if (!sl_active[id] && !sl_locked[id]) {
                if (dy > 8.f) sl_locked[id] = true;
                else if (dx > 5.f) sl_active[id] = true;
            }

            if (sl_active[id]) {
                float mx_pos = ImGui::GetIO().MousePos.x;
                float nn = ImClamp((mx_pos - bar.Min.x) / bar.GetWidth(), 0.f, 1.f);
                *v = mn + nn * (mx - mn);
            }
        } else {
            sl_active.erase(id);
            sl_locked.erase(id);
        }

        float norm = (*v - mn) / (mx - mn);
        float na = anim(ids + "_n", norm, 20.f);

        ImDrawList* dl = w->DrawList;

        ImGui::PushFont(fontMedium);
        float ty = r.Min.y + 12.f * s;
        dl->AddText(ImVec2(r.Min.x + pad_l, ty), col(clr::text, a), name);

        char vb[32];
        snprintf(vb, sizeof(vb), fmt, *v);
        ImVec2 vs = ImGui::CalcTextSize(vb);
        dl->AddText(ImVec2(r.Max.x - pad_r - vs.x, ty), col(clr::text_dim, a), vb);
        ImGui::PopFont();

        dl->AddRectFilled(bar.Min, bar.Max, col(clr::widget, a), bh * 0.5f);

        float fw = bar.GetWidth() * na;
        if (fw > 1.f) {
            dl->AddRectFilled(bar.Min, ImVec2(bar.Min.x + fw, bar.Max.y), col(clr::accent, a), bh * 0.5f);
        }

        float gx = bar.Min.x + fw;
        float gy = bar.GetCenter().y;
        float gr = 9.f * s;
        dl->AddCircleFilled(ImVec2(gx, gy), gr, col(clr::knob, a), 16);
        dl->AddCircle(ImVec2(gx, gy), gr, col(clr::panel, a), 16, 1.5f);

        return held && sl_active[id];
    }

    static ImVec2 cmb_pos;
    static float cmb_w;
    static std::vector<const char*> cmb_items;
    static int* cmb_ptr = nullptr;

    bool combo(const char* name, int* v, const std::vector<const char*>& items, float a) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        const float s = sc();
        std::string ids = std::string("cmb_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 68.f * s;
        float pad_l = 24.f * s;
        float pad_r = 28.f * s;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        float bw = 186.f * s;
        float bh = 38.f * s;
        ImRect btn(ImVec2(r.Max.x - pad_r - bw, r.GetCenter().y - bh * 0.5f),
                   ImVec2(r.Max.x - pad_r, r.GetCenter().y + bh * 0.5f));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov = ImGui::IsMouseHoveringRect(btn.Min, btn.Max);
        bool other = !active_popup.empty() && active_popup != ids;
        bool press = hov && ImGui::IsMouseReleased(0) && !other && !clicked && !suppress_clicks;

        bool open = (active_popup == ids);

        if (press) {
            if (open) { active_popup = ""; popup_open = false; }
            else {
                active_popup = ids;
                popup_open = true;
                cmb_pos = ImVec2(btn.Min.x, btn.Max.y + 6.f * s);
                cmb_w = btn.GetWidth();
                cmb_items = items;
                cmb_ptr = v;
            }
            clicked = true;
        }

        float oa = anim(ids + "_o", open ? 1.f : 0.f, 12.f);
        float arrow_rot = anim(ids + "_ar", open ? 1.f : 0.f, 12.f);

        ImDrawList* dl = w->DrawList;

        ImGui::PushFont(fontMedium);
        float ty = r.GetCenter().y - fontMedium->FontSize * 0.5f;
        dl->AddText(ImVec2(r.Min.x + pad_l, ty), col(clr::text, a), name);
        ImGui::PopFont();

        dl->AddRectFilled(btn.Min, btn.Max, col(clr::widget, a), 11.f * s);
        dl->AddRect(btn.Min, btn.Max, col(clr::separator, a), 11.f * s);

        ImGui::PushFont(fontMedium);
        const char* prev = (*v >= 0 && *v < (int)items.size()) ? items[*v] : "";
        float py = btn.GetCenter().y - fontMedium->FontSize * 0.5f;
        dl->AddText(ImVec2(btn.Min.x + 14.f * s, py), col(clr::text, a), prev);
        ImGui::PopFont();

        float ax = btn.Max.x - 16.f * s;
        float ay = btn.GetCenter().y;
        float ar_sz = 5.f * s;
        float ar_off = 2.5f * s * (1.f - arrow_rot * 2.f);
        ImVec2 p1(ax - ar_sz, ay - ar_off);
        ImVec2 p2(ax + ar_sz, ay - ar_off);
        ImVec2 p3(ax, ay + ar_off + ar_sz * 0.5f * (1.f - arrow_rot * 2.f));
        if (arrow_rot > 0.5f) {
            p1 = ImVec2(ax - ar_sz, ay + ar_off);
            p2 = ImVec2(ax + ar_sz, ay + ar_off);
            p3 = ImVec2(ax, ay - ar_off - ar_sz * 0.5f * (arrow_rot * 2.f - 1.f));
        }
        dl->AddTriangleFilled(p1, p2, p3, col(clr::text_dim, a));

        if (oa > 0.01f && cmb_ptr == v) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();

            float ih = 40.f * s;
            float ph = items.size() * ih;
            float visible_h = ph * oa;

            ImVec2 pmin = cmb_pos;
            if (pmin.y + ph > g_sh - 10.f) pmin.y = btn.Min.y - ph - 6.f * s;
            ImVec2 pmax(pmin.x + cmb_w, pmin.y + ph);

            fg->PushClipRect(pmin, ImVec2(pmax.x, pmin.y + visible_h), true);
            fg->AddRectFilled(pmin, pmax, col(ImVec4(0.07f, 0.07f, 0.08f, 1.f), oa), 11.f * s);
            fg->AddRect(pmin, pmax, col(clr::separator, oa), 11.f * s);

            float iy = pmin.y;
            for (int i = 0; i < (int)items.size(); i++) {
                ImRect ir(ImVec2(pmin.x, iy), ImVec2(pmax.x, iy + ih));
                bool ihov = ImGui::IsMouseHoveringRect(ir.Min, ir.Max, false) && oa > 0.7f;
                bool isel = (i == *v);

                std::string item_id = ids + "_i" + std::to_string(i);
                float item_sa = anim(item_id + "_s", isel ? 1.f : 0.f, 12.f);

                if (isel) {
                    fg->AddRectFilled(ImVec2(ir.Min.x + 4.f * s, ir.Min.y + 4.f * s),
                                      ImVec2(ir.Max.x - 4.f * s, ir.Max.y - 4.f * s),
                                      col(clr::widget, oa), 8.f * s);
                }

                ImGui::PushFont(fontMedium);
                float tty = ir.GetCenter().y - fontMedium->FontSize * 0.5f;
                ImVec4 txt_col = lrp_col(clr::text_dim, clr::text, item_sa);
                fg->AddText(ImVec2(ir.Min.x + 14.f * s, tty), col(txt_col, oa), items[i]);
                ImGui::PopFont();

                if (ihov && ImGui::IsMouseClicked(0) && !clicked && open && oa > 0.7f) {
                    *v = i;
                    active_popup = "";
                    popup_open = false;
                    clicked = true;
                }

                iy += ih;
            }

            fg->PopClipRect();
        }

        return false;
    }

    static std::string cp_id = "";
    static ImVec4* cp_ptr = nullptr;
    static std::unordered_map<std::string, ImVec4> hsv_cache;
    static std::string picker = "";

    void colorpick(const char* name, ImVec4* v, float a) {
        if (a < 0.01f) return;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return;

        const float s = sc();
        std::string ids = std::string("cp_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 68.f * s;
        float pad_l = 24.f * s;
        float pad_r = 28.f * s;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return;

        bool hov = ImGui::IsMouseHoveringRect(r.Min, r.Max);
        bool other = !active_popup.empty() && active_popup != ids;
        bool press = hov && ImGui::IsMouseReleased(0) && !other && !clicked && !suppress_clicks;

        bool open = (active_popup == ids);

        if (press) {
            if (open) { active_popup = ""; popup_open = false; }
            else {
                active_popup = ids;
                popup_open = true;
                cp_id = ids;
                cp_ptr = v;
                if (hsv_cache.find(ids) == hsv_cache.end()) {
                    float hh, ss, vv;
                    ImGui::ColorConvertRGBtoHSV(v->x, v->y, v->z, hh, ss, vv);
                    hsv_cache[ids] = ImVec4(hh, ss, vv, 1.f);
                }
            }
            clicked = true;
        }

        float oa = anim(ids + "_o", open ? 1.f : 0.f, 18.f);

        ImDrawList* dl = w->DrawList;

        ImGui::PushFont(fontMedium);
        float ty = r.GetCenter().y - fontMedium->FontSize * 0.5f;
        dl->AddText(ImVec2(r.Min.x + pad_l, ty), col(clr::text, a), name);
        ImGui::PopFont();

        float bw = 56.f * s;
        float bh = 30.f * s;
        float bx = r.Max.x - pad_r - bw;
        float by = r.GetCenter().y - bh * 0.5f;

        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh),
                          IM_COL32((int)(v->x * 255), (int)(v->y * 255), (int)(v->z * 255), (int)(255 * a * content_alpha)),
                          9.f * s);
        ImVec4 bc = anim_col(ids + "_bc", open ? clr::accent : clr::separator, 14.f);
        dl->AddRect(ImVec2(bx, by), ImVec2(bx + bw, by + bh), col(bc, a), 9.f * s, 0, 1.5f);

        if (oa > 0.01f && cp_ptr == v) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();

            if (hsv_cache.find(ids) == hsv_cache.end()) {
                float hh, ss, vv;
                ImGui::ColorConvertRGBtoHSV(v->x, v->y, v->z, hh, ss, vv);
                hsv_cache[ids] = ImVec4(hh, ss, vv, 1.f);
            }
            ImVec4& hsv = hsv_cache[ids];

            float sv_sz = 200.f * s;
            float hue_w = 34.f * s;
            float p = 14.f * s;
            float gap = 12.f * s;
            float pw = p + sv_sz + gap + hue_w + p;
            float ph = p + sv_sz + p;

            ImVec2 pmin(r.Max.x - pad_r - pw, r.Max.y + 6.f * s);
            if (pmin.y + ph > g_sh - 12.f) pmin.y = r.Min.y - ph - 6.f * s;
            pmin.x = ImClamp(pmin.x, 12.f, g_sw - pw - 12.f);
            pmin.y = ImClamp(pmin.y, 12.f, g_sh - ph - 12.f);
            ImVec2 pmax(pmin.x + pw, pmin.y + ph);

            fg->AddRectFilled(pmin, pmax, col(ImVec4(0.07f, 0.07f, 0.08f, 1.f), oa), 14.f * s);
            fg->AddRect(pmin, pmax, col(clr::separator, oa), 14.f * s);

            if (oa > 0.1f) {
                ImVec2 sv_min(pmin.x + p, pmin.y + p);
                ImVec2 sv_max(sv_min.x + sv_sz, sv_min.y + sv_sz);

                ImVec2 hue_min(sv_max.x + gap, sv_min.y);
                ImVec2 hue_max(hue_min.x + hue_w, sv_max.y);

                ImVec4 hc;
                ImGui::ColorConvertHSVtoRGB(hsv.x, 1.f, 1.f, hc.x, hc.y, hc.z);
                ImU32 hu32 = IM_COL32((int)(hc.x * 255), (int)(hc.y * 255), (int)(hc.z * 255), (int)(255 * oa));

                fg->AddRectFilled(sv_min, sv_max, col(clr::widget, oa));
                fg->AddRectFilledMultiColor(sv_min, sv_max, IM_COL32(255, 255, 255, (int)(255 * oa)), hu32, hu32, IM_COL32(255, 255, 255, (int)(255 * oa)));
                fg->AddRectFilledMultiColor(sv_min, sv_max, IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, (int)(255 * oa)), IM_COL32(0, 0, 0, (int)(255 * oa)));
                fg->AddRect(sv_min, sv_max, col(clr::separator, oa));

                fg->AddRectFilled(hue_min, hue_max, col(clr::widget, oa));
                float seg = (hue_max.y - hue_min.y) / 6.f;
                for (int i = 0; i < 6; i++) {
                    ImVec4 c1, c2;
                    ImGui::ColorConvertHSVtoRGB(i / 6.f, 1.f, 1.f, c1.x, c1.y, c1.z);
                    ImGui::ColorConvertHSVtoRGB((i + 1) / 6.f, 1.f, 1.f, c2.x, c2.y, c2.z);
                    fg->AddRectFilledMultiColor(
                        ImVec2(hue_min.x + 2, hue_min.y + seg * i),
                        ImVec2(hue_max.x - 2, hue_min.y + seg * (i + 1)),
                        IM_COL32((int)(c1.x * 255), (int)(c1.y * 255), (int)(c1.z * 255), (int)(255 * oa)),
                        IM_COL32((int)(c1.x * 255), (int)(c1.y * 255), (int)(c1.z * 255), (int)(255 * oa)),
                        IM_COL32((int)(c2.x * 255), (int)(c2.y * 255), (int)(c2.z * 255), (int)(255 * oa)),
                        IM_COL32((int)(c2.x * 255), (int)(c2.y * 255), (int)(c2.z * 255), (int)(255 * oa))
                    );
                }
                fg->AddRect(hue_min, hue_max, col(clr::separator, oa));

                ImGuiIO& io = ImGui::GetIO();
                ImVec2 mp = io.MousePos;

                if (io.MouseDown[0]) {
                    if (picker.empty()) {
                        if (mp.x >= sv_min.x && mp.x <= sv_max.x && mp.y >= sv_min.y && mp.y <= sv_max.y) picker = ids + "_sv";
                        else if (mp.x >= hue_min.x && mp.x <= hue_max.x && mp.y >= hue_min.y && mp.y <= hue_max.y) picker = ids + "_hue";
                    }

                    if (picker == ids + "_sv") {
                        hsv.y = ImClamp((mp.x - sv_min.x) / (sv_max.x - sv_min.x), 0.f, 1.f);
                        hsv.z = 1.f - ImClamp((mp.y - sv_min.y) / (sv_max.y - sv_min.y), 0.f, 1.f);
                        ImGui::ColorConvertHSVtoRGB(hsv.x, hsv.y, hsv.z, v->x, v->y, v->z);
                        clicked = true;
                    } else if (picker == ids + "_hue") {
                        hsv.x = ImClamp((mp.y - hue_min.y) / (hue_max.y - hue_min.y), 0.f, 1.f);
                        ImGui::ColorConvertHSVtoRGB(hsv.x, hsv.y, hsv.z, v->x, v->y, v->z);
                        clicked = true;
                    }
                } else {
                    picker = "";
                }

                float cx = sv_min.x + hsv.y * (sv_max.x - sv_min.x);
                float cy = sv_min.y + (1.f - hsv.z) * (sv_max.y - sv_min.y);
                fg->AddCircle(ImVec2(cx, cy), 7.f * s, IM_COL32(0, 0, 0, (int)(220 * oa)), 16, 2.5f);
                fg->AddCircle(ImVec2(cx, cy), 6.f * s, IM_COL32(255, 255, 255, (int)(255 * oa)), 16, 1.8f);

                float hy = hue_min.y + hsv.x * (hue_max.y - hue_min.y);
                fg->AddRectFilled(ImVec2(hue_min.x - 2.f, hy - 2.f * s), ImVec2(hue_max.x + 2.f, hy + 2.f * s), IM_COL32(255, 255, 255, (int)(255 * oa)), 2.f);
            }
        }
    }

    void separator(float a) {
        if (a < 0.01f) return;

        const float s = sc();
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImVec2 pos = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;

        ImDrawList* dl = w->DrawList;
        dl->AddLine(ImVec2(pos.x + 24.f * s, pos.y), ImVec2(pos.x + ww - 23.f * s, pos.y),
                    col(clr::separator, a), 1.f);

        ImGui::Dummy(ImVec2(0, 1.f));
    }

    bool button(const char* name, float a, std::function<void()> on_click) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        const float s = sc();
        std::string ids = std::string("btn_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h = 64.f * s;
        float pad_l = 24.f * s;
        float pad_r = 28.f * s;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));
        ImRect btn(ImVec2(r.Min.x + pad_l, r.Min.y + 8.f * s), ImVec2(r.Max.x - pad_r, r.Max.y - 8.f * s));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov = ImGui::IsMouseHoveringRect(btn.Min, btn.Max) && !popup();
        bool press = hov && ImGui::IsMouseReleased(0) && !clicked && !suppress_clicks;
        if (press) clicked = true;

        float ha = anim(ids + "_h", hov ? 1.f : 0.f, 14.f);

        ImDrawList* dl = w->DrawList;
        ImVec4 bg = lrp_col(clr::widget, ImVec4(0.16f, 0.16f, 0.18f, 1.f), ha);
        dl->AddRectFilled(btn.Min, btn.Max, col(bg, a), 12.f * s);
        dl->AddRect(btn.Min, btn.Max, col(clr::separator, a), 12.f * s);

        ImGui::PushFont(fontMedium);
        ImVec2 ts = ImGui::CalcTextSize(name);
        float tx = btn.GetCenter().x - ts.x * 0.5f;
        float ty = btn.GetCenter().y - ts.y * 0.5f;
        dl->AddText(ImVec2(tx, ty), col(clr::text, a), name);
        ImGui::PopFont();

        if (press && on_click) {
            on_click();
        }

        return press;
    }
}

}
