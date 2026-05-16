#pragma once
#include "Vec3.h"
#include "Vec4.h"

namespace edge::math {

// 16-byte aligned array of 4 columns
struct alignas(16) Mat4 {
    Vec4 cols[4];

    Mat4() = default;

    // Base Builders
    static Mat4 Identity() {
        Mat4 m;
        m.cols[0] = Vec4(1.0f, 0.0f, 0.0f, 0.0f);
        m.cols[1] = Vec4(0.0f, 1.0f, 0.0f, 0.0f);
        m.cols[2] = Vec4(0.0f, 0.0f, 1.0f, 0.0f);
        m.cols[3] = Vec4(0.0f, 0.0f, 0.0f, 1.0f);
        return m;
    }

    static Mat4 Translate(float x, float y, float z) {
        Mat4 m = Identity();
        m.cols[3] = Vec4(x, y, z, 1.0f);
        return m;
    }

    static Mat4 Scale(float x, float y, float z);
    static Mat4 Rotate(float angleRadians, const Vec3& axis);

    // Utilities
    static Mat4 Transpose(const Mat4& m);
    static Mat4 Inverse(const Mat4& m);

    // Camera Views & Projections
    static Mat4 LookAt(const Vec3& eye, const Vec3& target, const Vec3& up);
    static Mat4 Perspective(float fovRadians, float aspect, float nearZ, float farZ);

    // Core Mathematical Operations
    static Mat4 Multiply(const Mat4& a, const Mat4& b);
    Vec4 Transform(const Vec4& v) const;
};

} // namespace edge::math