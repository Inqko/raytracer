#pragma once

#include "options/camera_options.h"
#include "options/render_options.h"
#include "image.h"
#include "scene.h"
#include "geometry.h"

#include <filesystem>
#include <optional>
#include <cmath>
#include <algorithm>
#include <vector>
#include <stdexcept>

const double kBias = 1e-4;

Vector Normalized(const Vector& v) {
    Vector result = v;
    result.Normalize();
    return result;
}

Vector Multiply(const Vector& a, const Vector& b) {
    return Vector(a[0] * b[0], a[1] * b[1], a[2] * b[2]);
}

struct ClosestHit {
    Intersection intersection;
    const Material* material;
    bool entering;
    Vector shading_normal;
};

Vector ComputeShadingNormal(const Object& object, const Intersection& hit) { // нормаль в точке пересечения луча с треугольником
    if (object.GetNormal(0) && object.GetNormal(1) && object.GetNormal(2)) {
        Vector bary = GetBarycentricCoords(object.polygon, hit.GetPosition()); // насколько точка пересечения близка к вершинам
        Vector n0 = *object.GetNormal(0);
        Vector n1 = *object.GetNormal(1);
        Vector n2 = *object.GetNormal(2);
        Vector normal = n0 * bary[0] + n1 * bary[1] + n2 * bary[2];
        normal.Normalize();
        return normal;
    }
    return hit.GetNormal();
}

std::optional<ClosestHit> FindClosestHit(const Ray& ray, const Scene& scene) {  // найти ближайшее пересечение с объктом луча
    std::optional<ClosestHit> closest;

    for (const auto& object : scene.GetObjects()) { // перебор всех треугольников
        auto hit = GetIntersection(ray, object.polygon);
        if (hit && (!closest || hit->GetDistance() < closest->intersection.GetDistance())) { // -> обращение к объекту хит (*hit).Getdistance
            bool entering = true;

            Vector shading_normal = ComputeShadingNormal(object, *hit);
            if (DotProduct(shading_normal, ray.GetDirection()) > 0) { // нормаль должна быть повернута к лучу
                shading_normal = shading_normal * -1.0;
            }

            closest = ClosestHit{*hit, object.material, entering, shading_normal};
        }
    }

    for (const auto& sphere_object : scene.GetSphereObjects()) { // перебор сфер
        auto hit = GetIntersection(ray, sphere_object.sphere);
        if (hit && (!closest || hit->GetDistance() < closest->intersection.GetDistance())) {

            Vector raw_normal = hit->GetPosition() - sphere_object.sphere.GetCenter(); // вектор от центра к поверхности
            bool entering = DotProduct(raw_normal, ray.GetDirection()) <= 0;
            closest = ClosestHit{*hit, sphere_object.material, entering, hit->GetNormal()};
        }
    }

    return closest;
}

Ray MakeCameraRay(int x, int y, const CameraOptions& camera_options) { // базис камеры
    Vector forward = Normalized(camera_options.look_to - camera_options.look_from); // куда смотрит камера

    Vector up(0, 1, 0);
    Vector right;
    if (std::fabs(DotProduct(forward, up)) > 0.999) {
        right = Vector(1, 0, 0);
    } else {
        right = Normalized(CrossProduct(forward, up));
    }
    Vector true_up = CrossProduct(right, forward);

    double scale = std::tan(camera_options.fov / 2);
    double aspect = static_cast<double>(camera_options.screen_width) / //соотношение сторон
                    static_cast<double>(camera_options.screen_height);

    double screen_x = (2.0 * (x + 0.5) / camera_options.screen_width - 1.0) * scale * aspect; // положение пикселя на экране
    double screen_y = (1.0 - 2.0 * (y + 0.5) / camera_options.screen_height) * scale;

    Vector direction = right * screen_x + true_up * screen_y + forward; // направление луча
    return Ray(camera_options.look_from, direction);
}

