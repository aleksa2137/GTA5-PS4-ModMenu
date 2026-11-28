#pragma once

#include <cstdint>

namespace Config {

constexpr const char* kPluginName    = "GTAV_GoldHEN_Menu";
constexpr const char* kPluginAuthor  = "CustomPRX";
constexpr const char* kPluginVersion = "1.0.0";
constexpr uint32_t    kPluginVerHex  = 0x01000000;

// Target GTA V Title IDs (CUSA00411 = EU, CUSA00419 = US)
constexpr const char* kTargetTitleEu = "CUSA00411";
constexpr const char* kTargetTitleUs = "CUSA00419";

// Timing (milliseconds) to wait after game launch before scanning eboot.bin
constexpr uint32_t kInitDelayMs = 8000;

// ============================================================================
// VERSION-SPECIFIC EBOOT.BIN SIGNATURES / OFFSETS
// ----------------------------------------------------------------------------
// IMPORTANT: GTA V on PS4 changes function addresses, NativeTable layout, and
// native hashes across updates (1.46 vs 1.48 vs 1.50+).
//
// Because PS4 firmware 13.02 GoldHEN may run different GTA V patch versions,
// this menu validates patterns at runtime and ABORTS cleanly with a PS4
// notification if patterns are zeroed or do not match your eboot.bin.
//
// Fill in the verified patterns/offsets for your exact CUSA00411 update
// (see README.md for how to extract them with PS4-GTA-V-Native-Updater / IDA).
// ============================================================================

struct PatchProfile {
    const char* label;

    // AOB pattern inside eboot.bin .text to locate NativeRegistrationTable.
    // Leave nullptr to use static offset fallback (only if non-zero).
    const char* native_table_pattern;
    int32_t     native_table_rip_offset; // Offset inside instruction to rel32
    int32_t     native_table_insn_len;   // Total instruction length

    // Direct eboot.bin relative offset fallback (0 = disabled).
    uint64_t    native_table_rel_offset;

    // Native hash used for the per-frame script tick hook (e.g. IS_PLAYER_ONLINE
    // or DOES_CAM_EXIST, both of which are called every frame in Story Mode).
    uint64_t    tick_hook_native_hash;
};

#if defined(GTAV_PATCH_155)
inline constexpr PatchProfile kActiveProfile{
    "1.55",
    // Unique match in CUSA00411 01.55 eboot.bin at 0x01AB1E60 -> lea r14, [0x03244A28]
    "55 48 89 E5 41 56 53 4C 8D 35 ? ? ? ? 49 8B 9E 30 05 00 00",
    10,
    14,
    0x03244A28, // Exact 01.55 NativeRegistrationTable offset fallback
    0xF25D331DC2627BBCULL // IS_PLAYER_ONLINE (0x0098F490 in 01.55)
};
#elif defined(GTAV_PATCH_146)
inline constexpr PatchProfile kActiveProfile{
    "1.46",
    nullptr, // Optional: supply AOB pattern for 1.46 NativeRegistrationTable
    3,
    7,
    0x00000000, // Set verified 1.46 eboot.bin offset for NativeRegistrationTable
    0xF25D331DC2627BBCULL // IS_PLAYER_ONLINE (verify against 1.46 natives.h)
};
#elif defined(GTAV_PATCH_148)
inline constexpr PatchProfile kActiveProfile{
    "1.48",
    nullptr, // Optional: supply AOB pattern for 1.48 NativeRegistrationTable
    3,
    7,
    0x00000000, // Set verified 1.48 eboot.bin offset for NativeRegistrationTable
    0xF25D331DC2627BBCULL // IS_PLAYER_ONLINE (verify against 1.48 natives.h)
};
#else
inline constexpr PatchProfile kActiveProfile{
    "Custom",
    nullptr,
    3,
    7,
    0x00000000, // Set verified custom patch offset for NativeRegistrationTable
    0xF25D331DC2627BBCULL
};
#endif

} // namespace Config
