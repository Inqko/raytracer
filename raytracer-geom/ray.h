#pragma once

#include "vector.h"

// начало и направление
class Ray {
public:
    // через список инициализации
    Ray(const Vector& origin, const Vector& direction) : origin_(origin), direction_(direction) {
        direction_.Normalize();
    }

    const Vector& GetOrigin() const {
        return origin_;
    };
    const Vector& GetDirection() const {
        return direction_;
    };

private:
    Vector origin_;
    Vector direction_;
};
