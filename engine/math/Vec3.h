#pragma once
#include "MathBase.h"

namespace edge::math {

struct alignas(16) Vec3 {
    union {
#ifdef EDGE_ARCH_X64
        __m128 simd;
#elif defined(EDGE_ARCH_ARM64)
        float32x4_t simd;
#endif
        struct {
            float x, y, z;
            float pad; // Keeps 16-byte alignment happy
        };
        float data[4];
    };

    // Constructors
    Vec3() = default;
    Vec3(float _x, float _y, float _z);

#ifdef EDGE_ARCH_X64
    Vec3(__m128 reg);
#elif defined(EDGE_ARCH_ARM64)
    Vec3(float32x4_t reg);
#endif

    // Core Operations
    static float Dot(const Vec3& a, const Vec3& b);
    static Vec3 Cross(const Vec3& a, const Vec3& b);
    Vec3 Normalize() const;
    float Length() const;

    // Operator Overloads
    Vec3 operator+(const Vec3& rhs) const;
    Vec3 operator-(const Vec3& rhs) const;
    Vec3 operator*(float scalar) const;
    Vec3 operator*(const Vec3& rhs) const; // Component-wise multiplication
};

} // namespace edge::math