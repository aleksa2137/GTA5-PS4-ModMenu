#pragma once

namespace Features {

struct Settings {
    // Self / Player
    bool god_mode        = false;
    bool never_wanted    = false;
    bool super_jump      = false;
    bool fast_run        = false;
    bool fast_swim       = false;
    bool inf_stamina     = false;
    bool explosive_melee = false;
    bool invisible       = false;
    bool no_ragdoll      = false;

    // Weapons
    bool inf_ammo        = false;
    bool no_reload       = false;
    bool explosive_ammo  = false;
    bool fire_ammo       = false;
    bool one_hit_kill    = false;
    bool rapid_fire      = false;
    bool teleport_gun    = false;
    bool delete_gun      = false;
    bool vehicle_gun     = false;

    // Vehicles
    bool veh_god_mode    = false;
    bool horn_boost      = false;
    bool rainbow_paint   = false;
    bool seatbelt        = false;
    bool no_veh_gravity  = false;
    bool speedometer     = false;
    bool spawn_inside    = true;
    bool spawn_maxed     = true;
    bool delete_prev_veh = false;

    // World
    bool freeze_time     = false;
    bool blackout        = false;
    int  gravity_index   = 0; // 0=Normal, 1=Low, 2=Moon, 3=Zero
    int  timescale_index = 0; // 0=1.0x, 1=0.5x, 2=0.25x
};

Settings& GetSettings();

// Called once per frame regardless of whether the menu UI is visible.
void Tick();

// Draws the currently active submenu and handles option actions.
void RenderMenu();

// Reset active player/world modifications cleanly before unhooking.
void ResetAll();

} // namespace Features
