#include "menu/features.hpp"

#include <cstdio>

#include "menu/menu_ui.hpp"
#include "natives/invoker.hpp"
#include "natives/natives.hpp"

extern void RequestMenuUnhook();

namespace Features {

namespace {

Settings g_settings{};
Natives::Vehicle g_last_spawned_veh = 0;
Natives::Hash    g_pending_veh_model = 0;
int              g_pending_veh_ticks = 0;
int g_frozen_hour = 12;
int g_rainbow_tick = 0;

struct VehicleEntry {
    const char* display;
    const char* model;
};

struct VehicleCategory {
    const char* name;
    const VehicleEntry* items;
    int count;
};

constexpr VehicleEntry kSuperCars[] = {
    { "Adder",       "adder" },
    { "Zentorno",    "zentorno" },
    { "T20",         "t20" },
    { "Osiris",      "osiris" },
    { "X80 Proto",   "prototipo" },
    { "Vagner",      "vagner" },
    { "Deveste Eight","deveste" },
    { "Krieger",     "krieger" },
};

constexpr VehicleEntry kSportsCars[] = {
    { "Elegy RH8",   "elegy2" },
    { "Kuruma (Armored)", "kuruma2" },
    { "Jester",      "jester" },
    { "Massacro",    "massacro" },
    { "Pariah",      "pariah" },
    { "Itali GTO",   "italigto" },
};

constexpr VehicleEntry kMotorcycles[] = {
    { "Bati 801",    "bati" },
    { "Hakuchou",    "hakuchou" },
    { "Akuma",       "akuma" },
    { "Sanchez",     "sanchez" },
    { "Shotaro",     "shotaro" },
    { "Oppressor",   "oppressor" },
};

constexpr VehicleEntry kAircraft[] = {
    { "Hydra",       "hydra" },
    { "P-996 Lazer", "lazer" },
    { "Buzzard",     "buzzard" },
    { "Savage",      "savage" },
    { "Besra",       "besra" },
    { "Luxor Deluxe","luxor2" },
};

constexpr VehicleEntry kEmergency[] = {
    { "Police Cruiser", "police3" },
    { "FIB Buffalo",    "fbi" },
    { "FIB Granger",    "fbi2" },
    { "Riot Van",       "riot" },
    { "Fire Truck",     "firetruk" },
    { "Ambulance",      "ambulance" },
};

constexpr VehicleEntry kMilitary[] = {
    { "Rhino Tank",  "rhino" },
    { "Insurgent",   "insurgent" },
    { "Insurgent Pickup", "insurgent2" },
    { "Valkyrie",    "valkyrie" },
    { "Barracks",    "barracks" },
};

constexpr VehicleEntry kOffRoad[] = {
    { "Sandking XL", "sandking" },
    { "Liberator",   "monster" },
    { "Trophy Truck","trophytruck" },
    { "Brawler",     "brawler" },
    { "Dubsta 6x6",  "dubsta3" },
};

constexpr VehicleCategory kVehicleCategories[] = {
    { "Supercars",          kSuperCars,   static_cast<int>(sizeof(kSuperCars) / sizeof(kSuperCars[0])) },
    { "Sports",             kSportsCars,  static_cast<int>(sizeof(kSportsCars) / sizeof(kSportsCars[0])) },
    { "Motorcycles",        kMotorcycles, static_cast<int>(sizeof(kMotorcycles) / sizeof(kMotorcycles[0])) },
    { "Planes & Helis",     kAircraft,    static_cast<int>(sizeof(kAircraft) / sizeof(kAircraft[0])) },
    { "Emergency",          kEmergency,   static_cast<int>(sizeof(kEmergency) / sizeof(kEmergency[0])) },
    { "Military",           kMilitary,    static_cast<int>(sizeof(kMilitary) / sizeof(kMilitary[0])) },
    { "Off-Road",           kOffRoad,     static_cast<int>(sizeof(kOffRoad) / sizeof(kOffRoad[0])) },
};

struct TeleportSpot {
    const char* name;
    float x, y, z;
};

constexpr TeleportSpot kTeleportSpots[] = {
    { "Maze Bank Tower Roof", -75.01f,  -818.21f, 326.17f },
    { "Mount Chiliad Summit", 501.77f,  5604.85f, 797.91f },
    { "LSIA Runway",         -1336.00f,-3044.00f,  13.94f },
    { "Fort Zancudo",        -2047.40f, 3132.10f,  32.81f },
    { "Michael's House",      -813.60f,  179.47f,  72.15f },
    { "Franklin's House",        7.12f,  536.61f, 176.03f },
    { "Trevor's Trailer",     1972.61f, 3817.04f,  33.43f },
    { "Del Perro Pier",      -1850.12f,-1231.75f,  13.02f },
};

constexpr const char* kAllWeaponNames[] = {
    "WEAPON_UNARMED", "WEAPON_KNIFE", "WEAPON_NIGHTSTICK", "WEAPON_BAT", "WEAPON_CROWBAR",
    "WEAPON_PISTOL", "WEAPON_COMBATPISTOL", "WEAPON_APPISTOL", "WEAPON_PISTOL50", "WEAPON_HEAVYPISTOL",
    "WEAPON_MICROSMG", "WEAPON_SMG", "WEAPON_ASSAULTSMG", "WEAPON_COMBATPDW",
    "WEAPON_ASSAULTRIFLE", "WEAPON_CARBINERIFLE", "WEAPON_ADVANCEDRIFLE", "WEAPON_SPECIALCARBINE",
    "WEAPON_MG", "WEAPON_COMBATMG",
    "WEAPON_PUMPSHOTGUN", "WEAPON_ASSAULTSHOTGUN", "WEAPON_HEAVYSHOTGUN",
    "WEAPON_SNIPERRIFLE", "WEAPON_HEAVYSNIPER", "WEAPON_MARKSMANRIFLE",
    "WEAPON_RPG", "WEAPON_GRENADELAUNCHER", "WEAPON_MINIGUN", "WEAPON_HOMINGLAUNCHER", "WEAPON_RAILGUN",
    "WEAPON_GRENADE", "WEAPON_STICKYBOMB", "WEAPON_MOLOTOV", "GADGET_PARACHUTE"
};

void GiveAllWeapons(Natives::Ped ped) {
    for (const char* name : kAllWeaponNames) {
        WEAPON::GIVE_DELAYED_WEAPON_TO_PED(ped, Natives::Joaat(name), 9999, false);
    }
    MenuUI::Toast("~g~All weapons added.");
}

void MaxUpgradeVehicle(Natives::Vehicle veh) {
    VEHICLE::SET_VEHICLE_MOD_KIT(veh, 0);
    // Performance mod slots: 11 Engine, 12 Brakes, 13 Transmission, 15 Suspension, 16 Armor, 18 Turbo
    const int slots[] = { 11, 12, 13, 15, 16 };
    for (int slot : slots) {
        const int count = VEHICLE::GET_NUM_VEHICLE_MODS(veh, slot);
        if (count > 0) {
            VEHICLE::SET_VEHICLE_MOD(veh, slot, count - 1, false);
        }
    }
    VEHICLE::TOGGLE_VEHICLE_MOD(veh, 18, true);
    VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(veh, false);
}

void QueueVehicleSpawn(const char* model_name) {
    const Natives::Hash model = Natives::Joaat(model_name);
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(model) || !STREAMING::IS_MODEL_A_VEHICLE(model)) {
        MenuUI::Toast("~r~Invalid vehicle model.");
        return;
    }
    STREAMING::REQUEST_MODEL(model);
    g_pending_veh_model = model;
    g_pending_veh_ticks = 0;
}

void ProcessPendingVehicleSpawn() {
    if (!g_pending_veh_model) return;

    if (!STREAMING::HAS_MODEL_LOADED(g_pending_veh_model)) {
        STREAMING::REQUEST_MODEL(g_pending_veh_model);
        if (++g_pending_veh_ticks > 180) {
            g_pending_veh_model = 0;
            MenuUI::Toast("~r~Vehicle model timed out.");
        }
        return;
    }

    const Natives::Hash model = g_pending_veh_model;
    g_pending_veh_model = 0;

    if (g_settings.delete_prev_veh && ENTITY::DOES_ENTITY_EXIST(g_last_spawned_veh)) {
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(g_last_spawned_veh, true, true);
        VEHICLE::DELETE_VEHICLE(&g_last_spawned_veh);
        g_last_spawned_veh = 0;
    }

    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
    const Natives::Vector3 pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 5.0f, 0.5f);
    const float heading = ENTITY::GET_ENTITY_HEADING(ped);

