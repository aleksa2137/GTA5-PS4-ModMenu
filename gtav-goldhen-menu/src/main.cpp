#include <atomic>
#include <cstdint>
#include <cstring>

#include <Common.h>
#include <GoldHEN.h>
#include <orbis/libkernel.h>

#include "config.hpp"
#include "menu/features.hpp"
#include "menu/menu_ui.hpp"
#include "natives/invoker.hpp"
#include "ps4/notify.hpp"
#include "ps4/scanner.hpp"

// GoldHEN plugin metadata symbols
attr_public const char* g_pluginName    = Config::kPluginName;
attr_public const char* g_pluginDesc    = "Offline Story Mode GTA V Mod Menu for GoldHEN";
attr_public const char* g_pluginAuth    = Config::kPluginAuthor;
attr_public uint32_t    g_pluginVersion = Config::kPluginVerHex;

namespace {

std::atomic<bool>      g_running{false};
std::atomic<bool>      g_unhook_requested{false};
Natives::NativeHandler g_orig_tick_native = nullptr;
OrbisPthread           g_init_thread      = nullptr;

bool IsTargetGtaTitle(const char* title_id) {
    return std::strncmp(title_id, Config::kTargetTitleEu, 9) == 0 ||
           std::strncmp(title_id, Config::kTargetTitleUs, 9) == 0;
}

uintptr_t ResolveNativeTableAddress(const PS4::ModuleRegion& mod) {
    const auto& prof = Config::kActiveProfile;

    if (prof.native_table_pattern != nullptr) {
        const uintptr_t hit = PS4::FindPattern(mod.text_base, mod.text_size, prof.native_table_pattern);
        if (hit != 0) {
            return PS4::ResolveRipRelative(hit, prof.native_table_rip_offset, prof.native_table_insn_len);
        }
    }

    if (prof.native_table_rel_offset != 0) {
        return mod.text_base + prof.native_table_rel_offset;
    }

    return 0;
}

void GameTickHook(Natives::scrNativeCallContext* ctx) {
    // Execute the original native first so its return value (e.g., IS_PLAYER_ONLINE = false)
    // remains intact in ctx->m_pReturn.
    if (g_orig_tick_native) {
        g_orig_tick_native(ctx);
    }

    if (g_unhook_requested.load()) {
        Natives::Invoker::RestoreNative(Config::kActiveProfile.tick_hook_native_hash, g_orig_tick_native);
        g_orig_tick_native = nullptr;
        PS4::Notify("%s disabled.", Config::kPluginName);
        return;
    }

    // Run once per frame (guard against multiple script threads calling the hooked native).
    static uint32_t s_last_tick = 0;
    const uint32_t now_tick = static_cast<uint32_t>(sceKernelGetProcessTime() / 16000ULL);
    if (now_tick != s_last_tick) {
        s_last_tick = now_tick;
        Features::Tick();
        MenuUI::Tick();
    }
}

void* InitWorker(void*) {
    PS4::SleepMs(Config::kInitDelayMs);
    if (!g_running.load()) return nullptr;

    const PS4::ModuleRegion mod = PS4::GetMainModuleInfo();
    if (!mod.valid || !IsTargetGtaTitle(mod.title_id)) {
        return nullptr;
    }

    const uintptr_t native_table = ResolveNativeTableAddress(mod);
    if (!native_table) {
        PS4::Notify("%s: NativeTable pattern/offset not set for GTA V (%s).\nSee README.md.",
                    Config::kPluginName, Config::kActiveProfile.label);
        return nullptr;
    }

    if (!Natives::Invoker::Initialize(native_table)) {
        PS4::Notify("%s: Failed to init NativeInvoker.", Config::kPluginName);
        return nullptr;
    }

    if (!Natives::Invoker::HookNative(Config::kActiveProfile.tick_hook_native_hash,
                                      &GameTickHook, &g_orig_tick_native)) {
        PS4::Notify("%s: Tick native hash not found in NativeTable (%s).",
                    Config::kPluginName, Config::kActiveProfile.label);
        return nullptr;
    }

    PS4::Notify("%s v%s loaded (%s)!\nPress L1 + Right to open.",
                Config::kPluginName, Config::kPluginVersion, mod.title_id);
    return nullptr;
}

} // namespace

void RequestMenuUnhook() {
    g_unhook_requested.store(true);
}

extern "C" int module_start(size_t argc, const void* args) {
    (void)argc;
    (void)args;

    g_running.store(true);
    g_unhook_requested.store(false);

    if (scePthreadCreate(&g_init_thread, nullptr, InitWorker, nullptr, "gtav_menu_init") != 0) {
        PS4::Notify("%s: Failed to create init thread.", Config::kPluginName);
        return -1;
    }
    return 0;
}

extern "C" int module_stop(size_t argc, const void* args) {
    (void)argc;
    (void)args;

    g_running.store(false);
    if (g_orig_tick_native) {
        Natives::Invoker::RestoreNative(Config::kActiveProfile.tick_hook_native_hash, g_orig_tick_native);
        g_orig_tick_native = nullptr;
    }
    return 0;
}
