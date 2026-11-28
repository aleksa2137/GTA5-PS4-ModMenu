#include <cstdint>
#include <cstring>

#include <Common.h>
#include <GoldHEN.h>
#include <orbis/libkernel.h>

#include "config.hpp"
#include "menu/features.hpp"
#include "menu/menu_ui.hpp"
#include "natives/invoker.hpp"
#include "natives/natives.hpp"
#include "ps4/notify.hpp"
#include "ps4/scanner.hpp"

extern "C" {
__attribute__((visibility("default"))) const char* g_pluginName    = Config::kPluginName;
__attribute__((visibility("default"))) const char* g_pluginDesc    = "Offline Story Mode GTA V Mod Menu for GoldHEN";
__attribute__((visibility("default"))) const char* g_pluginAuth    = Config::kPluginAuthor;
__attribute__((visibility("default"))) uint32_t    g_pluginVersion = Config::kPluginVerHex;
}

namespace {

volatile bool          g_running          = false;
volatile bool          g_unhook_requested = false;
Natives::NativeHandler g_orig_tick_native = nullptr;
Detour                 g_tick_detour{};
OrbisPthread           g_init_thread      = 0;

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
    if (g_orig_tick_native) {
        g_orig_tick_native(ctx);
    }

    if (__atomic_load_n(&g_unhook_requested, __ATOMIC_ACQUIRE)) {
        Detour_RestoreFunction(&g_tick_detour);
        g_orig_tick_native = nullptr;
        PS4::Notify("%s disabled.", Config::kPluginName);
        return;
    }

    static int s_last_frame = -1;
    const int cur_frame = MISC::GET_FRAME_COUNT();
    if (cur_frame != s_last_frame) {
        s_last_frame = cur_frame;
        Features::Tick();
        MenuUI::Tick();
    }
}

void* InitWorker(void*) {
    PS4::SleepMs(Config::kInitDelayMs);
    if (!__atomic_load_n(&g_running, __ATOMIC_ACQUIRE)) return nullptr;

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

    // Wait for GTA V to finish populating NativeRegistrationTable at startup.
    Natives::NativeHandler tick_handler = nullptr;
    for (int attempt = 0; attempt < 40 && __atomic_load_n(&g_running, __ATOMIC_ACQUIRE); ++attempt) {
        tick_handler = Natives::Invoker::GetHandler(
            Natives::Invoker::TranslateHash(Config::kActiveProfile.tick_hook_native_hash));
        if (tick_handler) break;
        PS4::SleepMs(500);
    }

    if (!tick_handler) {
        PS4::Notify("%s: Tick native hash not found in NativeTable (%s).",
                    Config::kPluginName, Config::kActiveProfile.label);
        return nullptr;
    }

    Detour_Construct(&g_tick_detour, DetourMode_x64);
    g_orig_tick_native = reinterpret_cast<Natives::NativeHandler>(
        Detour_DetourFunction(&g_tick_detour,
                              reinterpret_cast<uint64_t>(tick_handler),
                              reinterpret_cast<void*>(&GameTickHook)));

    if (!g_orig_tick_native) {
        PS4::Notify("%s: Failed to detour game tick (%s).",
                    Config::kPluginName, Config::kActiveProfile.label);
        return nullptr;
    }

    PS4::Notify("%s v%s loaded (%s v%s)!\nPress L1 + Right to open.",
                Config::kPluginName, Config::kPluginVersion, mod.title_id, Config::kActiveProfile.label);
    return nullptr;
}

} // namespace

void RequestMenuUnhook() {
    __atomic_store_n(&g_unhook_requested, true, __ATOMIC_RELEASE);
}

extern "C" int module_start(size_t argc, const void* args) {
    (void)argc;
    (void)args;

    __atomic_store_n(&g_running, true, __ATOMIC_RELEASE);
    __atomic_store_n(&g_unhook_requested, false, __ATOMIC_RELEASE);

    if (scePthreadCreate(&g_init_thread, nullptr, InitWorker, nullptr, "gtav_menu_init") != 0) {
        PS4::Notify("%s: Failed to create init thread.", Config::kPluginName);
        return -1;
    }
    return 0;
}

extern "C" int module_stop(size_t argc, const void* args) {
    (void)argc;
    (void)args;

    __atomic_store_n(&g_running, false, __ATOMIC_RELEASE);
    if (g_orig_tick_native) {
        Detour_RestoreFunction(&g_tick_detour);
        g_orig_tick_native = nullptr;
    }
    return 0;
}
