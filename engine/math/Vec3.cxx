#include "Vec3.h"
#include <cmath>

namespace edge::math {

// Constructors
Vec3::Vec3(float _x, float _y, float _z) {
#ifdef EDGE_ARCH_X64
    simd = _mm_set_ps(0.0f, _z, _y, _x);
#elif defined(EDGE_ARCH_ARM64)
    float arr[4] = {_x, _y, _z, 0.0f};
    simd = vld1q_f32(arr);
#endif
}

#ifdef EDGE_ARCH_X64
Vec3::Vec3(__m128 reg) : simd(reg) {}
#elif defined(EDGE_ARCH_ARM64)
Vec3::Vec3(float32x4_t reg) : simd(reg) {}
#endif

// Core Operations
float Vec3::Dot(const Vec3& a, const Vec3& b) {
#ifdef EDGE_ARCH_X64
    // 0x7F: dot(X,Y,Z), result in all slots; W ignored
    __m128 dp = _mm_dp_ps(a.simd, b.simd, 0x7F);
    return _mm_cvtss_f32(dp);
#elif defined(EDGE_ARCH_ARM64)
    // Sum of X*X + Y*Y + Z*Z; NEON lacks 3-slot horizontal add
    float32x4_t mul = vmulq_f32(a.simd, b.simd);
    return vgetq_lane_f32(mul, 0) + vgetq_lane_f32(mul, 1) + vgetq_lane_f32(mul, 2);
#endif
}

Vec3 Vec3::Cross(const Vec3& a, const Vec3& b) {
#ifdef EDGE_ARCH_X64
    // a_yzx = (a.y, a.z, a.x, a.w)
    __m128 a_yzx = _mm_shuffle_ps(a.simd, a.simd, _MM_SHUFFLE(3, 0, 2, 1));
    __m128 b_yzx = _mm_shuffle_ps(b.simd, b.simd, _MM_SHUFFLE(3, 0, 2, 1));

    // a_zxy = (a.z, a.x, a.y, a.w)
    __m128 a_zxy = _mm_shuffle_ps(a.simd, a.simd, _MM_SHUFFLE(3, 1, 0, 2));
    __m128 b_zxy = _mm_shuffle_ps(b.simd, b.simd, _MM_SHUFFLE(3, 1, 0, 2));

    // (a_yzx * b_zxy) - (a_zxy * b_yzx); W slot zeros itself
    __m128 mul1 = _mm_mul_ps(a_yzx, b_zxy);
    __m128 mul2 = _mm_mul_ps(a_zxy, b_yzx);
    return Vec3(_mm_sub_ps(mul1, mul2));
#elif defined(EDGE_ARCH_ARM64)
    // No NEON 3-slot cross product; scalar fallback
    return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
#endif
}

float Vec3::Length() const {
    return std::sqrt(Dot(*this, *this));
}

Vec3 Vec3::Normalize() const {
#ifdef EDGE_ARCH_X64
    __m128 dp = _mm_dp_ps(simd, simd, 0x7F);
    __m128 x0 = _mm_rsqrt_ps(dp); // Initial estimate

    // Newton-Raphson iteration: x1 = x0 * (1.5 - (0.5 * dp * x0 * x0))
    __m128 half_dp = _mm_mul_ps(dp, _mm_set1_ps(0.5f));
    __m128 x0_sq = _mm_mul_ps(x0, x0);
    __m128 three_halves = _mm_set1_ps(1.5f);
    __m128 step = _mm_sub_ps(three_halves, _mm_mul_ps(half_dp, x0_sq));
    __m128 x1 = _mm_mul_ps(x0, step);

    return Vec3(_mm_mul_ps(simd, x1));
#elif defined(EDGE_ARCH_ARM64)
    // Dot product (sum of X*X + Y*Y + Z*Z)
    float32x4_t mul = vmulq_f32(simd, simd);
    float sum = vgetq_lane_f32(mul, 0) + vgetq_lane_f32(mul, 1) + vgetq_lane_f32(mul, 2);
    float32x4_t dp = vdupq_n_f32(sum);

    // Initial estimate
    float32x4_t x0 = vrsqrteq_f32(dp);

    // Newton-Raphson step natively calculates: 1.5 - (0.5 * dp * x0 * x0)
    float32x4_t step = vrsqrtsq_f32(vmulq_f32(x0, x0), dp);
    float32x4_t x1 = vmulq_f32(x0, step);

    return Vec3(vmulq_f32(simd, x1));
#endif
}

// Operator Overloads
Vec3 Vec3::operator+(const Vec3& rhs) const {
#ifdef EDGE_ARCH_X64
    return Vec3(_mm_add_ps(simd, rhs.simd));
#elif defined(EDGE_ARCH_ARM64)
    return Vec3(vaddq_f32(simd, rhs.simd));
#endif
}

Vec3 Vec3::operator-(const Vec3& rhs) const {
#ifdef EDGE_ARCH_X64
    return Vec3(_mm_sub_ps(simd, rhs.simd));
#elif defined(EDGE_ARCH_ARM64)
    return Vec3(vsubq_f32(simd, rhs.simd));
#endif
}

Vec3 Vec3::operator*(float scalar) const {
#ifdef EDGE_ARCH_X64
    return Vec3(_mm_mul_ps(simd, _mm_set1_ps(scalar)));
#elif defined(EDGE_ARCH_ARM64)
    return Vec3(vmulq_n_f32(simd, scalar));
#endif
}

Vec3 Vec3::operator*(const Vec3& rhs) const {
#ifdef EDGE_ARCH_X64
    return Vec3(_mm_mul_ps(simd, rhs.simd));
#elif defined(EDGE_ARCH_ARM64)
    return Vec3(vmulq_f32(simd, rhs.simd));
#endif
}

} // namespace edge::math