    Natives::Vehicle veh = VEHICLE::CREATE_VEHICLE(model, pos.x, pos.y, pos.z, heading, true, false);
    if (ENTITY::DOES_ENTITY_EXIST(veh)) {
        g_last_spawned_veh = veh;
        if (g_settings.spawn_maxed) {
            MaxUpgradeVehicle(veh);
        }
        if (g_settings.spawn_inside) {
            PED::SET_PED_INTO_VEHICLE(ped, veh, -1);
        }
        VEHICLE::SET_VEHICLE_ENGINE_ON(veh, true, true, false);
        MenuUI::Toast("~g~Vehicle spawned.");
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);
}

void TeleportEntity(Natives::Entity ent, float x, float y, float z) {
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ent, x, y, z, false, false, false);
}

void TeleportToWaypoint() {
    const Natives::Blip blip = HUD::GET_FIRST_BLIP_INFO_ID(8); // 8 = Waypoint
    if (!HUD::DOES_BLIP_EXIST(blip)) {
        MenuUI::Toast("~y~Set a waypoint on the map first.");
        return;
    }

    const Natives::Vector3 wp = HUD::GET_BLIP_INFO_ID_COORD(blip);
    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
    Natives::Entity target = PED::IS_PED_IN_ANY_VEHICLE(ped, false) ? PED::GET_VEHICLE_PED_IS_IN(ped, false) : ped;

    float ground_z = wp.z;
    bool found = false;
    for (float test_z = 1000.0f; test_z >= 0.0f; test_z -= 50.0f) {
        TeleportEntity(target, wp.x, wp.y, test_z);
        if (MISC::GET_GROUND_Z_FOR_3D_COORD(wp.x, wp.y, test_z, &ground_z, false)) {
            found = true;
            break;
        }
    }
    TeleportEntity(target, wp.x, wp.y, found ? (ground_z + 1.5f) : 150.0f);
    MenuUI::Toast("~g~Teleported to waypoint.");
}

