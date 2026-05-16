#pragma once
#include "MathBase.h"
#include "Vec3.h"

namespace edge::math {

struct alignas(16) Quaternion {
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

    // Constructors
    Quaternion() = default;
    Quaternion(float _x, float _y, float _z, float _w);

#ifdef EDGE_ARCH_X64
    Quaternion(__m128 reg);
#elif defined(EDGE_ARCH_ARM64)
    Quaternion(float32x4_t reg);
#endif

    // Identity
    static Quaternion Identity() { return Quaternion(0.0f, 0.0f, 0.0f, 1.0f); }

    // Core Generation Properties
    static Quaternion FromAxisAngle(const Vec3& axis, float angleRadians);
    static Quaternion FromEuler(float pitch, float yaw, float roll); // Order: YXZ (Yaw-Pitch-Roll intrinsic)
    static Quaternion Slerp(const Quaternion& q1, const Quaternion& q2, float t);

    // Operations
    Vec3 RotateVector(const Vec3& v) const;
    Quaternion Normalize() const;

    // Operator Overloads
    Quaternion operator*(const Quaternion& rhs) const;
};

} // namespace edge::math