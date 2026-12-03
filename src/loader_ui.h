#pragma once
#include "imgui.h"
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <d3d11.h>
#include <map>
#include <string>
#include <wrl/client.h>
struct LoaderUI {
    int page = -1, game = 1, expanded = 4, accentIndex = 0;
    bool showPassword = false, activated = false;
    float shade = 0.055f, interfaceScale = 1.f, launchProgress = -1.f;
    float carousel = 1.f, navPosition = 0, loginPending = -1, activationPending = -1;
    bool animations = true;
    int lastPage = -99, heroGame = 1, previousHero = 1;
    float pageAge = 1, heroAge = 1, toastAge = 1;
    std::array<float, 5> keyOpen{0, 0, 0, 0, 1}, productOpen{0, 1, 0, 0, 0};
    std::map<std::string, float> hoverMotion, pressMotion;
    static float ease(float t) {
        t = std::clamp(t, 0.f, 1.f);
        return 1 - std::pow(1 - t, 4.f);
    }
    float approach(float &current, float target, float speed = 16) {
        current +=
            (target - current) * (animations ? 1 - std::exp(-speed * ImGui::GetIO().DeltaTime) : 1);
        if (std::abs(current - target) < .0005f)
            current = target;
        return current;
    }
    void transform(int start, float dy, float alpha, float zoom = 1, float cx = 500,
                   float cy = 300) {
        for (int i = start; i < draw->VtxBuffer.Size; i++) {
            auto &vertex = draw->VtxBuffer[i];
            vertex.pos.x = (vertex.pos.x - cx * scale) * zoom + cx * scale;
            vertex.pos.y = (vertex.pos.y - cy * scale) * zoom + cy * scale + dy * scale;
            unsigned a = (vertex.col >> 24) & 255;
            vertex.col = (vertex.col & 0xffffff) |
                         (static_cast<ImU32>(a * std::clamp(alpha, 0.f, 1.f)) << 24);
        }
    }
    void background() {
        for (int y = 0; y < 24; y++)
            for (int x = 0; x < 40; x++) {
                auto shadeAt = [&](float xx, float yy) {
                    float light = 5 * std::exp(-((xx - 820) * (xx - 820) / 140000 +
                                                 (yy - 120) * (yy - 120) / 95000)) +
                                  3 * std::exp(-((xx - 140) * (xx - 140) / 180000 +
                                                 (yy - 520) * (yy - 520) / 70000));
                    int baseValue = base & 255;
                    int v = std::clamp(baseValue + static_cast<int>(light), 0, 255);
                    return IM_COL32(v, v, v + std::min(2, 255 - v), 255);
                };
                float xx = x * 25.f, yy = y * 25.f;
                draw->AddRectFilledMultiColor(p(xx, yy), p(xx + 25, yy + 25), shadeAt(xx, yy),
                                              shadeAt(xx + 25, yy), shadeAt(xx + 25, yy + 25),
                                              shadeAt(xx, yy + 25));
            }
    }
    void update() {
        float dt = ImGui::GetIO().DeltaTime;
        pageAge += dt;
        toastAge += dt;
        heroAge += dt;
        if (loginPending >= 0) {
            loginPending -= dt;
            if (loginPending < 0) {
                page = 0;
                notify("SIGNED IN", username);
            }
        }
        if (activationPending >= 0) {
            activationPending -= dt;
            if (activationPending < 0) {
                activated = true;
                game = expanded;
                license[0] = 0;
                notify("KEY ACTIVATED", "ESP Overlay");
            }
        }
        if (game != heroGame) {
            previousHero = heroGame;
            heroGame = game;
            heroAge = 0;
        }
    }
    double toastUntil = 0;
    std::string toastTitle, toastBody;
    char username[96]{}, password[96]{}, license[128]{};
    ImDrawList *draw = nullptr;
    ImFont *body, *heading, *icons, *avatarIcons;
    std::map<int, ImFont *> bodyFonts, headingFonts;
    std::array<ID3D11ShaderResourceView *, 5> pictures{}, landscapes{};
    float scale = 1;
    ImU32 foreground, muted, surface, raised, base, accent;
    const char *names[5] = {"MARVEL RIVALS", "TARKOV", "RAINBOW SIX SIEGE", "GRAND THEFT AUTO",
                            "RUST"};
    const char *shortNames[5] = {"Marvel Rivals", "Tarkov", "Rainbow Six", "GTA", "Rust"};
    const char *products[5] = {"VISUALS SUITE", "ESP OVERLAY", "TACTICAL SUITE", "PLAYER RADAR",
                               "ESP OVERLAY"};
    const ImU32 accents[6] = {IM_COL32(186, 193, 204, 255), IM_COL32(255, 91, 109, 255),
                              IM_COL32(255, 147, 21, 255),  IM_COL32(21, 199, 118, 255),
                              IM_COL32(48, 129, 255, 255),  IM_COL32(148, 99, 255, 255)};
    ImVec2 p(float x, float y) const { return {x * scale, y * scale}; }
    void box(float x, float y, float w, float h, ImU32 c, float radius = 12) {
        draw->AddRectFilled(p(x, y), p(x + w, y + h), c, radius * scale);
    }
    ImFont *face(float size, bool strong) {
        int key = static_cast<int>(std::max(12.f, size));
        auto &bank = strong ? headingFonts : bodyFonts;
        auto it = bank.find(key);
        return it != bank.end() ? it->second : (strong ? heading : body);
    }
    void txt(float x, float y, const char *s, float size = 14, bool strong = false,
             ImU32 color = 0) {
        size = std::max(12.f, size);
        auto pos = p(x, y);
        pos.x = std::round(pos.x);
        pos.y = std::round(pos.y);
        draw->AddText(face(size, strong), std::round(size * scale), pos, color ? color : foreground,
                      s);
    }
    void centered(float x, float y, float w, const char *s, float size = 14, bool strong = false,
                  ImU32 color = 0) {
        size = std::max(12.f, size);
        auto *f = face(size, strong);
        float width = f->CalcTextSizeA(std::round(size * scale), FLT_MAX, 0, s).x / scale;
        txt(x + (w - width) * .5f, y, s, size, strong, color);
    }
    void stroke(float x, float y, float xx, float yy, ImU32 c, float t = 1.5f) {
        draw->AddLine(p(x, y), p(xx, yy), c, t * scale);
    }
    bool area(const char *id, float x, float y, float w, float h) {
        ImGui::SetCursorScreenPos(p(x, y));
        ImGui::InvisibleButton(id, p(w, h));
        if (ImGui::IsItemHovered())
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible)
            draw->AddRect(p(x, y), p(x + w, y + h), accent, 7 * scale, 0, scale);
        return ImGui::IsItemClicked() ||
               (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter));
    }
    void symbol(float x, float y, float size,
                ImU32 c) { // Two curved four-point stars from the reference mark.
        for (int n = 0; n < 2; n++) {
            float cx = x + (n ? size * .28f : size * .68f),
                  cy = y + (n ? size * .68f : size * .28f), r = size * (n ? .34f : .37f);
            draw->PathClear();
            draw->PathLineTo(p(cx, cy - r));
            draw->PathBezierCubicCurveTo(p(cx + r * .25f, cy - r * .18f),
                                         p(cx + r * .18f, cy - r * .25f), p(cx + r, cy));
            draw->PathBezierCubicCurveTo(p(cx + r * .18f, cy + r * .25f),
                                         p(cx + r * .25f, cy + r * .18f), p(cx, cy + r));
            draw->PathBezierCubicCurveTo(p(cx - r * .25f, cy + r * .18f),
                                         p(cx - r * .18f, cy + r * .25f), p(cx - r, cy));
            draw->PathBezierCubicCurveTo(p(cx - r * .18f, cy - r * .25f),
                                         p(cx - r * .25f, cy - r * .18f), p(cx, cy - r));
            draw->AddConcavePolyFilled(draw->_Path.Data, draw->_Path.Size, c);
            draw->PathClear();
        }
    }
    void ico(int type, float x, float y, ImU32 c) {
        static const char *glyphs[] = {u8"", u8"", u8"", u8"", u8"", u8"",
                                       u8"", u8"", u8"", u8"", u8"", u8"",
                                       u8"", u8"", u8"", u8""};
        if (type >= 0 && type < 16) {
            int first = draw->VtxBuffer.Size;
            draw->AddText(icons, std::round(16 * scale), p(x, y), c, glyphs[type]);
            if (type == 15) {
                float angle = static_cast<float>(ImGui::GetTime()) * 5, cx = (x + 8) * scale,
                      cy = (y + 8) * scale;
                for (int j = first; j < draw->VtxBuffer.Size; j++) {
                    auto &v = draw->VtxBuffer[j];
                    float xx = v.pos.x - cx, yy = v.pos.y - cy;
                    v.pos = {cx + xx * std::cos(angle) - yy * std::sin(angle),
                             cy + xx * std::sin(angle) + yy * std::cos(angle)};
                }
            }
        }
    }
    void image(int i, float x, float y, float w, float h, int alpha = 255, bool portrait = false) {
        auto *texture = portrait ? pictures[i] : landscapes[i];
        if (!texture) {
            box(x, y, w, h, raised);
            return;
        }
        Microsoft::WRL::ComPtr<ID3D11Resource> resource;
        texture->GetResource(&resource);
        Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
        resource.As(&tex);
        D3D11_TEXTURE2D_DESC desc{};
        tex->GetDesc(&desc);
        float source = static_cast<float>(desc.Width) / desc.Height, ratio = w / h;
        ImVec2 uv0(0, 0), uv1(1, 1);
        if (source > ratio) {
            float visible = ratio / source;
            uv0.x = (1 - visible) / 2;
            uv1.x = 1 - uv0.x;
        } else {
            float visible = source / ratio;
            uv0.y = (1 - visible) / 2;
            uv1.y = 1 - uv0.y;
        }
        draw->AddImageRounded((ImTextureID)texture, p(x, y), p(x + w, y + h), uv0, uv1,
                              IM_COL32(255, 255, 255, alpha), 12 * scale);
    }
    void fade(float x, float y, float w, float h, ImU32 bottom) {
        // Inset the last scanlines to preserve the image's rounded bottom corners.
        constexpr float radius = 12;
        for (int row = 0; row < static_cast<int>(h); row++) {
            float yy = static_cast<float>(row);
            float inset = 0;
            if (yy > h - radius) {
                float dy = yy - (h - radius);
                inset = radius - std::sqrt(std::max(0.f, radius * radius - dy * dy));
            }
            int a = static_cast<int>(((bottom >> 24) & 255) * yy / h);
            ImU32 c = (bottom & 0xffffff) | (static_cast<ImU32>(a) << 24);
            box(x + inset, y + yy, w - 2 * inset, 1.05f, c, 0);
        }
    }

    bool button(const char *id, float x, float y, float w, float h, const char *caption,
                bool primary = false) {
        box(x, y, w, h, primary ? accent : raised, 8);
        bool clicked = area(id, x, y, w, h);
        float hover = approach(hoverMotion[id], ImGui::IsItemHovered() ? 1.f : 0.f, 22);
        float press = approach(pressMotion[id], ImGui::IsItemActive() ? 1.f : 0.f, 28);
        if (hover > 0)
            box(x + press, y + press, w - press * 2, h - press * 2,
                IM_COL32(255, 255, 255, static_cast<int>(hover * 15)), 8);
        std::string clean(caption);
        if (clean.find("  >") != std::string::npos) {
            clean.resize(clean.find("  >"));
            ico(12, x + w - 30, y + (h - 16) / 2, primary ? IM_COL32(20, 22, 25, 255) : foreground);
        }
        centered(x, y + (h - 14) / 2, w, clean.c_str(), 14, false,
                 primary ? IM_COL32(20, 22, 25, 255) : foreground);
        return clicked;
    }
    bool input(const char *id, const char *hint, char *value, size_t length, float x, float y,
               float w, bool secret = false, float height = 38, bool transparent = false) {
        ImGui::PushFont(bodyFonts.at(14));
        ImGui::SetCursorScreenPos(p(x, y));
        ImGui::SetNextItemWidth(w * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, p(13, (height - 14) / 2));
        if (transparent)
            ImGui::PushStyleColor(ImGuiCol_FrameBg, {0, 0, 0, 0});
        bool result = ImGui::InputTextWithHint(id, hint, value, length,
                                               (secret ? ImGuiInputTextFlags_Password : 0) |
                                                   ImGuiInputTextFlags_EnterReturnsTrue);
        if (transparent)
            ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        ImGui::PopFont();
        return result;
    }
    void notify(const char *a, const char *b) {
        toastTitle = a;
        toastBody = b;
        toastUntil = ImGui::GetTime() + 3;
        toastAge = 0;
    }
    void
    login() { // Reference: two equal panels, compact form on the left, steel emblem on the right.
        box(0, 0, 1000, 600, IM_COL32(16, 16, 17, 255), 18);
        box(500, 0, 500, 600, accent, 18);
        for (int row = 0; row < 40; row++)
            for (int column = 0; column < 40; column++) {
                float x = 500 + column * 12.5f, y = row * 15.f;
                auto steel = [&](float xx, float yy) {
                    float distance = std::sqrt((xx - 540) * (xx - 540) + (yy - 135) * (yy - 135));
                    float band = std::exp(-std::pow((distance - 190) / 85, 2.f));
                    int brightness = static_cast<int>(band * 25 - (yy / 600) * 25);
                    return IM_COL32(std::clamp(186 + brightness, 0, 255),
                                    std::clamp(193 + brightness, 0, 255),
                                    std::clamp(204 + brightness, 0, 255), 255);
                };
                draw->AddRectFilledMultiColor(p(x, y), p(x + 12.5f, y + 15), steel(x, y),
                                              steel(x + 12.5f, y), steel(x + 12.5f, y + 15),
                                              steel(x, y + 15));
            }
        symbol(620, 165, 260, IM_COL32(24, 28, 35, 255));
        centered(65, 78, 370, "KAMPFW", 39, true);
        centered(55, 133, 390, "Welcome again, please log in to continue.", 13, false, muted);
        input("##username", "Username", username, sizeof(username), 90, 250, 320);
        bool submit = input("##password", "Password", password, sizeof(password), 90, 297, 320,
                            !showPassword);
        if (area("eye", 374, 301, 32, 32))
            showPassword = !showPassword;
        ico(showPassword ? 8 : 9, 382, 309, muted);
        if ((button("continue", 90, 350, 320, 37, "Continue") || submit) && loginPending < 0) {
            if (username[0] && password[0]) {
                loginPending = .72f;
                notify("SIGNING IN...", "Please wait");
            } else
                notify("SIGN IN", "Enter any username and password.");
        }
        centered(90, 402, 320, "OR", 11, false, muted);
        ico(10, 105, 440, foreground);
        if (button("purchase", 90, 430, 320, 37, "Purchasing a subscription"))
            notify("DEMO MODE", "Subscriptions are fictional.");
        centered(90, 487, 320, "Don't have an account? Sign up", 13, false, muted);
        if (area("signup", 90, 480, 320, 32))
            notify("DEMO MODE", "Any credentials work. Use Continue.");
        ico(5, 968, 20, IM_COL32(235, 238, 244, 255));
        if (area("closeLogin", 956, 8, 36, 36))
            PostQuitMessage(0);
    }
    void header() {
        box(0, 0, 1000, 62, surface, 0);
        symbol(22, 20, 22, foreground);
        txt(53, 20, "KAMPFW", 18, true);
        txt(176, 22, "/", 16, false, muted);
        txt(195, 23,
            page == 0   ? "Home"
            : page == 1 ? "Keys"
            : page == 2 ? "Inject"
                        : "Settings",
            14, false, muted);
        for (int i = 0; i < 3; i++) {
            float x = 422 + i * 59.f;
            if (i == 0 && page < 3) {
                approach(navPosition, static_cast<float>(page), 20);
                box(422 + navPosition * 59, 11, 46, 39, accent, 8);
            }
            ico(i, x + 15, 22, page == i ? IM_COL32(25, 29, 35, 255) : muted);
            std::string id = "nav" + std::to_string(i);
            if (area(id.c_str(), x, 9, 46, 43))
                page = i;
        }
        ico(3, 846, 23, muted);
        if (area("settings", 834, 10, 39, 41))
            page = 3;
        ico(4, 886, 23, muted);
        if (area("logout", 875, 10, 34, 41)) {
            page = -1;
            password[0] = 0;
        }
        draw->AddText(avatarIcons, std::round(26 * scale), p(919, 17), foreground, u8"");
        if (area("profile", 914, 10, 36, 41))
            notify("DEMO PROFILE", username);
        ico(5, 968, 24, muted);
        if (area("close", 956, 10, 36, 41))
            PostQuitMessage(0);
    }
    void spark(float x, float y, float w, float h) {
        const float points[] = {.1f,  .25f, .24f, .48f, .43f, .67f, .45f, .48f, .24f,
                                .28f, .43f, .24f, .29f, .23f, .38f, .3f,  .58f, .5f};
        for (int i = 0; i < 17; i++) {
            float a = x + w * i / 17, b = x + w * (i + 1) / 17;
            stroke(a, y + h * (1 - points[i]), b, y + h * (1 - points[i]), accent, 1.6f);
            stroke(b, y + h * (1 - points[i]), b, y + h * (1 - points[i + 1]), accent, 1.6f);
        }
    }
    void home() {
        box(16, 78, 635, 506, surface, 14);
        image(0, 16, 78, 635, 506, 38);
        fade(16, 78, 635, 506, surface);
        txt(37, 99, "WELCOME BACK", 11, false, muted);
        txt(37, 120, username, 21, true);
        carousel +=
            (static_cast<float>(game) - carousel) * std::min(1.f, ImGui::GetIO().DeltaTime * 12.f);
        draw->PushClipRect(p(28, 164), p(639, 551), true);
        for (int offset = -2; offset <= 2; offset++) {
            int idx = (game + offset + 5) % 5;
            float x = 220 + (offset + game - carousel) * 215.f;
            float y = offset == 0 ? 162.f : 202.f;
            float w = offset == 0 ? 223.f : 192.f;
            float h = offset == 0 ? 367.f : 300.f;
            image(idx, x, y, w, h, offset == 0 ? 255 : 135, true);
            fade(x, y + h * .65f, w, h * .35f, IM_COL32(8, 8, 9, 190));
            std::string id = "cover" + std::to_string(offset);
            if (area(id.c_str(), x, y, w, h))
                game = idx;
        }
        draw->PopClipRect();
        box(235, 543, 200, 26, raised, 13);
        ico(13, 250, 547, muted);
        ico(14, 410, 547, muted);
        if (area("left", 238, 540, 34, 34))
            game = (game + 4) % 5;
        if (area("right", 400, 540, 34, 34))
            game = (game + 1) % 5;
        for (int i = 0; i < 5; i++) {
            float x = 285 + i * 22.f;
            box(x, 555, i == game ? 16.f : 4.f, 4, i == game ? accent : muted, 2);
        }
        box(666, 78, 318, 147, surface, 14);
        draw->AddText(avatarIcons, std::round(26 * scale), p(682, 94), foreground, u8"");
        txt(716, 95, "ACTIVITY", 16, true);
        txt(716, 119, "Last 30 days", 11, false, muted);
        txt(914, 99, "19 days", 12, false, muted);
        for (int i = 0; i < 30; i++)
            draw->AddCircleFilled(p(694 + (i % 10) * 29.f, 158 + (i / 10) * 23.f), 3.4f * scale,
                                  (i * 7 % 5 < 2) ? accent : raised);
        for (int i = 0; i < 2; i++) {
            float x = 666 + i * 166.f;
            box(x, 239, 152, 142, surface, 12);
            ico(i == 0 ? 6 : 2, x + 15, 257, muted);
            txt(x + 40, 258, i == 0 ? "Online" : "Launches", 12, false, muted);
            txt(x + 16, 291, i == 0 ? "42.8 h" : "29", 21, true);
            txt(x + 114, 299, "14d", 10, false, muted);
            spark(x + 16, 330, 120, 31);
        }
        box(666, 395, 318, 189, surface, 13);
        txt(685, 415, "WHAT'S NEW", 16, true);
        txt(939, 419, "v1.0", 11, false, muted);
        const char *titles[] = {"Overlay engine v2", "Faster startup", "Config presets"};
        const char *descriptions[] = {"Smoother boxes, lower overhead.",
                                      "The loader opens 30% quicker.",
                                      "Save and swap setups in a click."};
        for (int i = 0; i < 3; i++) {
            float y = 451 + i * 43.f;
            draw->AddCircleFilled(p(689, y + 5), 3 * scale, i == 2 ? muted : foreground);
            txt(705, y - 2, titles[i], 12, false, i == 2 ? muted : foreground);
            txt(705, y + 15, descriptions[i], 10, false, muted);
            txt(928, y, i == 0 ? "Oct 24" : i == 1 ? "Oct 20" : "Oct 12", 10, false, muted);
        }
    }
    void keys() {
        box(16, 78, 968, 506, surface, 14);
        float y = 90;
        for (int i = 0; i < 5; i++) {
            bool open = i == expanded;
            float expansion = approach(keyOpen[i], open ? 1.f : 0.f, 18);
            float height = 37 + 248 * expansion;
            box(30, y, 940, height, i == expanded ? raised : surface, 11);
            txt(46, y + 8, names[i], 19, true, i == expanded ? foreground : muted);
            const char *state = i == 2   ? "Updating"
                                : i == 3 ? "Testing"
                                : i == 4 ? "Not safe"
                                         : "Undetected";
            ImU32 status = i == 2   ? IM_COL32(190, 171, 105, 255)
                           : i == 3 ? IM_COL32(112, 166, 210, 255)
                           : i == 4 ? IM_COL32(207, 124, 124, 255)
                                    : IM_COL32(117, 181, 143, 255);
            txt(860, y + 12, state, 13, false, status);
            std::string id = "keycard" + std::to_string(i);
            if (area(id.c_str(), 30, y, 940, 35))
                expanded = i;
            if (expansion > .002f) {
                draw->PushClipRect(p(30, y + 35), p(970, y + height), true);
                txt(46, y + 35, "ESP Overlay", 14, false, muted);
                box(46, y + 67, 431, 37, surface, 18);
                box(490, y + 67, 464, 37, surface, 18);
                ico(6, 59, y + 78, muted);
                txt(87, y + 79, "Last activation", 11, false, muted);
                txt(373, y + 79, "23.10.2026", 12);
                ico(6, 504, y + 78, muted);
                txt(533, y + 79, "Subscription ends", 11, false, muted);
                txt(852, y + 79, "06.11.2026", 12, false, status);
                image(i, 46, y + 119, 908, 154, 255);
                fade(46, y + 119, 908, 154, IM_COL32(16, 16, 18, 75));
                centered(46, y + 175, 908, names[i], 37, true);
                draw->PopClipRect();
            }
            y += height + 4;
        }
        box(30, 536, 940, 40, raised, 20);
        ico(activationPending >= 0 ? 15
            : activated            ? 7
                                   : 1,
            46, 548, activated ? IM_COL32(96, 202, 140, 255) : muted);
        input("##license", "Enter your key", license, sizeof(license), 70, 537, 728, false, 38,
              true);
        if (button("activate", 814, 542, 148, 28, "Activate key  >", true) &&
            activationPending < 0) {
            if (license[0]) {
                activationPending = .65f;
                notify("ACTIVATING KEY...", "Please wait");
            } else
                notify("ENTER A KEY", "Any nonempty key works in this demo.");
        }
    }
    void inject() {
        if (!activated) {
            box(16, 78, 968, 506, surface, 14);
            for (int i = 0; i < 5; i++)
                image(i, 30 + i * 188.f, 91, 177, 270, 85, true);
            fade(30, 160, 930, 220, surface);
            draw->AddCircleFilled(p(500, 325), 24 * scale, raised);
            ico(1, 492, 317, muted);
            centered(100, 388, 800, "NO ACTIVE KEYS", 25, true);
            centered(100, 429, 800, "Add a key to unlock injection for your games.", 14, false,
                     muted);
            if (button("addkey", 404, 488, 192, 43, "Add a key  >"))
                page = 1;
            return;
        }
        box(340, 78, 644, 506, surface, 14);
        float y = 78;
        for (int i = 0; i < 5; i++) {
            bool selected = i == game;
            float h = 70 + 94 * approach(productOpen[i], selected ? 1.f : 0.f, 18);
            image(i, 16, y, 308, h, selected ? 255 : 135);
            fade(16, y, 308, h, IM_COL32(0, 0, 0, 145));
            txt(34, y + h - 48, selected ? names[i] : shortNames[i], selected ? 16 : 13, selected);
            std::string id = "injectgame" + std::to_string(i);
            if (area(id.c_str(), 16, y, 308, h)) {
                game = i;
                launchProgress = -1;
            }
            y += h + 9;
        }
        float reveal = animations ? ease(heroAge / .32f) : 1;
        if (reveal < 1)
            image(previousHero, 355, 93, 614, 395);
        image(game, 355, 93, 614, 395, static_cast<int>(reveal * 255));
        if (launchProgress >= 0 && launchProgress < 1)
            box(355, 93, 614, 395, IM_COL32(8, 8, 10, 55), 12);
        fade(355, 250, 614, 238, IM_COL32(16, 16, 18, 210));
        txt(380, 402, products[game], 28, true);
        txt(380, 448, shortNames[game], 14, false, IM_COL32(210, 210, 214, 255));
        for (int i = 0; i < 3; i++) {
            box(355 + i * 135.f, 530, 123, 4, raised, 2);
            if (launchProgress >= 0)
                box(355 + i * 135.f, 530, 123 * std::clamp(launchProgress * 3 - i, 0.f, 1.f), 4,
                    accent, 2);
        }
        bool running = launchProgress >= 0 && launchProgress < 1;
        if (button("inject", 772, 508, 197, 51,
                   running               ? "Cancel"
                   : launchProgress >= 1 ? "Injected"
                                         : "Inject  >",
                   false)) {
            if (running) {
                launchProgress = -1;
                notify("CANCELLED", "Demo launch stopped");
            } else if (launchProgress < 0)
                launchProgress = 0;
        }
        if (launchProgress >= 0 && launchProgress < 1) {
            launchProgress = std::min(1.f, launchProgress + ImGui::GetIO().DeltaTime / 2.1f);
            if (launchProgress >= 1)
                notify("INJECTED", "Start the game");
        }
    }
    void settings() {
        box(16, 78, 476, 506, surface, 14);
        box(508, 78, 476, 506, surface, 14);
        txt(42, 106, "THEME", 23, true);
        txt(535, 106, "ACCENT", 23, true);
        box(42, 161, 424, 172, raised, 12);
        for (int i = 0; i < 5; i++)
            box(57 + i * 24.f, 177, i == 0 ? 8.f : 17.f, 6, i == 0 ? accent : muted, 3);
        box(57, 200, 237, 115, surface, 8);
        box(76, 226, 50, 69, raised, 8);
        box(134, 213, 70, 92, accent, 8);
        box(212, 226, 50, 69, raised, 8);
        box(148, 290, 43, 6, base, 3);
        box(303, 200, 147, 66, surface, 8);
        for (int i = 0; i < 21; i++)
            draw->AddCircleFilled(p(317 + (i % 7) * 19.f, 214 + (i / 7) * 18.f), 2.5f * scale,
                                  muted);
        box(303, 274, 147, 41, surface, 8);
        spark(314, 280, 125, 28);
        txt(42, 360, "Shade", 16);
        char percentage[16];
        std::snprintf(percentage, sizeof(percentage), "%.0f%%", shade * 100);
        txt(424, 360, percentage, 14, false, muted);
        draw->AddRectFilledMultiColor(p(42, 403), p(466, 417), IM_COL32(0, 0, 0, 255),
                                      IM_COL32(255, 255, 255, 255), IM_COL32(255, 255, 255, 255),
                                      IM_COL32(0, 0, 0, 255));
        area("shade", 42, 389, 424, 42);
        if (ImGui::IsItemActive())
            shade = std::clamp((ImGui::GetIO().MousePos.x / scale - 42) / 424.f, 0.f, 1.f);
        draw->AddCircle(p(42 + 424 * shade, 410), 12 * scale, foreground, 32, 2.5f * scale);
        for (int i = 0; i < 6; i++) {
            int v = i == 0 ? 0 : i == 1 ? 18 : i == 2 ? 64 : i == 3 ? 145 : i == 4 ? 238 : 255;
            box(42 + i * 73.f, 454, 59, 62, IM_COL32(v, v, v, 255), 13);
            std::string id = "shadepreset" + std::to_string(i);
            if (area(id.c_str(), 42 + i * 73.f, 454, 59, 62))
                shade = v / 255.f;
        }
        txt(42, 547, "Any shade, from black to white.", 14, false, muted);
        for (int i = 0; i < 6; i++) {
            float x = 535 + static_cast<float>(i % 3) * 140.f,
                  y = 161 + static_cast<float>(i / 3) * 99.f;
            box(x, y, 123, 82, accents[i], 18);
            if (i == accentIndex) {
                draw->AddRect(p(x - 5, y - 5), p(x + 128, y + 87), foreground, 22 * scale, 0,
                              2 * scale);
                ico(7, x + 54, y + 33, IM_COL32(20, 25, 32, 255));
            }
            std::string id = "color" + std::to_string(i);
            if (area(id.c_str(), x, y, 123, 82))
                accentIndex = i;
        }
        txt(535, 371,
            accentIndex == 0   ? "#BAC1CC"
            : accentIndex == 1 ? "#FF5B6D"
            : accentIndex == 2 ? "#FF9315"
            : accentIndex == 3 ? "#15C776"
            : accentIndex == 4 ? "#3081FF"
                               : "#9463FF",
            14, false, muted);
        txt(535, 432, "Interface size", 17);
        stroke(535, 485, 952, 485, raised, 4);
        area("uisize", 535, 470, 417, 32);
        if (ImGui::IsItemActive())
            interfaceScale =
                1.f + std::clamp((ImGui::GetIO().MousePos.x / scale - 535) / 417.f, 0.f, 1.f) * .5f;
        draw->AddCircleFilled(p(535 + 834 * (interfaceScale - 1), 485), 8 * scale, foreground);
        txt(535, 505, "1x", 13, false, muted);
        txt(918, 505, "1.5x", 13, false, muted);
        txt(535, 547, "Applies after a restart.", 14, false, muted);
    }
    void render() {
        scale = ImGui::GetIO().DisplaySize.x / 1000.f;
        update();
        float t = shade;
        int v = static_cast<int>(t * 255);
        bool light = t > .55f;
        base = IM_COL32(v, v, v, 255);
        int sv = std::clamp(v + (light ? -13 : 17), 0, 255),
            rv = std::clamp(v + (light ? -25 : 26), 0, 255);
        surface = IM_COL32(sv, sv, sv, 255);
        raised = IM_COL32(rv, rv, rv, 255);
        foreground = light ? IM_COL32(22, 22, 24, 255) : IM_COL32(239, 239, 242, 255);
        muted = light ? IM_COL32(82, 82, 86, 255) : IM_COL32(143, 143, 149, 255);
        accent = accents[accentIndex];
        auto &style = ImGui::GetStyle();
        style.Colors[ImGuiCol_FrameBg] = ImGui::ColorConvertU32ToFloat4(raised);
        style.Colors[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(foreground);
        style.Colors[ImGuiCol_TextDisabled] = ImGui::ColorConvertU32ToFloat4(muted);
        style.FrameRounding = 6 * scale;
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::Begin("KampfwCanvas", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoMove);
        draw = ImGui::GetWindowDrawList();
        background();
        if (page < 0)
            login();
        else {
            header();
            if (lastPage != page) {
                lastPage = page;
                pageAge = 0;
            }
            int pageVertices = draw->VtxBuffer.Size;
            if (page == 0)
                home();
            if (page == 1)
                keys();
            if (page == 2)
                inject();
            if (page == 3)
                settings();
            float arrival = animations ? ease(pageAge / .24f) : 1;
            transform(pageVertices, 8 * (1 - arrival), .25f + .75f * arrival);
        }
        if (ImGui::GetTime() < toastUntil) {
            float textWidth = std::max(
                face(17, true)->CalcTextSizeA(17 * scale, FLT_MAX, 0, toastTitle.c_str()).x / scale,
                face(12, false)->CalcTextSizeA(12 * scale, FLT_MAX, 0, toastBody.c_str()).x /
                    scale);
            float width = std::max(230.f, textWidth + 90);
            float x = (1000 - width) / 2;
            bool pending = toastTitle.find("...") != std::string::npos;
            float arrival = animations ? ease(toastAge / .32f) : 1;
            float remaining = static_cast<float>(toastUntil - ImGui::GetTime());
            float departure = animations ? ease(remaining / .23f) : 1;
            int first = draw->VtxBuffer.Size;
            box(x, 74, width, 74, IM_COL32(26, 27, 29, 245), 36);
            draw->AddCircleFilled(p(x + 32, 111), 19 * scale,
                                  pending ? IM_COL32(54, 58, 65, 255) : IM_COL32(39, 82, 57, 255));
            ico(pending ? 15 : 7, x + 25, 104,
                pending ? IM_COL32(186, 193, 204, 255) : IM_COL32(106, 202, 141, 255));
            txt(x + 62, 91, toastTitle.c_str(), 17, true, IM_COL32(240, 241, 243, 255));
            txt(x + 62, 116, toastBody.c_str(), 12, false, IM_COL32(154, 157, 164, 255));
            transform(first, -17 * (1 - arrival) - 8 * (1 - departure), arrival * departure,
                      .96f + .04f * arrival, 500, 111);
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }
};
