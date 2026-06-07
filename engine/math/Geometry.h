#pragma once
#include <cmath>
#include "Mat4.h"
#include "Vec3.h"

namespace edge::math {

struct Ray {
    Vec3 origin;
    Vec3 direction;
    Vec3 invDirection;

    Ray(const Vec3& orig, const Vec3& dir) : origin(orig), direction(dir.Normalize()) {
        float invX = std::abs(direction.x) < 1e-6f ? 1e6f : 1.0f / direction.x;
        float invY = std::abs(direction.y) < 1e-6f ? 1e6f : 1.0f / direction.y;
        float invZ = std::abs(direction.z) < 1e-6f ? 1e6f : 1.0f / direction.z;

        invDirection = Vec3(invX, invY, invZ);
    }
};

struct alignas(16) AABB {
    Vec3 min;
    Vec3 max;

    AABB() : min(Vec3(float_max(), float_max(), float_max())), max(Vec3(float_min(), float_min(), float_min())) {}
    AABB(const Vec3& mMin, const Vec3& mMax) : min(mMin), max(mMax) {}

    // Utilities
    void Encapsulate(const Vec3& point);
    bool Contains(const Vec3& point) const;
    bool Intersects(const Ray& ray, float& outT) const;

  private:
    static constexpr float float_max() { return 3.402823466e+38f; }
    static constexpr float float_min() { return -3.402823466e+38f; }
};

} // namespace edge::math