#pragma once

#if defined(_M_X64) || defined(__x86_64__) || defined(_M_AMD64)
#define EDGE_ARCH_X64
#include <immintrin.h>
#elif defined(__aarch64__) || defined(_M_ARM64)
#define EDGE_ARCH_ARM64
#include <arm_neon.h>
#else
#error "EDGE Math: Unknown Architecture. Check your compiler target (x64/ARM64)."
#endif

namespace edge::math {

constexpr float PI = 3.14159265358979323846f;

} // namespace edge::math