#include "Vec2.h"
#include <cmath>

namespace edge::math {

float Vec2::Length() const {
    return std::sqrt(Dot(*this, *this));
}

Vec2 Vec2::Normalize() const {
    float len = Length();
    if (len > 1e-6f) {
        float invLen = 1.0f / len;
        return Vec2(x * invLen, y * invLen);
    }
    return Vec2(0.0f, 0.0f);
}

} // namespace edge::math