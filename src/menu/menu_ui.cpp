#include "menu/menu_ui.hpp"

#include <cstdio>
#include <cstring>

#include "menu/features.hpp"
#include "natives/natives.hpp"

namespace MenuUI {

namespace {

// GTA V Pad Control IDs (PS4 DualShock 4)
constexpr int kCtrlFrontendDown   = 187;
constexpr int kCtrlFrontendUp     = 188;
constexpr int kCtrlFrontendLeft   = 189;
constexpr int kCtrlFrontendRight  = 190;
constexpr int kCtrlFrontendAccept = 201; // Cross
constexpr int kCtrlFrontendCancel = 202; // Circle
constexpr int kCtrlFrontendSquare = 203; // Square
constexpr int kCtrlFrontendLB     = 205; // L1
constexpr int kCtrlFrontendRB     = 206; // R1

constexpr float kMenuX      = 0.82f;
constexpr float kMenuWidth  = 0.24f;
constexpr float kHeaderY    = 0.14f;
constexpr float kHeaderH    = 0.075f;
constexpr float kSubBarH    = 0.032f;
constexpr float kRowH       = 0.034f;

constexpr Theme kThemes[] = {
    { "GoldHEN Gold",  {218, 165,  32, 235}, { 15,  15,  15, 255}, { 14,  14,  18, 205}, {218, 165,  32, 220}, {245, 245, 245, 255} },
    { "Neon Cyan",     {  0, 195, 235, 235}, { 10,  15,  20, 255}, { 10,  14,  22, 205}, {  0, 195, 235, 210}, {240, 250, 255, 255} },
    { "Crimson Red",   {205,  35,  45, 235}, {255, 255, 255, 255}, { 16,  12,  14, 205}, {205,  35,  45, 215}, {245, 245, 245, 255} },
    { "Emerald Green", { 35, 190, 105, 235}, { 10,  20,  15, 255}, { 12,  18,  14, 205}, { 35, 190, 105, 215}, {245, 255, 245, 255} },
};

State g_state{};
const char* g_current_title    = nullptr;
const char* g_current_subtitle = nullptr;
const char* g_active_desc      = nullptr;

const Theme& ActiveTheme() {
    const int count = static_cast<int>(sizeof(kThemes) / sizeof(kThemes[0]));
    int idx = g_state.theme_index;
    if (idx < 0 || idx >= count) idx = 0;
    return kThemes[idx];
}

void DrawRect(float x, float y, float w, float h, Color c) {
    GRAPHICS::DRAW_RECT(x, y, w, h, c.r, c.g, c.b, c.a);
}

void PlayUiSound(const char* name) {
    AUDIO::PLAY_SOUND_FRONTEND(-1, name, "HUD_FRONTEND_DEFAULT_SOUNDSET", true);
}

bool CheckToggleComboPressed() {
    if (g_state.keybind_index == 1) {
        return PAD::IS_DISABLED_CONTROL_PRESSED(0, kCtrlFrontendRight) &&
               PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, kCtrlFrontendSquare);
    }
    if (g_state.keybind_index == 2) {
        return PAD::IS_DISABLED_CONTROL_PRESSED(0, kCtrlFrontendRB) &&
               PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, kCtrlFrontendSquare);
    }
    return PAD::IS_DISABLED_CONTROL_PRESSED(0, kCtrlFrontendLB) &&
           PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, kCtrlFrontendRight);
}

void DisableConflictingControls() {
    const int exclusive[] = {
        kCtrlFrontendDown, kCtrlFrontendUp, kCtrlFrontendLeft, kCtrlFrontendRight,
        kCtrlFrontendAccept, kCtrlFrontendCancel, kCtrlFrontendSquare
    };
    for (int ctrl : exclusive) {
        PAD::DISABLE_CONTROL_ACTION(0, ctrl, true);
        PAD::SET_INPUT_EXCLUSIVE(0, ctrl);
    }

    const int blocked[] = {
        19 /* Character Wheel */, 21 /* Sprint */, 22 /* Jump */, 27 /* Phone */,
        37 /* Weapon Wheel */, 48 /* HUD Special */, 85 /* Radio Wheel */,
        172, 173, 174, 175, 176, 177 /* Cellphone D-Pad/Buttons */
    };
    for (int ctrl : blocked) {
        PAD::DISABLE_CONTROL_ACTION(0, ctrl, true);
    }
}

