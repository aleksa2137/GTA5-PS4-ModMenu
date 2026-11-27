#pragma once

#include <cstdint>

namespace MenuUI {

enum class SubmenuId : int {
    Closed = 0,
    Main,
    Self,
    Weapons,
    Vehicles,
    VehicleSpawner,
    VehicleSpawnList,
    Teleport,
    World,
    Settings
};

struct Color {
    int r, g, b, a;
};

struct Theme {
    const char* name;
    Color accent;
    Color header_text;
    Color background;
    Color highlight;
    Color text;
};

struct State {
    SubmenuId current_menu = SubmenuId::Closed;
    SubmenuId history[8]{};
    int       history_depth = 0;

    int  option_index   = 0;
    int  option_count   = 0;
    int  max_visible    = 12;
    int  theme_index    = 0;
    int  keybind_index  = 0; // 0 = L1 + D-Pad Right, 1 = R1 + Square
    int  vehicle_cat    = 0;

    bool just_pressed_select = false;
    bool just_pressed_left   = false;
    bool just_pressed_right  = false;

    uint32_t last_nav_tick   = 0;
    uint32_t frame_counter   = 0;
};

State& GetState();

// Called every frame from the game tick hook.
void Tick();

// Navigation & rendering primitives used by Features::RenderMenus().
void OpenSubmenu(SubmenuId id);
void GoBack();
void BeginFrame(const char* title, const char* subtitle);
void EndFrame(const char* active_desc);

bool Option(const char* label, const char* desc = nullptr);
bool Toggle(const char* label, bool& value, const char* desc = nullptr);
bool IntSlider(const char* label, int& value, int min_v, int max_v, int step, const char* desc = nullptr);
bool ListOption(const char* label, const char* const* items, int count, int& index, const char* desc = nullptr);
bool SubmenuLink(const char* label, SubmenuId target, const char* desc = nullptr);

// Show a brief GTA feed toast message on screen.
void Toast(const char* msg);

// Helper to draw HUD text anywhere (e.g., speedometer).
void DrawText(const char* text, float x, float y, float scale, Color color, int font = 0, bool center = false, bool right_align = false);

} // namespace MenuUI
