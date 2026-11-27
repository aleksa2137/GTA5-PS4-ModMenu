#include "natives/invoker.hpp"

#include <utility>

namespace Natives {

namespace {

uintptr_t g_native_table = 0;

// Optional hash cross-map entries (Day-1 hash -> active patch hash).
// Populate this array if using Day-1 hashes against a newer GTA V patch.
struct HashPair {
    uint64_t from;
    uint64_t to;
};

constexpr HashPair kCrossmap[] = {
    // Example: { 0xDAY1_HASH, 0xPATCH_HASH },
    { 0, 0 }
};

scrNativeRegistration** GetTableBuckets() {
    return reinterpret_cast<scrNativeRegistration**>(g_native_table);
}

scrNativeRegistration* FindSlot(uint64_t hash, uint32_t& out_index) {
    if (!g_native_table) return nullptr;

    scrNativeRegistration** buckets = GetTableBuckets();
    scrNativeRegistration* node = buckets[hash & 0xFF];

    // Guard against corrupted tables with a bounded traversal.
    for (int depth = 0; node && depth < 512; ++depth) {
        const uint32_t count = node->numEntries & 0xFF;
        for (uint32_t i = 0; i < count && i < 7; ++i) {
            if (node->hashes[i] == hash) {
                out_index = i;
                return node;
            }
        }
        node = reinterpret_cast<scrNativeRegistration*>(node->nextRegistration);
    }
    return nullptr;
}

} // namespace

bool Invoker::Initialize(uintptr_t native_table_addr) {
    if (!native_table_addr) return false;
    g_native_table = native_table_addr;
    return true;
}

bool Invoker::IsReady() {
    return g_native_table != 0;
}

uint64_t Invoker::TranslateHash(uint64_t hash) {
    for (const auto& entry : kCrossmap) {
        if (entry.from == 0) break;
        if (entry.from == hash) return entry.to;
    }
    return hash;
}

NativeHandler Invoker::GetHandler(uint64_t hash) {
    uint32_t idx = 0;
    scrNativeRegistration* node = FindSlot(hash, idx);
    return node ? node->handlers[idx] : nullptr;
}

bool Invoker::HookNative(uint64_t hash, NativeHandler hook_fn, NativeHandler* orig_out) {
    uint32_t idx = 0;
    scrNativeRegistration* node = FindSlot(TranslateHash(hash), idx);
    if (!node || !node->handlers[idx]) {
        return false;
    }
    if (orig_out) {
        *orig_out = node->handlers[idx];
    }
    node->handlers[idx] = hook_fn;
    return true;
}

void Invoker::RestoreNative(uint64_t hash, NativeHandler orig_fn) {
    if (!orig_fn) return;
    uint32_t idx = 0;
    scrNativeRegistration* node = FindSlot(TranslateHash(hash), idx);
    if (node) {
        node->handlers[idx] = orig_fn;
    }
}

} // namespace Natives
