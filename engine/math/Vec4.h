#pragma once
#include "MathBase.h"

namespace edge::math {

struct alignas(16) Vec4 {
    union {
#ifdef EDGE_ARCH_X64
        __m128 simd;
#elif defined(EDGE_ARCH_ARM64)
        float32x4_t simd;
#endif
        struct {
            float x, y, z, w;
        };
        float data[4];
    };

    Vec4() = default;

    Vec4(float _x, float _y, float _z, float _w) {
#ifdef EDGE_ARCH_X64
        // _mm_set_ps loads high-to-low: w,z,y,x
        simd = _mm_set_ps(_w, _z, _y, _x);
#elif defined(EDGE_ARCH_ARM64)
        float arr[4] = {_x, _y, _z, _w};
        simd = vld1q_f32(arr);
#endif
    }

#ifdef EDGE_ARCH_X64
    Vec4(__m128 reg) : simd(reg) {}
#elif defined(EDGE_ARCH_ARM64)
    Vec4(float32x4_t reg) : simd(reg) {}
#endif

    // Core Operations (keep in .cxx unless you want header-only)
    static float Dot(const Vec4& a, const Vec4& b);
    Vec4 Normalize() const;
    float Length() const;

    // Operator Overloads — inlined for zero call overhead
    Vec4 operator+(const Vec4& rhs) const {
#ifdef EDGE_ARCH_X64
        return Vec4(_mm_add_ps(simd, rhs.simd));
#elif defined(EDGE_ARCH_ARM64)
        return Vec4(vaddq_f32(simd, rhs.simd));
#endif
    }

    Vec4 operator-(const Vec4& rhs) const {
#ifdef EDGE_ARCH_X64
        return Vec4(_mm_sub_ps(simd, rhs.simd));
#elif defined(EDGE_ARCH_ARM64)
        return Vec4(vsubq_f32(simd, rhs.simd));
#endif
    }

    Vec4 operator*(float scalar) const {
#ifdef EDGE_ARCH_X64
        return Vec4(_mm_mul_ps(simd, _mm_set1_ps(scalar)));
#elif defined(EDGE_ARCH_ARM64)
        return Vec4(vmulq_n_f32(simd, scalar));
#endif
    }

    Vec4 operator*(const Vec4& rhs) const {
#ifdef EDGE_ARCH_X64
        return Vec4(_mm_mul_ps(simd, rhs.simd));
#elif defined(EDGE_ARCH_ARM64)
        return Vec4(vmulq_f32(simd, rhs.simd));
#endif
    }
};

} // namespace edge::math