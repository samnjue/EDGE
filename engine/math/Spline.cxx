#include "Spline.h"
#include <cassert>

namespace edge::math {

// Cubic Bezier
// (1-t)^3 p0 + 3(1-t)^2 t p1 + 3(1-t) t^2 p2 + t^3 p3
Vec3 Spline::Bezier(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t) {
    assert(t >= 0.0f && t <= 1.0f);

    float u = 1.0f - t;
    float tt = t * t;
    float uu = u * u;

    return (p0 * (uu * u)) + (p1 * (3.0f * uu * t)) + (p2 * (3.0f * u * tt)) + (p3 * (tt * t));
}

// Bezier Tangent
// 3(1-t)^2 (p1-p0) + 6(1-t)t (p2-p1) + 3t^2 (p3-p2)
Vec3 Spline::BezierTangent(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t) {
    assert(t >= 0.0f && t <= 1.0f);

    float u = 1.0f - t;
    float uu = u * u;
    float tt = t * t;

    return ((p1 - p0) * (3.0f * uu)) + ((p2 - p1) * (6.0f * u * t)) + ((p3 - p2) * (3.0f * tt));
}

// Catmull-Rom
// 0.5 * [2p1 + (p2-p0)t + (2p0-5p1+4p2-p3)t^2 + (-p0+3p1-3p2+p3)t^3]
Vec3 Spline::CatmullRom(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t) {
    assert(t >= 0.0f && t <= 1.0f);

    float tt = t * t;
    float ttt = tt * t;

    float w0 = -0.5f * ttt + tt - 0.5f * t;
    float w1 = 1.5f * ttt - 2.5f * tt + 1.0f;
    float w2 = -1.5f * ttt + 2.0f * tt + 0.5f * t;
    float w3 = 0.5f * ttt - 0.5f * tt;

    return (p0 * w0) + (p1 * w1) + (p2 * w2) + (p3 * w3);
}


// Catmull-Rom Tangent
// 0.5 * [(p2-p0) + 2(2p0-5p1+4p2-p3)t + 3(-p0+3p1-3p2+p3)t^2]
Vec3 Spline::CatmullRomTangent(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t) {
    assert(t >= 0.0f && t <= 1.0f);

    float tt = t * t;

    float w0 = -1.5f * tt + 2.0f * t - 0.5f;
    float w1 = 4.5f * tt - 5.0f * t;
    float w2 = -4.5f * tt + 4.0f * t + 0.5f;
    float w3 = 1.5f * tt - 1.0f * t;

    return (p0 * w0) + (p1 * w1) + (p2 * w2) + (p3 * w3);
}


} // namespace edge::math