#include "Mat4.h"
#include <cmath>

namespace edge::math {

Mat4 Mat4::Multiply(const Mat4& a, const Mat4& b) {
    Mat4 result;
    for (int i = 0; i < 4; ++i) {
        result.cols[i] = (a.cols[0] * b.cols[i].x) + (a.cols[1] * b.cols[i].y) + (a.cols[2] * b.cols[i].z) +
                         (a.cols[3] * b.cols[i].w);
    }
    return result;
}

Vec4 Mat4::Transform(const Vec4& v) const {
    return (cols[0] * v.x) + (cols[1] * v.y) + (cols[2] * v.z) + (cols[3] * v.w);
}

Mat4 Mat4::Scale(float x, float y, float z) {
    Mat4 m = Identity();
    m.cols[0].data[0] = x;
    m.cols[1].data[1] = y;
    m.cols[2].data[2] = z;
    return m;
}

Mat4 Mat4::Transpose(const Mat4& m) {
    Mat4 result;
#ifdef EDGE_ARCH_X64
    __m128 r0 = m.cols[0].simd;
    __m128 r1 = m.cols[1].simd;
    __m128 r2 = m.cols[2].simd;
    __m128 r3 = m.cols[3].simd;

    // Internal execution unit shuffle swap
    _MM_TRANSPOSE4_PS(r0, r1, r2, r3);

    result.cols[0].simd = r0;
    result.cols[1].simd = r1;
    result.cols[2].simd = r2;
    result.cols[3].simd = r3;
#elif defined(EDGE_ARCH_ARM64)
    float32x4x2_t q01 = vtrnq_f32(m.cols[0].simd, m.cols[1].simd);
    float32x4x2_t q23 = vtrnq_f32(m.cols[2].simd, m.cols[3].simd);

    result.cols[0].simd = vcombine_f32(vget_low_f32(q01.val[0]), vget_low_f32(q23.val[0]));
    result.cols[1].simd = vcombine_f32(vget_low_f32(q01.val[1]), vget_low_f32(q23.val[1]));
    result.cols[2].simd = vcombine_f32(vget_high_f32(q01.val[0]), vget_high_f32(q23.val[0]));
    result.cols[3].simd = vcombine_f32(vget_high_f32(q01.val[1]), vget_high_f32(q23.val[1]));
#endif
    return result;
}

Mat4 Mat4::Rotate(float angleRadians, const Vec3& axis) {
    Mat4 m = Identity();
    Vec3 normAxis = axis.Normalize();

    float c = std::cos(angleRadians);
    float s = std::sin(angleRadians);
    float t = 1.0f - c;

    float x = normAxis.x;
    float y = normAxis.y;
    float z = normAxis.z;

    m.cols[0].data[0] = t * x * x + c;
    m.cols[0].data[1] = t * x * y + s * z;
    m.cols[0].data[2] = t * x * z - s * y;

    m.cols[1].data[0] = t * x * y - s * z;
    m.cols[1].data[1] = t * y * y + c;
    m.cols[1].data[2] = t * y * z + s * x;

    m.cols[2].data[0] = t * x * z + s * y;
    m.cols[2].data[1] = t * y * z - s * x;
    m.cols[2].data[2] = t * z * z + c;

    return m;
}

Mat4 Mat4::LookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
    Vec3 zAxis = (eye - target).Normalize();
    Vec3 xAxis = Vec3::Cross(up, zAxis).Normalize();
    Vec3 yAxis = Vec3::Cross(zAxis, xAxis);

    Mat4 orientation = Identity();
    orientation.cols[0] = Vec4(xAxis.x, yAxis.x, zAxis.x, 0.0f);
    orientation.cols[1] = Vec4(xAxis.y, yAxis.y, zAxis.y, 0.0f);
    orientation.cols[2] = Vec4(xAxis.z, yAxis.z, zAxis.z, 0.0f);

    Mat4 translation = Translate(-eye.x, -eye.y, -eye.z);
    return Multiply(orientation, translation);
}

Mat4 Mat4::Perspective(float fovRadians, float aspect, float nearZ, float farZ) {
    Mat4 m;
    float g = 1.0f / std::tan(fovRadians * 0.5f);
    float range = farZ - nearZ;

    m.cols[0] = Vec4(g / aspect, 0.0f, 0.0f, 0.0f);
    m.cols[1] = Vec4(0.0f, g, 0.0f, 0.0f);
    m.cols[2] = Vec4(0.0f, 0.0f, -(farZ) / range, -1.0f);
    m.cols[3] = Vec4(0.0f, 0.0f, -(farZ * nearZ) / range, 0.0f);

    return m;
}

