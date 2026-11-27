# GTA V Offline Mod Menu — PS4 GoldHEN Plugin (`.prx`)

A modular C++17 **GoldHEN `.prx` plugin** for **Grand Theft Auto V** (offline Story Mode) targeting **PS4 (`CUSA00411` EU / `CUSA00419` US)** on **GoldHEN** (including firmware 13.02 with GoldHEN Plugins Loader enabled).

---

## Features Included

- **Self / Player:** God Mode, Never Wanted, Clear / 5-Star Wanted, Super Jump, Fast Run, Fast Swim, Infinite Stamina, Explosive Melee, Invisibility, Disable Ragdoll, Heal & Max Armor, Clean Ped, Add +\$1,000,000 Story Mode Cash.
- **Weapons:** Give All Weapons, Infinite Ammo, No Reload, Explosive Ammo, Fire Ammo, One-Hit Kill, Rapid Fire, Teleport Gun, Delete Gun, Vehicle Gun.
- **Vehicles:** Categorized Vehicle Spawner (Supercars, Sports, Motorcycles, Planes & Helis, Emergency, Military, Off-Road) with Spawn-Inside / Max-Upgrades / Delete-Previous toggles; Vehicle God Mode, Repair & Wash, Max Upgrade Current Vehicle, Horn Boost (`L3`), Rainbow Paint, Seatbelt, No Vehicle Gravity, Speedometer HUD.
- **Teleport:** Teleport to Map Waypoint (with ground-Z probing), Step Forward (`+5m`), Preset Landmarks (Maze Bank Roof, Mount Chiliad, LSIA, Fort Zancudo, Story Protagonist Houses, Del Perro Pier).
- **World & Time:** Dawn / Noon / Sunset / Midnight presets, Advance +1 Hour, Freeze Time, Weather Selector (`EXTRASUNNY`, `CLEAR`, `CLOUDS`, `FOGGY`, `THUNDER`, `XMAS`), World Blackout, Gravity Levels (`Normal`, `Low`, `Moon`, `Zero`), Time Scale (`1.0x`, `0.5x`, `0.25x`).
- **Settings:** 4 Menu Themes (`GoldHEN Gold`, `Neon Cyan`, `Crimson Red`, `Emerald Green`), Open Keybind Selector, Reset All Mods, Safe Unhook/Unload.

---

## Important: Verify Your GTA V Patch Version Before Compiling

GTA V on PS4 changes its `eboot.bin` memory offsets and native function hashes between updates (`1.46`, `1.48`, `1.50+`, etc.).

1. **Check your exact version on PS4:**
   Highlight GTA V on the PS4 home screen -> press **Options** -> **Information** -> check **Version** (e.g., `1.46`, `1.48`, etc.).
2. **Supply the matching `NativeRegistrationTable` & native hashes:**
   - Open [`src/config.hpp`](src/config.hpp) and fill in either `native_table_pattern` (AOB signature) or `native_table_rel_offset` for your exact `CUSA00411` update (`1.46`, `1.48`, or `Custom`).
   - If your patch uses translated native hashes (for `1.46`, see `PliskinDev/ps4-gtav-natives`; for `1.48+`, dump your `eboot.bin` and generate hashes/offsets with `2much4u/PS4-GTA-V-Native-Updater`), update the hashes in [`src/natives/natives.hpp`](src/natives/natives.hpp) or populate `kCrossmap` in [`src/natives/invoker.cpp`](src/natives/invoker.cpp).
   - **Crash Protection:** If `native_table_pattern` / `native_table_rel_offset` is left unset (`0`) or fails to match your `eboot.bin`, the plugin will display a PS4 toast notification and exit cleanly instead of crashing the game.

> **Tip:** If you prefer a precompiled `.prx` right away and your game is on **1.48**, community releases like `illusionyy/PS4-GTAV-Lotus-SPRX-Release` on GitHub target 1.48 directly.

---

## Building `gtav_menu.prx`

### Option A: GitHub Actions (Easiest on Windows — No Local Toolchain Needed)
1. Push this folder to a GitHub repository.
2. Open the **Actions** tab -> run **Build PS4 GoldHEN PRX** (choose `GTAV_PATCH_146`, `GTAV_PATCH_148`, or `GTAV_PATCH_CUSTOM`).
3. Download the compiled `gtav_menu.prx` from the workflow **Artifacts**.

### Option B: Local Build (WSL2 / Linux)
Requires **OpenOrbis PS4 Toolchain** (`OO_PS4_TOOLCHAIN`), `clang`, `lld`, and **GoldHEN_Plugins_SDK**:

```bash
git clone --depth 1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git external/GoldHEN_Plugins_SDK
export OO_PS4_TOOLCHAIN=/opt/OpenOrbis
make -C external/GoldHEN_Plugins_SDK
make GTAV_PATCH=GTAV_PATCH_148
```

Output binary: `build/gtav_menu.prx`

---

## Installing on PS4 (GoldHEN)

1. In GoldHEN Settings on your PS4, enable **Plugin Loader**.
2. Connect via FTP (or copy via USB with a PS4 file manager) and place `gtav_menu.prx` at:
   ```text
   /data/GoldHEN/plugins/gtav_menu.prx
   ```
3. Edit `/data/GoldHEN/plugins.ini` (see [`plugins.ini.example`](plugins.ini.example)):
   ```ini
   [CUSA00411]
   /data/GoldHEN/plugins/gtav_menu.prx
   ```
4. Launch GTA V (`CUSA00411`). After ~8 seconds you will see a PS4 notification.

---

## Controls

| Action | Controller Input |
| :--- | :--- |
| Open / Close Menu | `L1 + D-Pad Right` (or `R1 + Square` in Settings) |
| Navigate | `D-Pad Up / Down` |
| Adjust Value / List | `D-Pad Left / Right` |
| Select / Toggle | `Cross (X)` |
| Back / Close | `Circle (O)` |
