#include "ps4/notify.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <Common.h>
#include <GoldHEN.h>
#include <orbis/Sysmodule.h>
#include <orbis/libkernel.h>

extern "C" {
struct OrbisNotificationRequest {
    int32_t type;
    int32_t reqId;
    int32_t priority;
    int32_t msgId;
    int32_t targetId;
    int32_t userId;
    int32_t unk1;
    int32_t unk2;
    int32_t unk3;
    int32_t unk4;
    char message[1024];
};
int sceKernelSendNotificationRequest(int32_t device, const OrbisNotificationRequest* req, size_t size, int32_t blocking);
}

namespace PS4 {

void Notify(const char* fmt, ...) {
    OrbisNotificationRequest req{};
    req.type = 0;
    req.reqId = 0;
    req.priority = 0;
    req.msgId = 0;
    req.targetId = -1;
    req.userId = -1;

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
    // Module handle 0 refers to the main executable (eboot.bin) on Orbis OS.
    if (sceKernelGetModuleInfo(0, &minfo) == 0 && minfo.numSegments > 0) {
        region.text_base = reinterpret_cast<uintptr_t>(minfo.segmentInfo[0].address);
        region.text_size = static_cast<size_t>(minfo.segmentInfo[0].size);
        if (minfo.numSegments > 1) {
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