Mat4 Mat4::Inverse(const Mat4& m) {
    // Analytical 4x4 inversion using block sub-determinants
    float sub00 = m.cols[2].data[2] * m.cols[3].data[3] - m.cols[3].data[2] * m.cols[2].data[3];
    float sub01 = m.cols[1].data[2] * m.cols[3].data[3] - m.cols[3].data[2] * m.cols[1].data[3];
    float sub02 = m.cols[1].data[2] * m.cols[2].data[3] - m.cols[2].data[2] * m.cols[1].data[3];
    float sub03 = m.cols[0].data[2] * m.cols[3].data[3] - m.cols[3].data[2] * m.cols[0].data[3];
    float sub04 = m.cols[0].data[2] * m.cols[2].data[3] - m.cols[2].data[2] * m.cols[0].data[3];
    float sub05 = m.cols[0].data[2] * m.cols[1].data[3] - m.cols[1].data[2] * m.cols[0].data[3];
    float sub06 = m.cols[2].data[1] * m.cols[3].data[3] - m.cols[3].data[1] * m.cols[2].data[3];
    float sub07 = m.cols[1].data[1] * m.cols[3].data[3] - m.cols[3].data[1] * m.cols[1].data[3];
    float sub08 = m.cols[1].data[1] * m.cols[2].data[3] - m.cols[2].data[1] * m.cols[1].data[3];
    float sub09 = m.cols[0].data[1] * m.cols[3].data[3] - m.cols[3].data[1] * m.cols[0].data[3];
    float sub10 = m.cols[0].data[1] * m.cols[2].data[3] - m.cols[2].data[1] * m.cols[0].data[3];
    float sub11 = m.cols[0].data[1] * m.cols[1].data[3] - m.cols[1].data[1] * m.cols[0].data[3];
    float sub12 = m.cols[2].data[1] * m.cols[3].data[2] - m.cols[3].data[1] * m.cols[2].data[2];
    float sub13 = m.cols[1].data[1] * m.cols[3].data[2] - m.cols[3].data[1] * m.cols[1].data[2];
    float sub14 = m.cols[1].data[1] * m.cols[2].data[2] - m.cols[2].data[1] * m.cols[1].data[2];
    float sub15 = m.cols[0].data[1] * m.cols[3].data[2] - m.cols[3].data[1] * m.cols[0].data[2];
    float sub16 = m.cols[0].data[1] * m.cols[2].data[2] - m.cols[2].data[1] * m.cols[0].data[2];
    float sub17 = m.cols[0].data[1] * m.cols[1].data[2] - m.cols[1].data[1] * m.cols[0].data[2];

    Mat4 adj;
    adj.cols[0].data[0] = +(m.cols[1].data[1] * sub00 - m.cols[2].data[1] * sub01 + m.cols[3].data[1] * sub02);
    adj.cols[0].data[1] = -(m.cols[0].data[1] * sub00 - m.cols[2].data[1] * sub03 + m.cols[3].data[1] * sub04);
    adj.cols[0].data[2] = +(m.cols[0].data[1] * sub01 - m.cols[1].data[1] * sub03 + m.cols[3].data[1] * sub05);
    adj.cols[0].data[3] = -(m.cols[0].data[1] * sub02 - m.cols[1].data[1] * sub04 + m.cols[2].data[1] * sub05);

    adj.cols[1].data[0] = -(m.cols[1].data[0] * sub00 - m.cols[2].data[0] * sub01 + m.cols[3].data[0] * sub02);
    adj.cols[1].data[1] = +(m.cols[0].data[0] * sub00 - m.cols[2].data[0] * sub03 + m.cols[3].data[0] * sub04);
    adj.cols[1].data[2] = -(m.cols[0].data[0] * sub01 - m.cols[1].data[0] * sub03 + m.cols[3].data[0] * sub05);
    adj.cols[1].data[3] = +(m.cols[0].data[0] * sub02 - m.cols[1].data[0] * sub04 + m.cols[2].data[0] * sub05);

    adj.cols[2].data[0] = +(m.cols[1].data[0] * sub06 - m.cols[2].data[0] * sub07 + m.cols[3].data[0] * sub08);
    adj.cols[2].data[1] = -(m.cols[0].data[0] * sub06 - m.cols[2].data[0] * sub09 + m.cols[3].data[0] * sub10);
    adj.cols[2].data[2] = +(m.cols[0].data[0] * sub07 - m.cols[1].data[0] * sub09 + m.cols[3].data[0] * sub11);
    adj.cols[2].data[3] = -(m.cols[0].data[0] * sub08 - m.cols[1].data[0] * sub10 + m.cols[2].data[0] * sub11);

    adj.cols[3].data[0] = -(m.cols[1].data[0] * sub12 - m.cols[2].data[0] * sub13 + m.cols[3].data[0] * sub14);
    adj.cols[3].data[1] = +(m.cols[0].data[0] * sub12 - m.cols[2].data[0] * sub15 + m.cols[3].data[0] * sub16);
    adj.cols[3].data[2] = -(m.cols[0].data[0] * sub13 - m.cols[1].data[0] * sub15 + m.cols[3].data[0] * sub17);
    adj.cols[3].data[3] = +(m.cols[0].data[0] * sub14 - m.cols[1].data[0] * sub16 + m.cols[2].data[0] * sub17);

    float det = m.cols[0].data[0] * adj.cols[0].data[0] + m.cols[1].data[0] * adj.cols[0].data[1] +
                m.cols[2].data[0] * adj.cols[0].data[2] + m.cols[3].data[0] * adj.cols[0].data[3];

    if (std::abs(det) < 1e-6f) {
        return Identity(); // Safe guard against division by zero
    }

    float invDet = 1.0f / det;
    Mat4 result;
    result.cols[0] = adj.cols[0] * invDet;
    result.cols[1] = adj.cols[1] * invDet;
    result.cols[2] = adj.cols[2] * invDet;
    result.cols[3] = adj.cols[3] * invDet;
    return result;
}

} // namespace edge::math