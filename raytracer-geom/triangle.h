#pragma once

#include "vector.h"

#include <cstddef>

class Triangle {
public:
    Triangle(const Vector& a, const Vector& b, const Vector& c) {
        dots_[0] = a;
        dots_[1] = b;
        dots_[2] = c;
    };

    const Vector& operator[](size_t ind) const {
        return dots_[ind];
    };

    double Area() const {
        return 0.5 * Length(CrossProduct((dots_[1] - dots_[0]), (dots_[2] - dots_[0])));
    };

private:
    std::array<Vector, 3> dots_;
};
