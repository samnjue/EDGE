#include "Geometry.h"
#include <algorithm>

namespace edge::math {

void AABB::Encapsulate(const Vec3& point) {
    min.x = std::min(min.x, point.x);
    min.y = std::min(min.y, point.y);
    min.z = std::min(min.z, point.z);

    max.x = std::max(max.x, point.x);
    max.y = std::max(max.y, point.y);
    max.z = std::max(max.z, point.z);
}

bool AABB::Contains(const Vec3& point) const {
    return (point.x >= min.x && point.x <= max.x) && (point.y >= min.y && point.y <= max.y) &&
           (point.z >= min.z && point.z <= max.z);
}

bool AABB::Intersects(const Ray& ray, float& outT) const {
    float t1 = (min.x - ray.origin.x) * ray.invDirection.x;
    float t2 = (max.x - ray.origin.x) * ray.invDirection.x;
    float t3 = (min.y - ray.origin.y) * ray.invDirection.y;
    float t4 = (max.y - ray.origin.y) * ray.invDirection.y;
    float t5 = (min.z - ray.origin.z) * ray.invDirection.z;
    float t6 = (max.z - ray.origin.z) * ray.invDirection.z;

    float tmin = std::max(std::max(std::min(t1, t2), std::min(t3, t4)), std::min(t5, t6));
    float tmax = std::min(std::min(std::max(t1, t2), std::max(t3, t4)), std::max(t5, t6));

    if (tmax < 0 || tmin > tmax) { return false; }

    outT = tmin;
    return true;
}

} // namespace edge::math