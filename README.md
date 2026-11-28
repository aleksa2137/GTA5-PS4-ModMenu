# GTA V Offline Mod Menu — PS4 GoldHEN Plugin (`.prx`)

A modular C++17 **GoldHEN `.prx` plugin** for **Grand Theft Auto V** (offline Story Mode) targeting **PS4 (`CUSA00411` EU / `CUSA00419` US)** on **GoldHEN** (tested workflow targeting PS4 firmware `13.02` with GoldHEN Plugin Loader).

> **Download:** Get the latest prebuilt `.prx` from [**GitHub Releases**](https://github.com/aleksa2137/GTA5-PS4-ModMenu/releases).

---

## Compatible Game Versions & Current Status

| Title ID | Region | Patch Profile | Build Status | Runtime Menu Status |
| :--- | :--- | :--- | :--- | :--- |
| `CUSA00411` | EU | `01.55` (default) | Compiles (`gtav_menu.prx`) | **Needs `1.55` `NativeRegistrationTable` offset & hashes** |
| `CUSA00411` / `CUSA00419` | EU / US | `01.48` | Compiles (`GTAV_PATCH_148`) | **Needs `1.48` `NativeRegistrationTable` offset & hashes** |
| `CUSA00411` / `CUSA00419` | EU / US | `01.46` | Compiles (`GTAV_PATCH_146`) | **Needs `1.46` `NativeRegistrationTable` offset & hashes** |

> **Important Pre-Release Note:** Rockstar shifts `eboot.bin` memory offsets and rotates native function hashes in every GTA V update. Right now, [`src/config.hpp`](src/config.hpp) leaves `native_table_rel_offset` at `0x00000000` as a safety guard so the plugin will **not** crash your game (`CE-34878-0`). With the current pre-release binary, GoldHEN loads the `.prx` and shows a PS4 notification confirming injection, and waits for you to supply the verified offsets/hashes for your exact patch (e.g., extracted from a decrypted `01.55` `eboot.bin`) before enabling the in-game menu hook.

---

## Features Implemented in Source

- **Self / Player:** God Mode, Never Wanted, Clear / 5-Star Wanted, Super Jump, Fast Run, Fast Swim, Infinite Stamina, Explosive Melee, Invisibility, Disable Ragdoll, Heal & Max Armor, Clean Ped, Add +$1,000,000 Story Mode Cash.
- **Weapons:** Give All Weapons, Infinite Ammo, No Reload, Explosive Ammo, Fire Ammo, One-Hit Kill, Rapid Fire, Teleport Gun, Delete Gun, Vehicle Gun.
- **Vehicles:** Categorized Vehicle Spawner (Supercars, Sports, Motorcycles, Planes & Helis, Emergency, Military, Off-Road) with Spawn-Inside / Max-Upgrades / Delete-Previous toggles; Vehicle God Mode, Repair & Wash, Max Upgrade Current Vehicle, Horn Boost (`L3`), Rainbow Paint, Seatbelt, No Vehicle Gravity, Speedometer HUD.
- **Teleport:** Teleport to Map Waypoint (with ground-Z probing), Step Forward (`+5m`), Preset Landmarks (Maze Bank Roof, Mount Chiliad, LSIA, Fort Zancudo, Story Protagonist Houses, Del Perro Pier).
- **World & Time:** Dawn / Noon / Sunset / Midnight presets, Advance +1 Hour, Freeze Time, Weather Selector (`EXTRASUNNY`, `CLEAR`, `CLOUDS`, `FOGGY`, `THUNDER`, `XMAS`), World Blackout, Gravity Levels (`Normal`, `Low`, `Moon`, `Zero`), Time Scale (`1.0x`, `0.5x`, `0.25x`).
- **Settings:** 4 Menu Themes (`GoldHEN Gold`, `Neon Cyan`, `Crimson Red`, `Emerald Green`), Open Keybind Selector, Reset All Mods, Safe Unhook/Unload.

---

## Installing from Releases (PS4 GoldHEN)

1. Download **`gtav_menu.prx`** (and optionally `plugins.ini.example`) from [**Releases**](https://github.com/aleksa2137/GTA5-PS4-ModMenu/releases).
2. On your PS4, open **GoldHEN Settings** and enable **Plugin Loader**.
3. Copy `gtav_menu.prx` via FTP or USB (PS4-Xplorer) to:
   ```text
   /data/GoldHEN/plugins/gtav_menu.prx
   ```
4. Edit `/data/GoldHEN/plugins.ini` (see [`plugins.ini.example`](plugins.ini.example)):
   ```ini
   [CUSA00411]
   /data/GoldHEN/plugins/gtav_menu.prx
   ```
   *(If you have the US version, use `[CUSA00419]` instead of `[CUSA00411]`.)*
5. Launch GTA V (`CUSA00411`). After ~8 seconds you will see a PS4 notification.

---

## Supplying Verified Offsets for `01.55` (or `01.48` / `01.46`)

1. **Check your exact GTA V version on PS4:**
   Highlight **Grand Theft Auto V** -> press **OPTIONS** -> **Information** -> check **Version** (for example `01.55`).
2. **Dump your decrypted `eboot.bin`:**
   Use **Itemzflow** or `ps4-dumper` on your jailbroken PS4 to dump the decrypted `eboot.bin` for your installed patch.
3. **Update offsets & native hashes:**
   - Put the verified `NativeRegistrationTable` AOB pattern or relative offset into [`src/config.hpp`](src/config.hpp).
   - Update native hashes in [`src/natives/natives.hpp`](src/natives/natives.hpp) or populate `kCrossmap` in [`src/natives/invoker.cpp`](src/natives/invoker.cpp) (using `2much4u/PS4-GTA-V-Native-Updater` for `01.48+` / `01.55`, or `PliskinDev/ps4-gtav-natives` for `01.46`).

---

## Building From Source

### Option A: GitHub Actions (No Local Toolchain Needed)
Push your changes to `main` (or push a `v*` tag to auto-publish a Release) and run **Build PS4 GoldHEN PRX** (`GTAV_PATCH_155`, `GTAV_PATCH_148`, `GTAV_PATCH_146`, or `GTAV_PATCH_CUSTOM`).

### Option B: Local Build (Linux / WSL2)
Requires **OpenOrbis PS4 Toolchain** (`OO_PS4_TOOLCHAIN`), `clang`, `lld`, `llvm`, and **GoldHEN_Plugins_SDK**:

```bash
git clone --depth 1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git external/GoldHEN_Plugins_SDK
export OO_PS4_TOOLCHAIN=/opt/OpenOrbis
make -C external/GoldHEN_Plugins_SDK
make GTAV_PATCH=GTAV_PATCH_155
```

Output binary: `build/gtav_menu.prx`

---

## Controls (Once Active Offsets Are Configured)

| Action | Controller Input |
| :--- | :--- |
| Open / Close Menu | `L1 + D-Pad Right` (or `R1 + Square` in Settings) |
| Navigate | `D-Pad Up / Down` |
| Adjust Value / List | `D-Pad Left / Right` |
| Select / Toggle | `Cross (X)` |
| Back / Close | `Circle (O)` |
