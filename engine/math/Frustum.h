#pragma once
#include "Geometry.h"
#include "Mat4.h"
#include "Vec3.h"
#include "Vec4.h"

namespace edge::math {

struct Plane {
    Vec3 normal;
    float d; // n·p + d = 0; |d| is origin distance once normalized

    Plane() : normal(0.0f, 1.0f, 0.0f), d(0.0f) {}
    Plane(float a, float b, float c, float _d);

    void Normalize();
    float DotCoordinate(const Vec3& point) const;
};

struct Frustum {
    Plane planes[6];

    Frustum() = default;

    // Gribb-Hartmann extraction from column-major VP
    static Frustum FromViewProjection(const Mat4& viewProjection);

    // Culling tests
    bool IsPointVisible(const Vec3& point) const;
    bool IsAABBVisible(const AABB& box) const;
};

} // namespace edge::math