#include "ps4/notify.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <Common.h>
#include <GoldHEN.h>
#include <orbis/libkernel.h>

namespace PS4 {

void Notify(const char* fmt, ...) {
    OrbisNotificationRequest req{};
    req.type = OrbisNotificationRequestType::NotificationRequest;
    req.unk3 = 0;
    req.useIconImageUri = 1;
    req.targetId = -1;
    std::snprintf(req.iconUri, sizeof(req.iconUri), "cxml://psnotification/tex_icon_system");

    va_list args;
    va_start(args, fmt);
    std::vsnprintf(req.message, sizeof(req.message) - 1, fmt, args);
    va_end(args);

    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

ModuleRegion GetMainModuleInfo() {
    ModuleRegion region{};

    struct proc_info pinfo{};
    if (sys_sdk_proc_info(&pinfo) == 0) {
        std::strncpy(region.title_id, pinfo.titleid, sizeof(region.title_id) - 1);
    }

    OrbisKernelModuleInfo minfo{};
    minfo.size = sizeof(minfo);
    if (sceKernelGetModuleInfo(0, &minfo) == 0 && minfo.segmentCount > 0) {
        region.text_base = reinterpret_cast<uintptr_t>(minfo.segmentInfo[0].address);
        region.text_size = static_cast<size_t>(minfo.segmentInfo[0].size);
        if (minfo.segmentCount > 1) {
            region.data_base = reinterpret_cast<uintptr_t>(minfo.segmentInfo[1].address);
            region.data_size = static_cast<size_t>(minfo.segmentInfo[1].size);
        }
        region.valid = (region.text_base != 0 && region.text_size > 0);
    }

    return region;
}

void SleepMs(uint32_t ms) {
    sceKernelUsleep(static_cast<useconds_t>(ms) * 1000U);
}

} // namespace PS4