bool IsInShadow(const Vector& position, const Vector& light_position, const Scene& scene) { // если между точкой и светом есть объект истончик не учитывается
    Vector to_light = light_position - position;
    double distance_to_light = Length(to_light);
    Vector direction = Normalized(to_light);

    Ray shadow_ray(position + direction * kBias, direction);
    auto hit = FindClosestHit(shadow_ray, scene);

    return hit && hit->intersection.GetDistance() < distance_to_light;
}

Vector TraceRay(const Ray& ray, const Scene& scene, int depth) {
    // нужно найти ближайшее пересечение потом посчитать освещение
    // посчитать тени
    // добавить тот свет что отражается + преломление


    auto hit = FindClosestHit(ray, scene);
    if (!hit) {
        return Vector(0, 0, 0);
    }

    const Material* material = hit->material;
    Vector position = hit->intersection.GetPosition();
    Vector normal = hit->shading_normal;

    Vector diffuse_sum(0, 0, 0); // накопитель освещения
    Vector specular_sum(0, 0, 0); // блики

    for (const auto& light : scene.GetLights()) {
        if (IsInShadow(position, light.position, scene)) {
            continue;
        }

        Vector light_dir = Normalized(light.position - position); // насколько поверхность повернута к источнику 1 0
        double diffuse_coef = std::max(0.0, DotProduct(light_dir, normal));
        diffuse_sum = diffuse_sum + light.intensity * diffuse_coef; //интенсивность источника

        Vector reflected_light = Reflect(light_dir * -1.0, normal); // блик
        Vector view_dir = ray.GetDirection() * -1.0;
        double specular_coef = std::max(0.0, DotProduct(view_dir, reflected_light)); // насколько отраженный свет направлен к камере
        double specular_pow = std::pow(specular_coef, material->specular_exponent);
        specular_sum = specular_sum + light.intensity * specular_pow;
    }

    double al0 = material->albedo[0]; // освещение
    double al1 = material->albedo[1]; // отражение
    double al2 = material->albedo[2]; // преломление

    // считается цвет а потом складывается с фоновым освещением
    Vector color = al0 * (Multiply(material->diffuse_color, diffuse_sum) +
                          Multiply(material->specular_color, specular_sum));
    color = color + material->ambient_color + material->intensity;

    if (depth <= 0) {
        return color;
    }

    if (hit->entering && al1 > 0) { // если материал может отражать
        Vector reflect_dir = Reflect(ray.GetDirection(), normal);
        Ray reflect_ray(position + reflect_dir * kBias, reflect_dir);
        Vector reflect_color = TraceRay(reflect_ray, scene, depth - 1);  // создается отраженное направление новый луч смещается и уходим в рекурсию считаем нвоый цвет
        color = color + al1 * reflect_color;
    }

    if (al2 > 0) { //если прозрачный преломление
        double eta = hit->entering ? 1.0 / material->refraction_index : material->refraction_index;

        auto refract_dir = Refract(ray.GetDirection(), normal, eta);
        if (refract_dir) {
            Ray refract_ray(position + (*refract_dir) * kBias, *refract_dir);
            Vector refract_color = TraceRay(refract_ray, scene, depth - 1);

            double actual_al2 = hit->entering ? al2 : 1.0;
            color = color + actual_al2 * refract_color;
        }
    }

    return color;
}


