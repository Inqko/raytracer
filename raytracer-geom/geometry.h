#pragma once
#include "vector.h"
#include "sphere.h"
#include "intersection.h"
#include "triangle.h"
#include "ray.h"
#include <optional>
#include <cmath>

std::optional<Intersection> GetIntersection(const Ray& ray, const Sphere& sphere) { // пересечение луча со сферой
    const Vector& origin = ray.GetOrigin();
    const Vector& direction = ray.GetDirection();

    Vector oc = origin - sphere.GetCenter(); // вектор от центра сферы к началу луча
    double b = 2.0 * DotProduct(oc, direction);
    double c = DotProduct(oc, oc) - sphere.GetRadius() * sphere.GetRadius();
    double discriminant = b * b - 4.0 * c;

    if (discriminant < 0) {
        return std::nullopt; // если не пересекает
    }

    double sqrt_d = std::sqrt(discriminant);
    double t0 = (-b - sqrt_d) / 2.0;  // две точки пересечения
    double t1 = (-b + sqrt_d) / 2.0;

    double t;
    if (t0 > 1e-8) {
        t = t0;
    } else if (t1 > 1e-8) {
        t = t1;
    } else {
        return std::nullopt;
    }

    Vector position = origin + direction * t; // точка пересечения
    Vector normal = position - sphere.GetCenter();
    normal.Normalize();

    if (DotProduct(normal, direction) > 0) { // разворот нормали в сторону луча
        normal = normal * (-1.0);
    }

    return Intersection(position, normal, t);
}

std::optional<Intersection> GetIntersection(const Ray& ray, const Triangle& triangle) { // пересечение луча с треугольником
    const Vector& origin = ray.GetOrigin();
    const Vector& direction = ray.GetDirection();

    Vector edge1 = triangle[1] - triangle[0]; // два вектора задают плоскость треугольника
    Vector edge2 = triangle[2] - triangle[0];

    Vector ray_cross_e2 = CrossProduct(direction, edge2); // проверка параллельности луча
    double det = DotProduct(edge1, ray_cross_e2);

    if (std::fabs(det) < 1e-8) { // если почти ноль луч параллелен
        return std::nullopt;
    }


    // дальше вычисление барицентрических координат u v нужно чтобы u >= 0 v >= 0 u + b <= 1 чтобы луч пересек треуг
    double inv_det = 1.0 / det;
    Vector s = origin - triangle[0];
    double u = inv_det * DotProduct(s, ray_cross_e2);
    if (u < 0.0 || u > 1.0) {
        return std::nullopt;
    }

    Vector s_cross_e1 = CrossProduct(s, edge1);
    double v = inv_det * DotProduct(direction, s_cross_e1);
    if (v < 0.0 || u + v > 1.0) {
        return std::nullopt;
    }

    double t = inv_det * DotProduct(edge2, s_cross_e1);
    if (t < 1e-8) {
        return std::nullopt;
    }

    Vector position = origin + direction * t; // точка пересечения
    Vector normal = CrossProduct(edge1, edge2);
    normal.Normalize();

    if (DotProduct(normal, direction) > 0) { //разворот нормали к лучу
        normal = normal * (-1.0);
    }

    return Intersection(position, normal, t);
}

Vector Reflect(const Vector& ray, const Vector& normal) { // вычисление направления луча после зеркального отражения
    return ray - normal * (2.0 * DotProduct(ray, normal));
}

std::optional<Vector> Refract(const Vector& ray, const Vector& normal, double eta) { // направление после прозрачной поверхности
    double cos_theta_i = DotProduct(ray, normal);
    double k = 1.0 - eta * eta * (1.0 - cos_theta_i * cos_theta_i);

    if (k < 0.0) {
        return std::nullopt; // если полное внутреннее отражение
    }

    return ray * eta - normal * (eta * cos_theta_i + std::sqrt(k));
}

Vector GetBarycentricCoords(const Triangle& triangle, const Vector& point) { // вычисление барицентрических координат
    Vector v0 = triangle[1] - triangle[0];
    Vector v1 = triangle[2] - triangle[0];
    Vector v2 = point - triangle[0];

    double d00 = DotProduct(v0, v0);
    double d01 = DotProduct(v0, v1);
    double d11 = DotProduct(v1, v1);
    double d20 = DotProduct(v2, v0);
    double d21 = DotProduct(v2, v1);

    double denom = d00 * d11 - d01 * d01;

    double v = (d11 * d20 - d01 * d21) / denom;
    double w = (d00 * d21 - d01 * d20) / denom;
    double u = 1.0 - v - w;

    return Vector(u, v, w);
}
