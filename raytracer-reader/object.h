#pragma once

#include "triangle.h"
#include "material.h"
#include "sphere.h"
#include "vector.h"

#include <array>

struct Object {
    const Material* material = nullptr;
    Triangle polygon;
    std::array<Vector, 3> normals{};
    std::array<bool, 3> has_normal{false, false, false};

    const Vector* GetNormal(size_t index) const {
        if (!has_normal[index]) {
            return nullptr;
        }
        return &normals[index];
    }
};

struct SphereObject {
    const Material* material = nullptr;
    Sphere sphere;
};