void AddStoryModeCash(int amount) {
    const char* cash_stats[] = { "SP0_TOTAL_CASH", "SP1_TOTAL_CASH", "SP2_TOTAL_CASH" };
    for (const char* stat : cash_stats) {
        const Natives::Hash h = Natives::Joaat(stat);
        int cur = 0;
        if (STATS::STAT_GET_INT(h, &cur, -1)) {
            STATS::STAT_SET_INT(h, cur + amount, true);
        }
    }
    MenuUI::Toast("~g~Added Story Mode cash.");
}

void ApplyPerFramePlayerMods(Natives::Player player, Natives::Ped ped) {
    if (g_settings.god_mode) {
        PLAYER::SET_PLAYER_INVINCIBLE(player, true);
        ENTITY::SET_ENTITY_INVINCIBLE(ped, true);
    }

    if (g_settings.never_wanted) {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(player);
        PLAYER::SET_MAX_WANTED_LEVEL(0);
    }

    if (g_settings.super_jump)      MISC::SET_SUPER_JUMP_THIS_FRAME(player);
    if (g_settings.explosive_melee) MISC::SET_EXPLOSIVE_MELEE_THIS_FRAME(player);
    if (g_settings.inf_stamina)     PLAYER::RESET_PLAYER_STAMINA(player);

    if (g_settings.fast_run)   PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, 1.49f);
    if (g_settings.fast_swim)  PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, 1.49f);
    if (g_settings.invisible)  ENTITY::SET_ENTITY_VISIBLE(ped, false, false);
    if (g_settings.no_ragdoll) PED::SET_PED_CAN_RAGDOLL(ped, false);
}

