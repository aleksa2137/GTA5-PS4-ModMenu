#pragma once

#include <cstddef>
#include <cstdint>

namespace PS4 {

// Scan [base, base + size) for an IDA-style byte pattern such as:
//   "48 8D 0D ? ? ? ? E8 ? ? ? ?"
// Returns 0 if not found or if pattern is invalid/null.
uintptr_t FindPattern(uintptr_t base, size_t size, const char* pattern);

// Resolve an x86_64 RIP-relative displacement inside an instruction.
//   insn_addr  : Address of the instruction
//   rel_offset : Byte offset to the signed 32-bit displacement
//   insn_len   : Total instruction length in bytes
uintptr_t ResolveRipRelative(uintptr_t insn_addr, int32_t rel_offset, int32_t insn_len);

} // namespace PS4
