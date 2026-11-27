#pragma once

#include <cstddef>
#include <cstdint>

namespace PS4 {

struct ModuleRegion {
    uintptr_t text_base = 0;
    size_t    text_size = 0;
    uintptr_t data_base = 0;
    size_t    data_size = 0;
    char      title_id[16] = {};
    bool      valid = false;
};

// Display a system toast notification on the PS4 screen.
void Notify(const char* fmt, ...);

// Query the running process Title ID and eboot.bin memory bounds.
ModuleRegion GetMainModuleInfo();

// Sleep for the given number of milliseconds.
void SleepMs(uint32_t ms);

} // namespace PS4
