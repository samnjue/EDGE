#include "Quaternion.h"
#include <cmath>

namespace edge::math {

// Constructors
Quaternion::Quaternion(float _x, float _y, float _z, float _w) {
#ifdef EDGE_ARCH_X64
    simd = _mm_set_ps(_w, _z, _y, _x);
#elif defined(EDGE_ARCH_ARM64)
    float arr[4] = {_x, _y, _z, _w};
    simd = vld1q_f32(arr);
#endif
}

#ifdef EDGE_ARCH_X64
Quaternion::Quaternion(__m128 reg) : simd(reg) {}
#elif defined(EDGE_ARCH_ARM64)
Quaternion::Quaternion(float32x4_t reg) : simd(reg) {}
#endif

// Half-angle sine on normalized axis, cosine as scalar
Quaternion Quaternion::FromAxisAngle(const Vec3& axis, float angleRadians) {
    Vec3 normAxis = axis.Normalize();
    float halfAngle = angleRadians * 0.5f;
    float s = std::sin(halfAngle);
    float c = std::cos(halfAngle);

    return Quaternion(normAxis.x * s, normAxis.y * s, normAxis.z * s, c);
}

// Intrinsic Y-X-Z (Yaw-Pitch-Roll)
Quaternion Quaternion::FromEuler(float pitch, float yaw, float roll) {
    float cx = std::cos(pitch * 0.5f);
    float sx = std::sin(pitch * 0.5f);
    float cy = std::cos(yaw * 0.5f);
    float sy = std::sin(yaw * 0.5f);
    float cz = std::cos(roll * 0.5f);
    float sz = std::sin(roll * 0.5f);

    // q = q_roll * q_pitch * q_yaw
    return Quaternion(sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz + sx * sy * cz,
                      cx * cy * cz - sx * sy * sz);
}

// 1-step Newton-Raphson rsqrt refinement
Quaternion Quaternion::Normalize() const {
#ifdef EDGE_ARCH_X64
    __m128 dp = _mm_dp_ps(simd, simd, 0xFF);
    __m128 x0 = _mm_rsqrt_ps(dp);

    __m128 half_dp = _mm_mul_ps(dp, _mm_set1_ps(0.5f));
    __m128 x0_sq = _mm_mul_ps(x0, x0);
    __m128 step = _mm_sub_ps(_mm_set1_ps(1.5f), _mm_mul_ps(half_dp, x0_sq));
    __m128 x1 = _mm_mul_ps(x0, step);

    return Quaternion(_mm_mul_ps(simd, x1));
#elif defined(EDGE_ARCH_ARM64)
    float32x4_t mul = vmulq_f32(simd, simd);
    float32x4_t dp = vdupq_n_f32(vaddvq_f32(mul));
    float32x4_t x0 = vrsqrteq_f32(dp);
    float32x4_t step = vrsqrtsq_f32(vmulq_f32(x0, x0), dp);
    float32x4_t x1 = vmulq_f32(x0, step);

    return Quaternion(vmulq_f32(simd, x1));
#endif
}

// Hamilton product; scalar path only
Quaternion Quaternion::operator*(const Quaternion& rhs) const {
    return Quaternion(w * rhs.x + x * rhs.w + y * rhs.z - z * rhs.y, w * rhs.y - x * rhs.z + y * rhs.w + z * rhs.x,
                      w * rhs.z + x * rhs.y - y * rhs.x + z * rhs.w, w * rhs.w - x * rhs.x - y * rhs.y - z * rhs.z);
}

// Vector Roatation
Vec3 Quaternion::RotateVector(const Vec3& v) const {
    Vec3 qVec(x, y, z);
    Vec3 t = Vec3::Cross(qVec, v) * 2.0f;
    return v + (t * w) + Vec3::Cross(qVec, t);
}

// Shortest-path slerp; LERP fallback near-parallel threshold
Quaternion Quaternion::Slerp(const Quaternion& q1, const Quaternion& q2, float t) {
    Quaternion target = q2;

#ifdef EDGE_ARCH_X64
    float dot = _mm_cvtss_f32(_mm_dp_ps(q1.simd, q2.simd, 0xFF));
#elif defined(EDGE_ARCH_ARM64)
    float dot = vaddvq_f32(vmulq_f32(q1.simd, q2.simd));
#endif

    // Force shortest path: negate target if hemispheres differ
    if (dot < 0.0f) {
        dot = -dot;
#ifdef EDGE_ARCH_X64
        target.simd = _mm_mul_ps(target.simd, _mm_set1_ps(-1.0f));
#elif defined(EDGE_ARCH_ARM64)
        target.simd = vmulq_n_f32(target.simd, -1.0f);
#endif
    }

    // Near-parallel: LERP avoids division by ~0 sin(θ)
    if (dot > 0.9995f) {
#ifdef EDGE_ARCH_X64
        __m128 blend1 = _mm_mul_ps(q1.simd, _mm_set1_ps(1.0f - t));
        __m128 blend2 = _mm_mul_ps(target.simd, _mm_set1_ps(t));
        return Quaternion(_mm_add_ps(blend1, blend2)).Normalize();
#elif defined(EDGE_ARCH_ARM64)
        float32x4_t blend1 = vmulq_n_f32(q1.simd, 1.0f - t);
        float32x4_t blend2 = vmulq_n_f32(target.simd, t);
        return Quaternion(vaddq_f32(blend1, blend2)).Normalize();
#endif
    }

    float theta_0 = std::acos(dot);
    float theta = theta_0 * t;
    float sin_theta = std::sin(theta);
    float sin_theta_0 = std::sin(theta_0);

    float s0 = std::cos(theta) - dot * sin_theta / sin_theta_0;
    float s1 = sin_theta / sin_theta_0;

#ifdef EDGE_ARCH_X64
    __m128 scaledQ1 = _mm_mul_ps(q1.simd, _mm_set1_ps(s0));
    __m128 scaledTarget = _mm_mul_ps(target.simd, _mm_set1_ps(s1));
    return Quaternion(_mm_add_ps(scaledQ1, scaledTarget));
#elif defined(EDGE_ARCH_ARM64)
    float32x4_t scaledQ1 = vmulq_n_f32(q1.simd, s0);
    float32x4_t scaledTarget = vmulq_n_f32(target.simd, s1);
    return Quaternion(vaddq_f32(scaledQ1, scaledTarget));
#endif
}

} // namespace edge::math