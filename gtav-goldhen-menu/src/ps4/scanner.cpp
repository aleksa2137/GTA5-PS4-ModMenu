#include "ps4/scanner.hpp"

#include <cctype>
#include <cstring>

namespace PS4 {

namespace {

constexpr size_t kMaxPatternBytes = 128;

struct ParsedPattern {
    uint8_t bytes[kMaxPatternBytes]{};
    bool    mask[kMaxPatternBytes]{};
    size_t  length = 0;
};

int HexCharToInt(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool ParsePattern(const char* pattern, ParsedPattern& out) {
    if (!pattern || !*pattern) return false;
    out.length = 0;

    const char* p = pattern;
    while (*p && out.length < kMaxPatternBytes) {
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p) break;

        if (*p == '?') {
            out.bytes[out.length] = 0;
            out.mask[out.length]  = false;
            ++out.length;
            ++p;
            if (*p == '?') ++p;
        } else {
            int hi = HexCharToInt(p[0]);
            int lo = HexCharToInt(p[1]);
            if (hi < 0 || lo < 0) return false;
            out.bytes[out.length] = static_cast<uint8_t>((hi << 4) | lo);
            out.mask[out.length]  = true;
            ++out.length;
            p += 2;
        }
    }
    return out.length > 0;
}

} // namespace

uintptr_t FindPattern(uintptr_t base, size_t size, const char* pattern) {
    ParsedPattern parsed{};
    if (!base || size == 0 || !ParsePattern(pattern, parsed)) {
        return 0;
    }
    if (size < parsed.length) return 0;

    const auto* data = reinterpret_cast<const uint8_t*>(base);
    const size_t limit = size - parsed.length;

    for (size_t i = 0; i <= limit; ++i) {
        bool match = true;
        for (size_t j = 0; j < parsed.length; ++j) {
            if (parsed.mask[j] && data[i + j] != parsed.bytes[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            return base + i;
        }
    }
    return 0;
}

uintptr_t ResolveRipRelative(uintptr_t insn_addr, int32_t rel_offset, int32_t insn_len) {
    if (!insn_addr) return 0;
    int32_t disp = 0;
    std::memcpy(&disp, reinterpret_cast<const void*>(insn_addr + rel_offset), sizeof(disp));
    return insn_addr + static_cast<uintptr_t>(insn_len) + static_cast<intptr_t>(disp);
}

} // namespace PS4
