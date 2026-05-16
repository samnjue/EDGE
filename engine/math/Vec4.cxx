#include "Vec4.h"
#include <cmath>

namespace edge::math {

float Vec4::Dot(const Vec4& a, const Vec4& b) {
#ifdef EDGE_ARCH_X64
    // 0xFF: dot(X,Y,Z,W), result in all slots
    __m128 dp = _mm_dp_ps(a.simd, b.simd, 0xFF);
    return _mm_cvtss_f32(dp);
#elif defined(EDGE_ARCH_ARM64)
    float32x4_t mul = vmulq_f32(a.simd, b.simd);
    return vaddvq_f32(mul);
#endif
}

float Vec4::Length() const {
    return std::sqrt(Dot(*this, *this));
}

Vec4 Vec4::Normalize() const {
#ifdef EDGE_ARCH_X64
    __m128 dp = _mm_dp_ps(simd, simd, 0xFF);
    __m128 x0 = _mm_rsqrt_ps(dp);

    // 1-step Newton-Raphson rsqrt refinement
    __m128 half_dp = _mm_mul_ps(dp, _mm_set1_ps(0.5f));
    __m128 x0_sq = _mm_mul_ps(x0, x0);
    __m128 step = _mm_sub_ps(_mm_set1_ps(1.5f), _mm_mul_ps(half_dp, x0_sq));
    __m128 x1 = _mm_mul_ps(x0, step);

    return Vec4(_mm_mul_ps(simd, x1));
#elif defined(EDGE_ARCH_ARM64)
    float32x4_t mul = vmulq_f32(simd, simd);
    float32x4_t dp = vdupq_n_f32(vaddvq_f32(mul));

    // Initial estimate
    float32x4_t x0 = vrsqrteq_f32(dp);

    // Newton-Raphson step natively calculates: 1.5 - (0.5 * dp * x0 * x0)
    float32x4_t step = vrsqrtsq_f32(vmulq_f32(x0, x0), dp);
    float32x4_t x1 = vmulq_f32(x0, step);

    return Vec4(vmulq_f32(simd, x1));
#endif
}

} // namespace edge::math