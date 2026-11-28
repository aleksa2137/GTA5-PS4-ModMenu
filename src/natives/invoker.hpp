#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>

namespace Natives {

struct Vector3 {
    float x;
    float y;
    float z;
};

// Aligned padded Vector3 used by RAGE script native return values.
struct PaddedVector3 {
    float x; uint32_t _pad0;
    float y; uint32_t _pad1;
    float z; uint32_t _pad2;

    Vector3 ToVec3() const { return { x, y, z }; }
};

// Packed 16-byte Vector4 layout written by out-parameter natives such as
// GET_PED_LAST_WEAPON_IMPACT_COORD.
struct Vector3Out {
    float x;
    float y;
    float z;
    float _pad;
};

using Void   = void;
using Any    = uint32_t;
using Hash   = uint32_t;
using Entity = int32_t;
using Player = int32_t;
using Ped    = Entity;
using Vehicle = Entity;
using Object = Entity;
using Cam    = int32_t;
using Blip   = int32_t;
using Pickup = int32_t;

class scrNativeCallContext {
protected:
    void*    m_pReturn;
    uint32_t m_nArgCount;
    void*    m_pArgs;
    uint32_t m_nDataCount;
    alignas(uintptr_t) uint8_t m_vectorSpace[192];

public:
    template <typename T>
    T GetArgument(int idx) const {
        auto* arguments = reinterpret_cast<const intptr_t*>(m_pArgs);
        return *reinterpret_cast<const T*>(&arguments[idx]);
    }

    template <typename T>
    void SetResult(int idx, T value) {
        auto* returnValues = reinterpret_cast<intptr_t*>(m_pReturn);
        *reinterpret_cast<T*>(&returnValues[idx]) = value;
    }

    uint32_t GetArgumentCount() const { return m_nArgCount; }
};

class NativeContext : public scrNativeCallContext {
private:
    static constexpr uint32_t kMaxNativeParams = 32;
    static constexpr uint32_t kArgSize         = 8;
    alignas(uintptr_t) uint8_t m_TempStack[kMaxNativeParams * kArgSize]{};

public:
    NativeContext() {
        m_pArgs      = m_TempStack;
        m_pReturn    = m_TempStack;
        m_nArgCount  = 0;
        m_nDataCount = 0;
    }

    template <typename T>
    void Push(T value) {
        if (m_nArgCount >= kMaxNativeParams) return;
        static_assert(sizeof(T) <= kArgSize, "Native argument exceeds 8 bytes");
        uint64_t slot = 0;
        std::memcpy(&slot, &value, sizeof(T));
        std::memcpy(m_TempStack + (m_nArgCount * kArgSize), &slot, kArgSize);
        ++m_nArgCount;
    }

    template <typename T>
    T GetResult() const {
        T result{};
        std::memcpy(&result, m_TempStack, sizeof(T));
        return result;
    }
};

using NativeHandler = void (*)(scrNativeCallContext* context);

// RAGE scrNativeRegistration node layout (x86_64)
struct scrNativeRegistration {
    uint64_t      nextRegistration; // Obfuscated/direct pointer depending on patch
    NativeHandler handlers[7];
    uint32_t      numEntries;
    uint32_t      _pad;
    uint64_t      hashes[7];
};

class Invoker {
public:
    // Initialize with the address of GTA V's 256-bucket scrNativeRegistrationTable.
    static bool Initialize(uintptr_t native_table_addr);
    static bool IsReady();

    // Look up the native handler function pointer for a native hash.
    static NativeHandler GetHandler(uint64_t hash);

    // Replace a native's handler inside the registration table and return the
    // original handler so a per-frame tick hook can chain back to it.
    static bool HookNative(uint64_t hash, NativeHandler hook_fn, NativeHandler* orig_out);
    static void RestoreNative(uint64_t hash, NativeHandler orig_fn);

    // Optional cross-map hook: translates Day-1 hashes to the active patch hash.
    static uint64_t TranslateHash(uint64_t hash);

    template <typename R, typename... Args>
    static R Invoke(uint64_t hash, Args... args) {
        NativeContext ctx{};
        (ctx.Push(args), ...);

        NativeHandler handler = GetHandler(TranslateHash(hash));
        if (handler) {
            handler(&ctx);
        }

        if constexpr (!std::is_void_v<R>) {
            return ctx.GetResult<R>();
        }
    }
};

inline uint32_t Joaat(const char* str) {
    uint32_t hash = 0;
    while (*str) {
        char c = *str++;
        if (c >= 'A' && c <= 'Z') c += 32;
        hash += static_cast<uint8_t>(c);
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

} // namespace Natives
