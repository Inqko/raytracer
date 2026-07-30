#pragma once

#include "vector.h"

#include <string>

struct Material {
    std::string name;
    Vector ambient_color; // постоянный цвет
    Vector diffuse_color; // основной матовый
    Vector specular_color; // блики
    Vector intensity; // собственное свечение
    double specular_exponent; // резкость блика Ns
    double refraction_index; // показатель приломления Ni
    Vector albedo; // коэф альбедо внутри локальное освещение отржаение преломление
};
