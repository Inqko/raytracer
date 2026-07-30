#pragma once

#include <array>
#include <cmath>
#include <cstddef>

//координаты и направление
class Vector {
public:
    Vector() {
        data_[0] = 0;
        data_[1] = 0;
        data_[2] = 0;
    };
    Vector(double x, double y, double z) {
        data_[0] = x;
        data_[1] = y;
        data_[2] = z;
    };

    double& operator[](size_t ind) {  // для конст и для не конст объектов два разных
        return data_[ind];
    };
    double operator[](size_t ind) const {
        return data_[ind];
    };

    void Normalize() {
        double sum = sqrt(data_[0] * data_[0] + data_[1] * data_[1] + data_[2] * data_[2]);

        if (sum != 0) {
            data_[0] = data_[0] / sum;
            data_[1] = data_[1] / sum;
            data_[2] = data_[2] / sum;
        }
    };

private:
    std::array<double, 3> data_;
};

Vector operator-(const Vector& a, const Vector& b) {
    return Vector{a[0] - b[0], a[1] - b[1], a[2] - b[2]};
};

Vector operator+(const Vector& a, const Vector& b) {
    return Vector{a[0] + b[0], a[1] + b[1], a[2] + b[2]};
};

Vector operator*(double skal, const Vector& a) {
    return Vector{a[0] * skal, a[1] * skal, a[2] * skal};
};

Vector operator*(const Vector& a, double skal) {
    return Vector{a[0] * skal, a[1] * skal, a[2] * skal};
};

double DotProduct(const Vector& a, const Vector& b) { // скалярное
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
};

Vector CrossProduct(const Vector& a, const Vector& b) { // векторное
    const Vector res{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
                     a[0] * b[1] - a[1] * b[0]};
    return res;
};

double Length(const Vector& v) {
    return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
};
