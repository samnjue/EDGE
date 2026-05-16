#pragma once
#include "Vec3.h"

namespace edge::math {

class Spline {
  public:
    // Cubic Bezier position at t
    static Vec3 Bezier(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t);

    // Cubic Bezier tangent at t (first derivative)
    static Vec3 BezierTangent(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t);

    // Catmull-Rom position at t; interpolates p1→p2 with p0,p3 as tangents
    static Vec3 CatmullRom(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t);

    // Catmull-Rom tangent at t
    static Vec3 CatmullRomTangent(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t);
};

} // namespace edge::math