void ApplyPerFrameWeaponMods(Natives::Player player, Natives::Ped ped) {
    const Natives::Hash cur_wep = WEAPON::GET_SELECTED_PED_WEAPON(ped);
    if (g_settings.inf_ammo)  WEAPON::SET_PED_INFINITE_AMMO(ped, true, cur_wep);
    if (g_settings.no_reload) WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, true);

    if (g_settings.explosive_ammo) MISC::SET_EXPLOSIVE_AMMO_THIS_FRAME(player);
    if (g_settings.fire_ammo)      MISC::SET_FIRE_AMMO_THIS_FRAME(player);

    if (g_settings.one_hit_kill) {
        PLAYER::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(player, 999.0f);
        PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(player, 999.0f);
    }

    if (g_settings.rapid_fire && PAD::IS_CONTROL_PRESSED(0, 24 /* RT/R2 */)) {
        Natives::Vector3 start = PED::GET_PED_BONE_COORDS(ped, 0xDEAD /* SKEL_R_Hand */, 0.0f, 0.0f, 0.0f);
        Natives::Vector3 dir   = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 150.0f, 0.0f);
        MISC::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(start.x, start.y, start.z, dir.x, dir.y, dir.z, 250, true, cur_wep, ped, true, false, 1500.0f);
    }

    if (PED::IS_PED_SHOOTING(ped)) {
        if (g_settings.teleport_gun) {
            Natives::Vector3Out impact{};
            if (PED::GET_PED_LAST_WEAPON_IMPACT_COORD(ped, &impact)) {
                TeleportEntity(ped, impact.x, impact.y, impact.z + 1.0f);
            }
        }
        if (g_settings.delete_gun) {
            Natives::Entity aimed = 0;
            if (PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(player, &aimed) && ENTITY::DOES_ENTITY_EXIST(aimed)) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(aimed, true, true);
                ENTITY::DELETE_ENTITY(&aimed);
            }
        }
        if (g_settings.vehicle_gun) {
            const Natives::Hash model = Natives::Joaat("adder");
            STREAMING::REQUEST_MODEL(model);
            if (STREAMING::HAS_MODEL_LOADED(model)) {
                const Natives::Vector3 pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 4.0f, 0.8f);
                Natives::Vehicle v = VEHICLE::CREATE_VEHICLE(model, pos.x, pos.y, pos.z, ENTITY::GET_ENTITY_HEADING(ped), true, false);
                if (ENTITY::DOES_ENTITY_EXIST(v)) {
                    VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, 70.0f);
                }
            }
        }
    }
}

void ApplyPerFrameVehicleMods(Natives::Ped ped) {
    PED::SET_PED_CONFIG_FLAG(ped, 32 /* PED_FLAG_CAN_FLY_THRU_WINDSCREEN */, !g_settings.seatbelt);

    if (!PED::IS_PED_IN_ANY_VEHICLE(ped, false)) return;
    const Natives::Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, false);
    if (!ENTITY::DOES_ENTITY_EXIST(veh)) return;

    ENTITY::SET_ENTITY_INVINCIBLE(veh, g_settings.veh_god_mode);
    VEHICLE::SET_VEHICLE_GRAVITY(veh, !g_settings.no_veh_gravity);

    if (g_settings.horn_boost && PAD::IS_CONTROL_PRESSED(0, 86 /* L3 Horn */)) {
        VEHICLE::SET_VEHICLE_FORWARD_SPEED(veh, 65.0f);
    }

    if (g_settings.rainbow_paint) {
        g_rainbow_tick = (g_rainbow_tick + 3) % 765;
        auto wave = [](int phase) -> int {
            const int x = phase % 765;
            if (x < 255) return x;
            if (x < 510) return 510 - x;
            return 0;
        };
        const int r = wave(g_rainbow_tick);
        const int g = wave(g_rainbow_tick + 255);
        const int b = wave(g_rainbow_tick + 510);
        VEHICLE::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(veh, r, g, b);
        VEHICLE::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(veh, r, g, b);
    }

    if (g_settings.speedometer) {
        const float kph = ENTITY::GET_ENTITY_SPEED(veh) * 3.6f;
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.0f KM/H", kph);
        MenuUI::DrawText(buf, 0.90f, 0.88f, 0.55f, {255, 220, 80, 255}, 4, false, false);
    }
}

