#pragma once

#include "material.h"
#include "vector.h"
#include "object.h"
#include "light.h"

#include <vector>
#include <unordered_map>
#include <string>
#include <filesystem>
#include <fstream>

class Scene {
public:
    const std::vector<Object>& GetObjects() const {
        return objects_;
    }
    const std::vector<SphereObject>& GetSphereObjects() const {
        return spheres_;
    }
    const std::vector<Light>& GetLights() const {
        return lights_;
    }
    const std::unordered_map<std::string, Material>& GetMaterials() const {
        return materials_;
    }

private:
    friend Scene ReadScene(const std::filesystem::path& path);

    std::vector<Object> objects_; // треугольники
    std::vector<SphereObject> spheres_; // сферы
    std::vector<Light> lights_;
    std::unordered_map<std::string, Material> materials_;
};

struct FaceVertexIndex {
    int vertex_index;
    int normal_index;
    bool has_normal;
};

FaceVertexIndex ParseFaceVertex(const std::string& token, int num_vertices, int num_normals) { // для удобного чтения f строк
    int vertex_index = 0;
    int normal_index = 0;
    bool has_normal = false;

    size_t first_slash = token.find('/');
    if (first_slash == std::string::npos) {
        vertex_index = std::stoi(token);
    } else {
        vertex_index = std::stoi(token.substr(0, first_slash));
        size_t second_slash = token.find('/', first_slash + 1);
        if (second_slash != std::string::npos) {
            std::string normal_part = token.substr(second_slash + 1);
            if (!normal_part.empty()) {
                normal_index = std::stoi(normal_part);
                has_normal = true;
            }
        }
    }

    if (vertex_index < 0) {
        vertex_index = num_vertices + vertex_index + 1;
    }
    if (has_normal && normal_index < 0) {
        normal_index = num_normals + normal_index + 1;
    }

    FaceVertexIndex result;
    result.vertex_index = vertex_index;
    result.normal_index = normal_index;
    result.has_normal = has_normal;
    return result;
}

std::unordered_map<std::string, Material> ReadMaterials(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("ошибка чтения файла");
    }

    std::unordered_map<std::string, Material> materials;
    Material* current = nullptr;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string token;
        if (!(iss >> token)) {
            continue;
        }
        if (token[0] == '#') {
            continue;
        }

        if (token == "newmtl") {
            std::string name;
            iss >> name;

            // по дефолту
            Material material;
            material.name = name;
            material.ambient_color = Vector(0, 0, 0);
            material.diffuse_color = Vector(0, 0, 0);
            material.specular_color = Vector(0, 0, 0);
            material.intensity = Vector(0, 0, 0);
            material.specular_exponent = 1.0;
            material.refraction_index = 1.0;
            material.albedo = Vector(1, 0, 0);

            materials[name] = material; // создаем материал
            current = &materials[name];
        } else if (token == "Ka" && current != nullptr) {
            double x, y, z;
            iss >> x >> y >> z;
            current->ambient_color = Vector(x, y, z);
        } else if (token == "Kd" && current != nullptr) {
            double x, y, z;
            iss >> x >> y >> z;
            current->diffuse_color = Vector(x, y, z);
        } else if (token == "Ks" && current != nullptr) {
            double x, y, z;
            iss >> x >> y >> z;
            current->specular_color = Vector(x, y, z);
        } else if (token == "Ke" && current != nullptr) {
            double x, y, z;
            iss >> x >> y >> z;
            current->intensity = Vector(x, y, z);
        } else if (token == "al" && current != nullptr) {
            double x, y, z;
            iss >> x >> y >> z;
            current->albedo = Vector(x, y, z);
        } else if (token == "Ns" && current != nullptr) {
            iss >> current->specular_exponent;
        } else if (token == "Ni" && current != nullptr) {
            iss >> current->refraction_index;
        }
    }

    return materials;
}

Scene ReadScene(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("ошибка открытия объектника");
    }

    Scene scene;
    std::vector<Vector> vertices; // все вершины
    std::vector<Vector> normals;// нормали
    const Material* current_material = nullptr; // пока материал такой все объекты создаются с ним

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string token;
        if (!(iss >> token)) {
            continue;
        }
        if (token[0] == '#') {
            continue;
        }

        if (token == "v") {
            double x, y, z;
            iss >> x >> y >> z;
            vertices.push_back(Vector(x, y, z));
        } else if (token == "vn") {
            double x, y, z;
            iss >> x >> y >> z;
            normals.push_back(Vector(x, y, z));
        } else if (token == "mtllib") {
            std::string filename;
            iss >> filename;
            std::filesystem::path mtl_path = path.parent_path() / filename;
            scene.materials_ = ReadMaterials(mtl_path);
        } else if (token == "usemtl") {
            std::string name;
            iss >> name;
            current_material = &scene.materials_.at(name);
        } else if (token == "S") {
            double x, y, z, r;
            iss >> x >> y >> z >> r;
            SphereObject sphere_object{current_material, Sphere(Vector(x, y, z), r)};
            scene.spheres_.push_back(sphere_object);
        } else if (token == "P") {
            double x, y, z, r, g, b;
            iss >> x >> y >> z >> r >> g >> b;
            Light light;
            light.position = Vector(x, y, z);
            light.intensity = Vector(r, g, b);
            scene.lights_.push_back(light);
        } else if (token == "f") { // обработка грани
            std::vector<FaceVertexIndex> face_vertices; // массив вершин грани
            std::string vertex_token;
            while (iss >> vertex_token) { // 1/2/3
                face_vertices.push_back(ParseFaceVertex(vertex_token,
                                                        static_cast<int>(vertices.size()),
                                                        static_cast<int>(normals.size())));
            }

            for (size_t i = 1; i + 1 < face_vertices.size(); ++i) {
                const FaceVertexIndex& fv0 = face_vertices[0];
                const FaceVertexIndex& fv1 = face_vertices[i];
                const FaceVertexIndex& fv2 = face_vertices[i + 1];

                Vector p0 = vertices[fv0.vertex_index - 1];
                Vector p1 = vertices[fv1.vertex_index - 1];
                Vector p2 = vertices[fv2.vertex_index - 1];

                std::array<Vector, 3> obj_normals{};
                std::array<bool, 3> obj_has_normal{false, false, false};

                if (fv0.has_normal) {
                    obj_normals[0] = normals[fv0.normal_index - 1];
                    obj_has_normal[0] = true;
                }
                if (fv1.has_normal) {
                    obj_normals[1] = normals[fv1.normal_index - 1];
                    obj_has_normal[1] = true;
                }
                if (fv2.has_normal) {
                    obj_normals[2] = normals[fv2.normal_index - 1];
                    obj_has_normal[2] = true;
                }

                Object object{current_material, Triangle(p0, p1, p2), obj_normals, obj_has_normal};
                scene.objects_.push_back(object);
            }
        }
    }

    return scene;
}
