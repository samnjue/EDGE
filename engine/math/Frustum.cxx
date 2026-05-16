#include "Frustum.h"
#include <cmath>

namespace edge::math {

Plane::Plane(float a, float b, float c, float _d) : normal(a, b, c), d(_d) {
    Normalize();
}

void Plane::Normalize() {
    float len = normal.Length();
    if (len > 1e-6f) {
        float invLen = 1.0f / len;
        normal = normal * invLen;
        d *= invLen;
    }
}

float Plane::DotCoordinate(const Vec3& point) const {
    return Vec3::Dot(normal, point) + d;
}

Frustum Frustum::FromViewProjection(const Mat4& vp) {
    Frustum f;

    // Column-major VP; each plane is a row-combination (col3 ± col*)
    // NOTE: Near plane assumes DirectX/Vulkan clip space (0 ≤ z ≤ w).
    //       For OpenGL (-w ≤ z ≤ w), use col3 + col2 instead.

    // Left
    f.planes[0] = Plane(vp.cols[0].w + vp.cols[0].x, vp.cols[1].w + vp.cols[1].x, vp.cols[2].w + vp.cols[2].x,
                        vp.cols[3].w + vp.cols[3].x);
    // Right
    f.planes[1] = Plane(vp.cols[0].w - vp.cols[0].x, vp.cols[1].w - vp.cols[1].x, vp.cols[2].w - vp.cols[2].x,
                        vp.cols[3].w - vp.cols[3].x);
    // Bottom
    f.planes[2] = Plane(vp.cols[0].w + vp.cols[0].y, vp.cols[1].w + vp.cols[1].y, vp.cols[2].w + vp.cols[2].y,
                        vp.cols[3].w + vp.cols[3].y);
    // Top
    f.planes[3] = Plane(vp.cols[0].w - vp.cols[0].y, vp.cols[1].w - vp.cols[1].y, vp.cols[2].w - vp.cols[2].y,
                        vp.cols[3].w - vp.cols[3].y);
    // Near
    f.planes[4] = Plane(vp.cols[0].z, vp.cols[1].z, vp.cols[2].z, vp.cols[3].z);
    // Far
    f.planes[5] = Plane(vp.cols[0].w - vp.cols[0].z, vp.cols[1].w - vp.cols[1].z, vp.cols[2].w - vp.cols[2].z,
                        vp.cols[3].w - vp.cols[3].z);

    return f;
}

bool Frustum::IsPointVisible(const Vec3& point) const {
    for (int i = 0; i < 6; ++i) {
        if (planes[i].DotCoordinate(point) < 0.0f) {
            return false; // Behind plane; outside frustum
        }
    }
    return true;
}

bool Frustum::IsAABBVisible(const AABB& box) const {
    for (int i = 0; i < 6; ++i) {
        Vec3 positiveVertex = box.min;
        if (planes[i].normal.x >= 0) positiveVertex.x = box.max.x;
        if (planes[i].normal.y >= 0) positiveVertex.y = box.max.y;
        if (planes[i].normal.z >= 0) positiveVertex.z = box.max.z;

        if (planes[i].DotCoordinate(positiveVertex) < 0.0f) {
            return false; // Positive vertex behind plane; box culled
        }
    }
    return true;
}

} // namespace edge::math