void RenderSelfMenu() {
    MenuUI::BeginFrame("GOLDHEN MENU", "SELF / PLAYER");
    const Natives::Player player = PLAYER::PLAYER_ID();
    const Natives::Ped ped       = PLAYER::PLAYER_PED_ID();

    if (MenuUI::Toggle("God Mode", g_settings.god_mode, "Invulnerable to bullets, falls, and explosions.")) {
        if (!g_settings.god_mode) {
            PLAYER::SET_PLAYER_INVINCIBLE(player, false);
            ENTITY::SET_ENTITY_INVINCIBLE(ped, false);
        }
    }
    if (MenuUI::Toggle("Never Wanted", g_settings.never_wanted, "Clear and lock wanted level at zero.")) {
        if (!g_settings.never_wanted) PLAYER::SET_MAX_WANTED_LEVEL(5);
    }
    if (MenuUI::Option("Clear Wanted Level")) { PLAYER::CLEAR_PLAYER_WANTED_LEVEL(player); }
    if (MenuUI::Option("Set 5-Star Wanted")) {
        PLAYER::SET_PLAYER_WANTED_LEVEL(player, 5, false);
        PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, false);
    }
    MenuUI::Toggle("Super Jump", g_settings.super_jump);
    if (MenuUI::Toggle("Fast Run", g_settings.fast_run)) {
        if (!g_settings.fast_run) PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, 1.0f);
    }
    if (MenuUI::Toggle("Fast Swim", g_settings.fast_swim)) {
        if (!g_settings.fast_swim) PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, 1.0f);
    }
    MenuUI::Toggle("Infinite Stamina", g_settings.inf_stamina);
    MenuUI::Toggle("Explosive Melee", g_settings.explosive_melee);
    if (MenuUI::Toggle("Invisibility", g_settings.invisible)) {
        if (!g_settings.invisible) ENTITY::SET_ENTITY_VISIBLE(ped, true, false);
    }
    if (MenuUI::Toggle("Disable Ragdoll", g_settings.no_ragdoll)) {
        if (!g_settings.no_ragdoll) PED::SET_PED_CAN_RAGDOLL(ped, true);
    }
    if (MenuUI::Option("Heal & Max Armor")) {
        ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_MAX_HEALTH(ped));
        PED::SET_PED_ARMOUR(ped, 100);
        MenuUI::Toast("~g~Health & Armor restored.");
    }
    if (MenuUI::Option("Clean Player")) {
        PED::CLEAR_PED_BLOOD_DAMAGE(ped);
        PED::RESET_PED_VISIBLE_DAMAGE(ped);
    }
    if (MenuUI::Option("Add $1,000,000 (Story Mode)")) {
        AddStoryModeCash(1000000);
    }
    MenuUI::EndFrame(nullptr);
}

void RenderWeaponsMenu() {
    MenuUI::BeginFrame("GOLDHEN MENU", "WEAPONS");
    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();

    if (MenuUI::Option("Give All Weapons", "Grants all Story Mode weapons with full ammo.")) {
        GiveAllWeapons(ped);
    }
    if (MenuUI::Toggle("Infinite Ammo", g_settings.inf_ammo)) {
        if (!g_settings.inf_ammo) WEAPON::SET_PED_INFINITE_AMMO(ped, false, WEAPON::GET_SELECTED_PED_WEAPON(ped));
    }
    if (MenuUI::Toggle("No Reload", g_settings.no_reload)) {
        if (!g_settings.no_reload) WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, false);
    }
    MenuUI::Toggle("Explosive Ammo", g_settings.explosive_ammo);
    MenuUI::Toggle("Fire Ammo", g_settings.fire_ammo);
    if (MenuUI::Toggle("One-Hit Kill", g_settings.one_hit_kill)) {
        if (!g_settings.one_hit_kill) {
            const Natives::Player p = PLAYER::PLAYER_ID();
            PLAYER::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(p, 1.0f);
            PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(p, 1.0f);
        }
    }
    MenuUI::Toggle("Rapid Fire", g_settings.rapid_fire, "Hold R2 to fire continuously.");
    MenuUI::Toggle("Teleport Gun", g_settings.teleport_gun, "Shoot anywhere to teleport to impact.");
    MenuUI::Toggle("Delete Gun", g_settings.delete_gun, "Shoot an entity to delete it.");
    MenuUI::Toggle("Vehicle Gun", g_settings.vehicle_gun, "Launches an Adder forward when shooting.");
    MenuUI::EndFrame(nullptr);
}