void HandleNavigationInput() {
    ++g_state.frame_counter;
    g_state.just_pressed_select = false;
    g_state.just_pressed_left   = false;
    g_state.just_pressed_right  = false;

    if (CheckToggleComboPressed()) {
        if (g_state.current_menu == SubmenuId::Closed) {
            g_state.history_depth = 0;
            g_state.option_index  = 0;
            g_state.current_menu  = SubmenuId::Main;
            PlayUiSound("YES");
        } else {
            g_state.current_menu  = SubmenuId::Closed;
            PlayUiSound("BACK");
        }
        g_state.last_nav_tick = g_state.frame_counter;
        return;
    }

    if (g_state.current_menu == SubmenuId::Closed) return;

    DisableConflictingControls();

    const bool can_repeat = (g_state.frame_counter - g_state.last_nav_tick) > 8;

    auto pressed_or_held = [can_repeat](int ctrl) -> bool {
        if (PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, ctrl)) return true;
        return can_repeat && PAD::IS_DISABLED_CONTROL_PRESSED(0, ctrl);
    };

    if (pressed_or_held(kCtrlFrontendUp)) {
        if (g_state.option_count > 0) {
            g_state.option_index = (g_state.option_index - 1 + g_state.option_count) % g_state.option_count;
            PlayUiSound("NAV_UP_DOWN");
        }
        g_state.last_nav_tick = g_state.frame_counter;
    } else if (pressed_or_held(kCtrlFrontendDown)) {
        if (g_state.option_count > 0) {
            g_state.option_index = (g_state.option_index + 1) % g_state.option_count;
            PlayUiSound("NAV_UP_DOWN");
        }
        g_state.last_nav_tick = g_state.frame_counter;
    }

    g_state.just_pressed_left   = pressed_or_held(kCtrlFrontendLeft);
    g_state.just_pressed_right  = pressed_or_held(kCtrlFrontendRight);
    g_state.just_pressed_select = PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, kCtrlFrontendAccept);

    if (g_state.just_pressed_left || g_state.just_pressed_right) {
        g_state.last_nav_tick = g_state.frame_counter;
        PlayUiSound("NAV_UP_DOWN");
    }
    if (g_state.just_pressed_select) {
        PlayUiSound("SELECT");
    }

    if (PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, kCtrlFrontendCancel)) {
        PlayUiSound("BACK");
        GoBack();
    }
}

bool IsRowVisible(int row_idx, int& visible_slot_out) {
    const int total = g_state.option_count;
    const int max_v = g_state.max_visible;
    int start = 0;

    if (total > max_v && g_state.option_index >= max_v) {
        start = g_state.option_index - max_v + 1;
    }
    if (row_idx < start || row_idx >= start + max_v) {
        return false;
    }
    visible_slot_out = row_idx - start;
    return true;
}

float RowCenterY(int visible_slot) {
    const float first_row_top = kHeaderY + (kHeaderH * 0.5f) + kSubBarH;
    return first_row_top + (static_cast<float>(visible_slot) + 0.5f) * kRowH;
}

bool DrawBaseRow(const char* label, const char* right_text, Color right_color, const char* desc) {
    const int row_idx = g_state.option_count++;
    const bool selected = (row_idx == g_state.option_index);

    if (selected && desc) {
        g_active_desc = desc;
    }

    int slot = 0;
    if (IsRowVisible(row_idx, slot)) {
        const Theme& t = ActiveTheme();
        const float y = RowCenterY(slot);
        DrawRect(kMenuX, y, kMenuWidth, kRowH, selected ? t.highlight : t.background);

        const Color label_col = selected ? Color{15, 15, 15, 255} : t.text;
        DrawText(label, kMenuX - (kMenuWidth * 0.47f), y - 0.013f, 0.34f, label_col, 0, false, false);

        if (right_text && *right_text) {
            const Color badge_col = selected ? Color{15, 15, 15, 255} : right_color;
            DrawText(right_text, kMenuX + (kMenuWidth * 0.47f), y - 0.013f, 0.33f, badge_col, 0, false, true);
        }
    }

    return selected;
}

} // namespace

State& GetState() { return g_state; }

void DrawText(const char* text, float x, float y, float scale, Color color, int font, bool center, bool right_align) {
    HUD::SET_TEXT_FONT(font);
    HUD::SET_TEXT_SCALE(scale, scale);
    HUD::SET_TEXT_COLOUR(color.r, color.g, color.b, color.a);
    HUD::SET_TEXT_CENTRE(center);
    HUD::SET_TEXT_RIGHT_JUSTIFY(right_align);
    HUD::SET_TEXT_WRAP(0.0f, right_align ? x : 1.0f);
    HUD::SET_TEXT_DROP_SHADOW();
    HUD::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
    HUD::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text);
    HUD::END_TEXT_COMMAND_DISPLAY_TEXT(x, y);
}

void Toast(const char* msg) {
    HUD::BEGIN_TEXT_COMMAND_THEFEED_POST("STRING");
    HUD::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(msg);
    HUD::END_TEXT_COMMAND_THEFEED_POST_TICKER(false, false);
}

void OpenSubmenu(SubmenuId id) {
    if (g_state.history_depth < 8) {
        g_state.history[g_state.history_depth++] = g_state.current_menu;
    }
    g_state.current_menu = id;
    g_state.option_index = 0;
}