// близкие объекты должны выглядеть темнее дальние светлее
Image RenderDepth(const Scene& scene, const CameraOptions& camera_options) { // определяет глубину по насыщенности серого оттенка
    int width = camera_options.screen_width;
    int height = camera_options.screen_height;

    std::vector<std::vector<std::optional<double>>> distances( // для каждого пикселя храню расстояние до объекта или 0 если не попал луч
        height, std::vector<std::optional<double>>(width));

    double max_distance = 0;

    for (int y = 0; y < height; ++y) { // первый проход собираем расстояния
        for (int x = 0; x < width; ++x) {
            Ray ray = MakeCameraRay(x, y, camera_options);
            auto hit = FindClosestHit(ray, scene);
            if (hit) {
                double distance = hit->intersection.GetDistance();
                distances[y][x] = distance;
                max_distance = std::max(max_distance, distance);
            }
        }
    }

    Image image(width, height);
    for (int y = 0; y < height; ++y) { // второй проход получаем цвета из расстояний
        for (int x = 0; x < width; ++x) {
            double value = 1.0;
            if (distances[y][x]) {
                value = *distances[y][x] / max_distance;
            }
            int color = static_cast<int>(value * 255);
            image.SetPixel({color, color, color}, y, x); // создаем изображение
        }
    }

    return image;
}

// создание изображения цвет каждого пикслея показывает направление нормали поверхности
// чтобы проверить правильно ли работает
Image RenderNormal(const Scene& scene, const CameraOptions& camera_options) {
    int width = camera_options.screen_width;
    int height = camera_options.screen_height;

    Image image(width, height);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Ray ray = MakeCameraRay(x, y, camera_options);
            auto hit = FindClosestHit(ray, scene);

            Vector value(0, 0, 0); // если луч никуда не попал пиксель будет черный
            if (hit) {
                Vector normal = hit->shading_normal;
                value = normal * 0.5 + Vector(0.5, 0.5, 0.5);// перевод нормали в цвет
            }

            int r = static_cast<int>(value[0] * 255);
            int g = static_cast<int>(value[1] * 255);
            int b = static_cast<int>(value[2] * 255);
            image.SetPixel({r, g, b}, y, x);
        }
    }

    return image;
}

Image RenderFull(const Scene& scene, const CameraOptions& camera_options,
                 const RenderOptions& render_options) {
    int width = camera_options.screen_width;
    int height = camera_options.screen_height;

    std::vector<std::vector<Vector>> colors(height, std::vector<Vector>(width, Vector(0, 0, 0))); // все пиксели

    double max_value = 0; // максимальная яркость

    for (int y = 0; y < height; ++y) {  // для каждого пикселя создать луч выбрать цвет записать пиксель
        for (int x = 0; x < width; ++x) {
            Ray ray = MakeCameraRay(x, y, camera_options);
            Vector color = TraceRay(ray, scene, render_options.depth);
            colors[y][x] = color;

            max_value = std::max({max_value, color[0], color[1], color[2]});
        }
    }

    if (max_value == 0) { // защита от деления на ноль
        max_value = 1.0;
    }

    Image image(width, height);
    for (int y = 0; y < height; ++y) { // второй проход использует максимальную яркость для тон мапинга пикселей
        for (int x = 0; x < width; ++x) {
            Vector value = colors[y][x];

            double r = value[0] * (1 + value[0] / (max_value * max_value)) / (1 + value[0]);
            double g = value[1] * (1 + value[1] / (max_value * max_value)) / (1 + value[1]);
            double b = value[2] * (1 + value[2] / (max_value * max_value)) / (1 + value[2]);

            r = std::pow(r, 1.0 / 2.2);
            g = std::pow(g, 1.0 / 2.2);
            b = std::pow(b, 1.0 / 2.2);

            int red = static_cast<int>(r * 255);
            int green = static_cast<int>(g * 255);
            int blue = static_cast<int>(b * 255);

            image.SetPixel({red, green, blue}, y, x);
        }
    }

    return image;
}

Image Render(const std::filesystem::path& path, const CameraOptions& camera_options,
             const RenderOptions& render_options) {  // прочитать сцену выбрать режим и запустить рендер
    Scene scene = ReadScene(path);

    if (render_options.mode == RenderMode::kDepth) {
        return RenderDepth(scene, camera_options);
    }
    if (render_options.mode == RenderMode::kNormal) {
        return RenderNormal(scene, camera_options);
    }

    return RenderFull(scene, camera_options, render_options);
}