void RenderVehiclesMenu() {
    MenuUI::BeginFrame("GOLDHEN MENU", "VEHICLES");
    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();

    MenuUI::SubmenuLink("Vehicle Spawner", MenuUI::SubmenuId::VehicleSpawner, "Browse and spawn vehicles by class.");
    MenuUI::Toggle("Vehicle God Mode", g_settings.veh_god_mode);
    if (MenuUI::Option("Repair & Wash Vehicle")) {
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            const Natives::Vehicle v = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            VEHICLE::SET_VEHICLE_FIXED(v);
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
        }
    }
    if (MenuUI::Option("Max Upgrade Current Vehicle")) {
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            MaxUpgradeVehicle(PED::GET_VEHICLE_PED_IS_IN(ped, false));
            MenuUI::Toast("~g~Vehicle maxed.");
        }
    }
    MenuUI::Toggle("Horn Boost (L3)", g_settings.horn_boost, "Press L3 while driving for instant speed.");
    MenuUI::Toggle("Rainbow Paint", g_settings.rainbow_paint);
    MenuUI::Toggle("Seatbelt", g_settings.seatbelt, "Prevents flying through windshield.");
    MenuUI::Toggle("No Vehicle Gravity", g_settings.no_veh_gravity);
    MenuUI::Toggle("Speedometer HUD", g_settings.speedometer);
    MenuUI::EndFrame(nullptr);
}

void RenderVehicleSpawner() {
    MenuUI::BeginFrame("GOLDHEN MENU", "VEHICLE SPAWNER");
    MenuUI::Toggle("Spawn Inside Vehicle", g_settings.spawn_inside);
    MenuUI::Toggle("Spawn Max Upgraded", g_settings.spawn_maxed);
    MenuUI::Toggle("Delete Previous Spawned", g_settings.delete_prev_veh);

    const int cat_count = static_cast<int>(sizeof(kVehicleCategories) / sizeof(kVehicleCategories[0]));
    for (int i = 0; i < cat_count; ++i) {
        if (MenuUI::SubmenuLink(kVehicleCategories[i].name, MenuUI::SubmenuId::VehicleSpawnList)) {
            MenuUI::GetState().vehicle_cat = i;
        }
    }
    MenuUI::EndFrame(nullptr);
}

void RenderVehicleSpawnList() {
    const int cat_count = static_cast<int>(sizeof(kVehicleCategories) / sizeof(kVehicleCategories[0]));
    int cat = MenuUI::GetState().vehicle_cat;
    if (cat < 0 || cat >= cat_count) cat = 0;

    MenuUI::BeginFrame("GOLDHEN MENU", kVehicleCategories[cat].name);
    for (int i = 0; i < kVehicleCategories[cat].count; ++i) {
        const auto& entry = kVehicleCategories[cat].items[i];
        if (MenuUI::Option(entry.display, "Press X to spawn.")) {
            QueueVehicleSpawn(entry.model);
        }
    }
    MenuUI::EndFrame(nullptr);
}

void RenderTeleportMenu() {
    MenuUI::BeginFrame("GOLDHEN MENU", "TELEPORT");
    if (MenuUI::Option("Teleport to Waypoint", "Warps to your active map marker.")) {
        TeleportToWaypoint();
    }
    if (MenuUI::Option("Step Forward (+5m)")) {
        const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
        Natives::Entity target = PED::IS_PED_IN_ANY_VEHICLE(ped, false) ? PED::GET_VEHICLE_PED_IS_IN(ped, false) : ped;
        const Natives::Vector3 pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(target, 0.0f, 5.0f, 0.0f);
        TeleportEntity(target, pos.x, pos.y, pos.z);
    }

    for (const auto& spot : kTeleportSpots) {
        if (MenuUI::Option(spot.name)) {
            const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
            Natives::Entity target = PED::IS_PED_IN_ANY_VEHICLE(ped, false) ? PED::GET_VEHICLE_PED_IS_IN(ped, false) : ped;
            TeleportEntity(target, spot.x, spot.y, spot.z);
        }
    }
    MenuUI::EndFrame(nullptr);
}