void GoBack() {
    if (g_state.history_depth > 0) {
        g_state.current_menu = g_state.history[--g_state.history_depth];
        g_state.option_index = 0;
    } else {
        g_state.current_menu = SubmenuId::Closed;
    }
}

void BeginFrame(const char* title, const char* subtitle) {
    g_current_title    = title;
    g_current_subtitle = subtitle;
    g_active_desc      = nullptr;
    g_state.option_count = 0;
}

void EndFrame(const char* active_desc) {
    if (g_state.option_count > 0 && g_state.option_index >= g_state.option_count) {
        g_state.option_index = g_state.option_count - 1;
    }

    const Theme& t = ActiveTheme();

    DrawRect(kMenuX, kHeaderY, kMenuWidth, kHeaderH, t.accent);
    DrawText(g_current_title ? g_current_title : "GOLDHEN MENU",
             kMenuX, kHeaderY - 0.022f, 0.70f, t.header_text, 1, true, false);

    const float sub_y = kHeaderY + (kHeaderH * 0.5f) + (kSubBarH * 0.5f);
    DrawRect(kMenuX, sub_y, kMenuWidth, kSubBarH, {10, 10, 12, 235});
    DrawText(g_current_subtitle ? g_current_subtitle : "",
             kMenuX - (kMenuWidth * 0.47f), sub_y - 0.012f, 0.30f, t.accent, 0, false, false);

    char counter[32];
    const int shown_idx = (g_state.option_count > 0) ? (g_state.option_index + 1) : 0;
    std::snprintf(counter, sizeof(counter), "%d / %d", shown_idx, g_state.option_count);
    DrawText(counter, kMenuX + (kMenuWidth * 0.47f), sub_y - 0.012f, 0.30f, t.text, 0, false, true);

    const int visible_rows = (g_state.option_count < g_state.max_visible) ? g_state.option_count : g_state.max_visible;
    const float footer_y = kHeaderY + (kHeaderH * 0.5f) + kSubBarH + (static_cast<float>(visible_rows) * kRowH) + (kSubBarH * 0.5f);
    const char* desc_text = active_desc ? active_desc : (g_active_desc ? g_active_desc : "D-Pad: Navigate | X: Select | O: Back");
    DrawRect(kMenuX, footer_y, kMenuWidth, kSubBarH, {10, 10, 12, 235});
    DrawText(desc_text, kMenuX - (kMenuWidth * 0.47f), footer_y - 0.012f, 0.27f, {205, 205, 205, 255}, 0, false, false);
}

bool Option(const char* label, const char* desc) {
    const bool selected = DrawBaseRow(label, nullptr, {255, 255, 255, 255}, desc);
    return selected && g_state.just_pressed_select;
}

bool Toggle(const char* label, bool& value, const char* desc) {
    const Color col = value ? Color{70, 225, 120, 255} : Color{230, 80, 80, 255};
    const bool selected = DrawBaseRow(label, value ? "[ON]" : "[OFF]", col, desc);
    if (selected && (g_state.just_pressed_select || g_state.just_pressed_left || g_state.just_pressed_right)) {
        value = !value;
        return true;
    }
    return false;
}

bool IntSlider(const char* label, int& value, int min_v, int max_v, int step, const char* desc) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "< %d >", value);
    const bool selected = DrawBaseRow(label, buf, ActiveTheme().accent, desc);
    if (!selected) return false;

    if (g_state.just_pressed_left) {
        value = (value - step < min_v) ? max_v : (value - step);
        return true;
    }
    if (g_state.just_pressed_right || g_state.just_pressed_select) {
        value = (value + step > max_v) ? min_v : (value + step);
        return true;
    }
    return false;
}

bool ListOption(const char* label, const char* const* items, int count, int& index, const char* desc) {
    if (count <= 0) return false;
    if (index < 0 || index >= count) index = 0;

    char buf[64];
    std::snprintf(buf, sizeof(buf), "< %s >", items[index]);
    const bool selected = DrawBaseRow(label, buf, ActiveTheme().accent, desc);
    if (!selected) return false;

    if (g_state.just_pressed_left) {
        index = (index - 1 + count) % count;
        return true;
    }
    if (g_state.just_pressed_right || g_state.just_pressed_select) {
        index = (index + 1) % count;
        return true;
    }
    return false;
}

bool SubmenuLink(const char* label, SubmenuId target, const char* desc) {
    const bool selected = DrawBaseRow(label, ">>", ActiveTheme().accent, desc);
    if (selected && g_state.just_pressed_select) {
        OpenSubmenu(target);
        return true;
    }
    return false;
}

void Tick() {
    HandleNavigationInput();
    if (g_state.current_menu != SubmenuId::Closed) {
        Features::RenderMenu();
    }
}

} // namespace MenuUI
