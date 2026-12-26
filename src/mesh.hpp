#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace character {

struct Vec3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

Vec3 operator+(const Vec3& a, const Vec3& b);
Vec3 operator-(const Vec3& a, const Vec3& b);
Vec3 operator-(const Vec3& value);
Vec3 operator*(const Vec3& value, float scale);
Vec3 operator*(float scale, const Vec3& value);
Vec3 operator/(const Vec3& value, float scale);
Vec3& operator+=(Vec3& a, const Vec3& b);
float dot(const Vec3& a, const Vec3& b);
Vec3 cross(const Vec3& a, const Vec3& b);
float length(const Vec3& value);
Vec3 normalize(const Vec3& value);
Vec3 mix(const Vec3& a, const Vec3& b, float amount);

struct Material {
    std::string name;
    Vec3 color;
    float specular = 0.15F;
    float shininess = 32.0F;
};

struct Face {
    std::array<int, 3> vertices{};
    int material = 0;
};

struct Ring {
    float y = 0.0F;
    float radiusX = 0.0F;
    float radiusZ = 0.0F;
    float centerZ = 0.0F;
    float pleatDepth = 0.0F;
};

class Mesh {
public:
    std::vector<Vec3> vertices;
    std::vector<Vec3> normals;
    std::vector<Face> faces;
    std::vector<Material> materials;

    int addMaterial(const std::string& name, const Vec3& color, float specular = 0.15F, float shininess = 32.0F);
    int addVertex(const Vec3& position);
    void addTriangle(int a, int b, int c, int material);
    void addQuad(int a, int b, int c, int d, int material);
    void addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, int material);
    void recomputeNormals();

    void addEllipsoid(const Vec3& center, const Vec3& radii, int material, int segments = 32, int rings = 20);
    void addTube(const std::vector<Vec3>& points, const std::vector<float>& radii, int material, int sides = 12, float flatten = 1.0F);
    void addLoft(const std::vector<Ring>& rings, int material, int segments = 48, int pleatCount = 0, bool flatShading = false, bool capStart = true, bool capEnd = true);
    void addBox(const Vec3& center, const Vec3& size, int material);
};

Mesh buildCharacter();
bool exportObj(const Mesh& mesh, const std::string& objPath);
bool exportGlb(const Mesh& mesh, const std::string& path);

}