void RenderWorldMenu() {
    MenuUI::BeginFrame("GOLDHEN MENU", "WORLD & TIME");

    if (MenuUI::Option("Advance +1 Hour")) {
        CLOCK::SET_CLOCK_TIME((CLOCK::GET_CLOCK_HOURS() + 1) % 24, 0, 0);
    }
    if (MenuUI::Option("Set Dawn (06:00)"))     { g_frozen_hour = 6;  CLOCK::SET_CLOCK_TIME(6, 0, 0); }
    if (MenuUI::Option("Set Noon (12:00)"))     { g_frozen_hour = 12; CLOCK::SET_CLOCK_TIME(12, 0, 0); }
    if (MenuUI::Option("Set Sunset (19:00)"))   { g_frozen_hour = 19; CLOCK::SET_CLOCK_TIME(19, 0, 0); }
    if (MenuUI::Option("Set Midnight (00:00)")) { g_frozen_hour = 0;  CLOCK::SET_CLOCK_TIME(0, 0, 0); }
    if (MenuUI::Toggle("Freeze Time", g_settings.freeze_time)) {
        if (g_settings.freeze_time) g_frozen_hour = CLOCK::GET_CLOCK_HOURS();
        CLOCK::PAUSE_CLOCK(g_settings.freeze_time);
    }

    static constexpr const char* kWeathers[] = { "EXTRASUNNY", "CLEAR", "CLOUDS", "FOGGY", "THUNDER", "XMAS" };
    static int weather_idx = 0;
    if (MenuUI::ListOption("Weather", kWeathers, 6, weather_idx, "Changes current weather immediately.")) {
        MISC::SET_WEATHER_TYPE_NOW_PERSIST(kWeathers[weather_idx]);
    }

    if (MenuUI::Toggle("World Blackout", g_settings.blackout)) {
        GRAPHICS::SET_ARTIFICIAL_LIGHTS_STATE(g_settings.blackout);
    }

    static constexpr const char* kGravities[] = { "Normal", "Low", "Moon", "Zero" };
    if (MenuUI::ListOption("Gravity Level", kGravities, 4, g_settings.gravity_index)) {
        MISC::SET_GRAVITY_LEVEL(g_settings.gravity_index);
    }

    static constexpr const char* kScales[] = { "1.0x (Normal)", "0.5x (Slow)", "0.25x (Bullet Time)" };
    static constexpr float kScaleVals[]    = { 1.0f, 0.5f, 0.25f };
    if (MenuUI::ListOption("Time Scale", kScales, 3, g_settings.timescale_index)) {
        MISC::SET_TIME_SCALE(kScaleVals[g_settings.timescale_index]);
    }

    MenuUI::EndFrame(nullptr);
}

void RenderSettingsMenu() {
    MenuUI::BeginFrame("GOLDHEN MENU", "SETTINGS");
    auto& st = MenuUI::GetState();

    static constexpr const char* kThemeNames[] = { "GoldHEN Gold", "Neon Cyan", "Crimson Red", "Emerald Green" };
    MenuUI::ListOption("Menu Theme", kThemeNames, 4, st.theme_index);

    static constexpr const char* kKeybinds[] = { "L1 + Right", "Right + Square", "R1 + Square" };
    MenuUI::ListOption("Open Keybind", kKeybinds, 3, st.keybind_index);

    if (MenuUI::Option("Reset All Mods")) {
        ResetAll();
        MenuUI::Toast("~y~All active mods reset.");
    }
    if (MenuUI::Option("Unload / Disable Menu", "Safely restores original game hook.")) {
        ResetAll();
        st.current_menu = MenuUI::SubmenuId::Closed;
        RequestMenuUnhook();
    }
    MenuUI::EndFrame(nullptr);
}

} // namespace

