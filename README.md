# GTA V Offline Mod Menu — PS4 GoldHEN Plugin (`.prx`)

A C++17 **GoldHEN `.prx` mod menu** for **Grand Theft Auto V** (offline Story Mode) on **PS4 (`CUSA00411` EU)**, built with OpenOrbis PS4 Toolchain + GoldHEN Plugins SDK.

> **Download:** Get the latest compiled **`gtav_menu.prx`** from [**GitHub Releases**](https://github.com/aleksa2137/GTA5-PS4-ModMenu/releases/latest) *(or browse all builds on [**Releases**](https://github.com/aleksa2137/GTA5-PS4-ModMenu/releases))*.

---

## Compatible Game Versions

| Title ID | Region | Game Version | Status | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `CUSA00411` | EU | **`01.55`** | **Supported & Verified** | `NativeRegistrationTable` (`0x03244A28` + AOB pattern), GoldHEN `Detour` on `IS_PLAYER_ONLINE` (`0x0098F490`), and all menu natives verified against `CUSA00411` `01.55` `eboot.bin` |
| `CUSA00411` / `CUSA00419` | EU / US | `01.48` / `01.46` | Template Profiles | Set your patch's `NativeRegistrationTable` offset/AOB in [`src/config.hpp`](src/config.hpp) and rebuild with `GTAV_PATCH_148` or `GTAV_PATCH_146` |

> Designed for **offline Story Mode** on jailbroken PS4 consoles running **GoldHEN** (targeting PS4 firmware **`13.02`** with GoldHEN Plugin Loader).

---

## Features

- **Self / Player:** God Mode, Never Wanted, Clear / 5-Star Wanted, Super Jump, Fast Run, Fast Swim, Infinite Stamina, Explosive Melee, Invisibility, Disable Ragdoll, Heal & Max Armor, Clean Ped, Add +$1,000,000 Story Mode Cash.
- **Weapons:** Give All Weapons, Infinite Ammo, No Reload, Explosive Ammo, Fire Ammo, One-Hit Kill, Rapid Fire, Teleport Gun, Delete Gun, Vehicle Gun.
- **Vehicles:** Categorized Vehicle Spawner (Supercars, Sports, Motorcycles, Planes & Helis, Emergency, Military, Off-Road) with Spawn-Inside / Max-Upgrades / Delete-Previous toggles; Vehicle God Mode, Repair & Wash, Max Upgrade Current Vehicle, Horn Boost (`L3`), Rainbow Paint, Seatbelt, No Vehicle Gravity, Speedometer HUD.
- **Teleport:** Teleport to Map Waypoint (with ground-Z probing), Step Forward (`+5m`), Preset Landmarks (Maze Bank Roof, Mount Chiliad, LSIA, Fort Zancudo, Story Protagonist Houses, Del Perro Pier).
- **World & Time:** Dawn / Noon / Sunset / Midnight presets, Advance +1 Hour, Freeze Time, Weather Selector (`EXTRASUNNY`, `CLEAR`, `CLOUDS`, `FOGGY`, `THUNDER`, `XMAS`), World Blackout, Gravity Levels (`Normal`, `Low`, `Moon`, `Zero`), Time Scale (`1.0x`, `0.5x`, `0.25x`).
- **Settings:** 4 Menu Themes (`GoldHEN Gold`, `Neon Cyan`, `Crimson Red`, `Emerald Green`), Open Keybind Selector (`L1 + Right`, `Right + Square`, `R1 + Square`), Reset All Mods, Safe Unhook/Unload.

---

## Installing from Releases (PS4 GoldHEN)

1. Download **`gtav_menu.prx`** (and `plugins.ini.example` if you don't have a `plugins.ini` yet) from [**Releases**](https://github.com/aleksa2137/GTA5-PS4-ModMenu/releases/latest).
2. On your PS4, open **GoldHEN Settings** and enable **Plugin Loader**.
3. Copy `gtav_menu.prx` via FTP or USB (PS4-Xplorer) to:
   ```text
   /data/GoldHEN/plugins/gtav_menu.prx
   ```
4. Edit `/data/GoldHEN/plugins.ini` (or rename `plugins.ini.example` to `plugins.ini`):
   ```ini
   [CUSA00411]
   /data/GoldHEN/plugins/gtav_menu.prx
   ```
   *(Or use a PS4 homebrew app like **Plugins Manager** to toggle `gtav_menu.prx` for `CUSA00411` without editing files manually.)*
5. Launch GTA V (`CUSA00411` `01.55`) into Story Mode. Once loaded, you'll see a PS4 notification: `GTAV_GoldHEN_Menu v1.0.0 loaded (CUSA00411 v1.55)! Press L1 + Right to open.`

---

## Controls

| Action | Controller Input |
| :--- | :--- |
| Open / Close Menu | **`L1 + D-Pad Right`** *(changeable in Settings to `Right + Square` or `R1 + Square`)* |
| Navigate | `D-Pad Up / Down` |
| Adjust Value / List | `D-Pad Left / Right` |
| Select / Toggle | `Cross (X)` |
| Back / Close | `Circle (O)` |

---

## Building From Source

### Option A: GitHub Actions (No Local Toolchain Needed)
Push changes to `main` (or push a `v*` tag to auto-publish a Release) and run **Build PS4 GoldHEN PRX**.

### Option B: Local Build (Linux / WSL2)
Requires **OpenOrbis PS4 Toolchain** (`OO_PS4_TOOLCHAIN`), `clang`, `lld`, `llvm`, and **GoldHEN_Plugins_SDK**:

```bash
git clone --depth 1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git external/GoldHEN_Plugins_SDK
export OO_PS4_TOOLCHAIN=/opt/OpenOrbis
make -C external/GoldHEN_Plugins_SDK
make GTAV_PATCH=GTAV_PATCH_155
```

Output binary: `build/gtav_menu.prx`
