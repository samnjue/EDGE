#pragma once
#include "MathBase.h"

namespace edge::math {

struct Vec2 {
    union {
        struct {
            float x, y;
        };
        struct {
            float u, v;
        }; // For texture coordinates
        float data[2];
    };

    // Constructors
    Vec2() = default;
    Vec2(float _x, float _y) : x(_x), y(_y) {}

    // Core Operations
    static float Dot(const Vec2& a, const Vec2& b) { return a.x * b.x + a.y * b.y; }
    float Length() const;
    Vec2 Normalize() const;

    // Operator Overloads
    Vec2 operator+(const Vec2& rhs) const { return Vec2(x + rhs.x, y + rhs.y); }
    Vec2 operator-(const Vec2& rhs) const { return Vec2(x - rhs.x, y - rhs.y); }
    Vec2 operator*(float scalar) const { return Vec2(x * scalar, y * scalar); }
    Vec2 operator*(const Vec2& rhs) const { return Vec2(x * rhs.x, y * rhs.y); }
};

} // namespace edge::math