Settings& GetSettings() { return g_settings; }

void Tick() {
    const Natives::Player player = PLAYER::PLAYER_ID();
    const Natives::Ped ped       = PLAYER::PLAYER_PED_ID();
    if (!ENTITY::DOES_ENTITY_EXIST(ped)) return;

    ProcessPendingVehicleSpawn();
    ApplyPerFramePlayerMods(player, ped);
    ApplyPerFrameWeaponMods(player, ped);
    ApplyPerFrameVehicleMods(ped);

    if (g_settings.freeze_time) {
        CLOCK::SET_CLOCK_TIME(g_frozen_hour, 0, 0);
    }
}

void RenderMenu() {
    switch (MenuUI::GetState().current_menu) {
        case MenuUI::SubmenuId::Main:
            MenuUI::BeginFrame("GOLDHEN MENU", "MAIN MENU");
            MenuUI::SubmenuLink("Self / Player",   MenuUI::SubmenuId::Self,     "God mode, wanted level, speed, cash.");
            MenuUI::SubmenuLink("Weapons",         MenuUI::SubmenuId::Weapons,  "All weapons, infinite ammo, fun guns.");
            MenuUI::SubmenuLink("Vehicles",        MenuUI::SubmenuId::Vehicles, "Spawner, upgrades, boost, rainbow.");
            MenuUI::SubmenuLink("Teleport",        MenuUI::SubmenuId::Teleport, "Waypoint and preset locations.");
            MenuUI::SubmenuLink("World & Time",    MenuUI::SubmenuId::World,    "Weather, time, gravity, blackout.");
            MenuUI::SubmenuLink("Settings",        MenuUI::SubmenuId::Settings, "Themes, keybinds, safe unload.");
            MenuUI::EndFrame(nullptr);
            break;
        case MenuUI::SubmenuId::Self:             RenderSelfMenu(); break;
        case MenuUI::SubmenuId::Weapons:          RenderWeaponsMenu(); break;
        case MenuUI::SubmenuId::Vehicles:         RenderVehiclesMenu(); break;
        case MenuUI::SubmenuId::VehicleSpawner:   RenderVehicleSpawner(); break;
        case MenuUI::SubmenuId::VehicleSpawnList: RenderVehicleSpawnList(); break;
        case MenuUI::SubmenuId::Teleport:         RenderTeleportMenu(); break;
        case MenuUI::SubmenuId::World:            RenderWorldMenu(); break;
        case MenuUI::SubmenuId::Settings:         RenderSettingsMenu(); break;
        default: break;
    }
}

void ResetAll() {
    const Natives::Player player = PLAYER::PLAYER_ID();
    const Natives::Ped ped       = PLAYER::PLAYER_PED_ID();

    g_settings = Settings{};
    g_pending_veh_model = 0;
    if (ENTITY::DOES_ENTITY_EXIST(ped)) {
        PLAYER::SET_PLAYER_INVINCIBLE(player, false);
        ENTITY::SET_ENTITY_INVINCIBLE(ped, false);
        PLAYER::SET_MAX_WANTED_LEVEL(5);
        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, 1.0f);
        PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, 1.0f);
        ENTITY::SET_ENTITY_VISIBLE(ped, true, false);
        PED::SET_PED_CAN_RAGDOLL(ped, true);
        WEAPON::SET_PED_INFINITE_AMMO(ped, false, WEAPON::GET_SELECTED_PED_WEAPON(ped));
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, false);
        PLAYER::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(player, 1.0f);
        PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(player, 1.0f);
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            const Natives::Vehicle v = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            ENTITY::SET_ENTITY_INVINCIBLE(v, false);
            VEHICLE::SET_VEHICLE_GRAVITY(v, true);
        }
    }
    CLOCK::PAUSE_CLOCK(false);
    GRAPHICS::SET_ARTIFICIAL_LIGHTS_STATE(false);
    MISC::SET_GRAVITY_LEVEL(0);
    MISC::SET_TIME_SCALE(1.0f);
}

} // namespace Features
