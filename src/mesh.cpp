#include "mesh.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

namespace character {
namespace {

constexpr float kPi = 3.14159265358979323846F;

float pleatWave(float theta, int pleatCount) {
    if (pleatCount <= 0) {
        return 0.0F;
    }
    const float phase = theta * static_cast<float>(pleatCount) / (2.0F * kPi);
    const float fraction = phase - std::floor(phase);
    return fraction < 0.5F ? fraction * 4.0F - 1.0F : 3.0F - fraction * 4.0F;
}

void addHairCap(Mesh& mesh, const Vec3& center, const Vec3& radii, int material) {
    constexpr int segments = 64;
    constexpr int rings = 24;
    const int top = mesh.addVertex(center + Vec3{0.0F, radii.y, 0.0F});
    std::vector<std::vector<int>> ids(rings + 1, std::vector<int>(segments));

    for (int ring = 1; ring <= rings; ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            const float theta = 2.0F * kPi * static_cast<float>(segment) / static_cast<float>(segments);
            const float front = std::max(0.0F, std::sin(theta));
            const float back = std::max(0.0F, -std::sin(theta));
            const float maxPhi = 2.12F - 0.82F * front + 0.18F * back;
            const float phi = maxPhi * static_cast<float>(ring) / static_cast<float>(rings);
            const Vec3 position{
                center.x + radii.x * std::sin(phi) * std::cos(theta),
                center.y + radii.y * std::cos(phi),
                center.z + radii.z * std::sin(phi) * std::sin(theta)
            };
            ids[ring][segment] = mesh.addVertex(position);
        }
    }

    for (int segment = 0; segment < segments; ++segment) {
        const int next = (segment + 1) % segments;
        mesh.addTriangle(top, ids[1][next], ids[1][segment], material);
    }

    for (int ring = 1; ring < rings; ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            const int next = (segment + 1) % segments;
            mesh.addQuad(ids[ring][segment], ids[ring][next], ids[ring + 1][next], ids[ring + 1][segment], material);
        }
    }
}

std::string replaceExtension(const std::string& path, const std::string& extension) {
    const std::size_t slash = path.find_last_of("/\\");
    const std::size_t dot = path.find_last_of('.');
    const std::size_t end = dot != std::string::npos && (slash == std::string::npos || dot > slash) ? dot : path.size();
    return path.substr(0, end) + extension;
}

std::string filenameOf(const std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

}

Vec3 operator+(const Vec3& a, const Vec3& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(const Vec3& a, const Vec3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator-(const Vec3& value) {
    return {-value.x, -value.y, -value.z};
}

Vec3 operator*(const Vec3& value, float scale) {
    return {value.x * scale, value.y * scale, value.z * scale};
}

Vec3 operator*(float scale, const Vec3& value) {
    return value * scale;
}

Vec3 operator/(const Vec3& value, float scale) {
    return {value.x / scale, value.y / scale, value.z / scale};
}

Vec3& operator+=(Vec3& a, const Vec3& b) {
    a = a + b;
    return a;
}

float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

float length(const Vec3& value) {
    return std::sqrt(dot(value, value));
}

Vec3 normalize(const Vec3& value) {
    const float magnitude = length(value);
    return magnitude > 1.0e-8F ? value / magnitude : Vec3{};
}

Vec3 mix(const Vec3& a, const Vec3& b, float amount) {
    return a * (1.0F - amount) + b * amount;
}

int Mesh::addMaterial(const std::string& name, const Vec3& color, float specular, float shininess) {
    materials.push_back({name, color, specular, shininess});
    return static_cast<int>(materials.size()) - 1;
}

int Mesh::addVertex(const Vec3& position) {
    vertices.push_back(position);
    return static_cast<int>(vertices.size()) - 1;
}

void Mesh::addTriangle(int a, int b, int c, int material) {
    faces.push_back({{a, b, c}, material});
}

void Mesh::addQuad(int a, int b, int c, int d, int material) {
    addTriangle(a, b, c, material);
    addTriangle(a, c, d, material);
}

void Mesh::addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, int material) {
    const int ia = addVertex(a);
    const int ib = addVertex(b);
    const int ic = addVertex(c);
    const int id = addVertex(d);
    addQuad(ia, ib, ic, id, material);
}

void Mesh::recomputeNormals() {
    normals.assign(vertices.size(), Vec3{});
    for (const Face& face : faces) {
        const Vec3& a = vertices[face.vertices[0]];
        const Vec3& b = vertices[face.vertices[1]];
        const Vec3& c = vertices[face.vertices[2]];
        const Vec3 normal = cross(b - a, c - a);
        for (const int index : face.vertices) {
            normals[index] += normal;
        }
    }
    for (Vec3& normal : normals) {
        normal = normalize(normal);
    }
}

void Mesh::addEllipsoid(const Vec3& center, const Vec3& radii, int material, int segments, int rings) {
    const int top = addVertex(center + Vec3{0.0F, radii.y, 0.0F});
    std::vector<std::vector<int>> ids(rings + 1, std::vector<int>(segments));

    for (int ring = 1; ring < rings; ++ring) {
        const float phi = kPi * static_cast<float>(ring) / static_cast<float>(rings);
        for (int segment = 0; segment < segments; ++segment) {
            const float theta = 2.0F * kPi * static_cast<float>(segment) / static_cast<float>(segments);
            ids[ring][segment] = addVertex(center + Vec3{
                radii.x * std::sin(phi) * std::cos(theta),
                radii.y * std::cos(phi),
                radii.z * std::sin(phi) * std::sin(theta)
            });
        }
    }

    const int bottom = addVertex(center - Vec3{0.0F, radii.y, 0.0F});
    for (int segment = 0; segment < segments; ++segment) {
        const int next = (segment + 1) % segments;
        addTriangle(top, ids[1][next], ids[1][segment], material);
        addTriangle(bottom, ids[rings - 1][segment], ids[rings - 1][next], material);
    }

    for (int ring = 1; ring < rings - 1; ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            const int next = (segment + 1) % segments;
            addQuad(ids[ring][segment], ids[ring][next], ids[ring + 1][next], ids[ring + 1][segment], material);
        }
    }
}

void Mesh::addTube(const std::vector<Vec3>& points, const std::vector<float>& radii, int material, int sides, float flatten) {
    if (points.size() < 2 || points.size() != radii.size()) {
        return;
    }

    std::vector<std::vector<int>> ids(points.size(), std::vector<int>(sides));
    for (std::size_t point = 0; point < points.size(); ++point) {
        const Vec3 tangent = normalize(points[std::min(point + 1, points.size() - 1)] - points[point == 0 ? 0 : point - 1]);
        const Vec3 reference = std::abs(tangent.y) < 0.9F ? Vec3{0.0F, 1.0F, 0.0F} : Vec3{1.0F, 0.0F, 0.0F};
        const Vec3 u = normalize(cross(tangent, reference));
        const Vec3 v = normalize(cross(tangent, u));
        for (int side = 0; side < sides; ++side) {
            const float theta = 2.0F * kPi * static_cast<float>(side) / static_cast<float>(sides);
            const Vec3 offset = (u * std::cos(theta) + v * (std::sin(theta) * flatten)) * radii[point];
            ids[point][side] = addVertex(points[point] + offset);
        }
    }

    for (std::size_t point = 0; point + 1 < points.size(); ++point) {
        for (int side = 0; side < sides; ++side) {
            const int next = (side + 1) % sides;
            addQuad(ids[point][side], ids[point][next], ids[point + 1][next], ids[point + 1][side], material);
        }
    }

    const int start = addVertex(points.front());
    const int end = addVertex(points.back());
    for (int side = 0; side < sides; ++side) {
        const int next = (side + 1) % sides;
        addTriangle(start, ids.front()[next], ids.front()[side], material);
        addTriangle(end, ids.back()[side], ids.back()[next], material);
    }
}

void Mesh::addLoft(const std::vector<Ring>& rings, int material, int segments, int pleatCount, bool flatShading, bool capStart, bool capEnd) {
    if (rings.size() < 2 || segments < 3) {
        return;
    }

    const auto position = [&](std::size_t ring, int segment) {
        const float theta = 2.0F * kPi * static_cast<float>(segment) / static_cast<float>(segments);
        const float pleat = rings[ring].pleatDepth * pleatWave(theta, pleatCount);
        return Vec3{
            (rings[ring].radiusX + pleat) * std::cos(theta),
            rings[ring].y,
            rings[ring].centerZ + (rings[ring].radiusZ + pleat) * std::sin(theta)
        };
    };

    if (flatShading) {
        for (std::size_t ring = 0; ring + 1 < rings.size(); ++ring) {
            for (int segment = 0; segment < segments; ++segment) {
                const int next = (segment + 1) % segments;
                addQuad(position(ring, segment), position(ring + 1, segment), position(ring + 1, next), position(ring, next), material);
            }
        }
        return;
    }

    std::vector<std::vector<int>> ids(rings.size(), std::vector<int>(segments));
    for (std::size_t ring = 0; ring < rings.size(); ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            ids[ring][segment] = addVertex(position(ring, segment));
        }
    }

    for (std::size_t ring = 0; ring + 1 < rings.size(); ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            const int next = (segment + 1) % segments;
            addQuad(ids[ring][segment], ids[ring + 1][segment], ids[ring + 1][next], ids[ring][next], material);
        }
    }

    if (capStart) {
        const int center = addVertex({0.0F, rings.front().y, rings.front().centerZ});
        for (int segment = 0; segment < segments; ++segment) {
            addTriangle(center, ids.front()[segment], ids.front()[(segment + 1) % segments], material);
        }
    }
    if (capEnd) {
        const int center = addVertex({0.0F, rings.back().y, rings.back().centerZ});
        for (int segment = 0; segment < segments; ++segment) {
            addTriangle(center, ids.back()[(segment + 1) % segments], ids.back()[segment], material);
        }
    }
}

void Mesh::addBox(const Vec3& center, const Vec3& size, int material) {
    const Vec3 half = size * 0.5F;
    const std::array<Vec3, 8> p{{
        center + Vec3{-half.x, -half.y, -half.z},
        center + Vec3{half.x, -half.y, -half.z},
        center + Vec3{half.x, -half.y, half.z},
        center + Vec3{-half.x, -half.y, half.z},
        center + Vec3{-half.x, half.y, -half.z},
        center + Vec3{half.x, half.y, -half.z},
        center + Vec3{half.x, half.y, half.z},
        center + Vec3{-half.x, half.y, half.z}
    }};
    addQuad(p[0], p[1], p[2], p[3], material);
    addQuad(p[4], p[7], p[6], p[5], material);
    addQuad(p[3], p[2], p[6], p[7], material);
    addQuad(p[0], p[4], p[5], p[1], material);
    addQuad(p[0], p[3], p[7], p[4], material);
    addQuad(p[1], p[5], p[6], p[2], material);
}

Mesh buildCharacter() {
    Mesh mesh;
    const int skin = mesh.addMaterial("skin", {0.95F, 0.78F, 0.68F}, 0.10F, 24.0F);
    const int blush = mesh.addMaterial("blush", {0.94F, 0.55F, 0.52F}, 0.05F, 16.0F);
    const int hair = mesh.addMaterial("hair_chestnut", {0.12F, 0.065F, 0.035F}, 0.28F, 42.0F);
    const int hairLight = mesh.addMaterial("hair_highlight", {0.24F, 0.12F, 0.055F}, 0.30F, 46.0F);
    const int hairDark = mesh.addMaterial("hair_shadow", {0.055F, 0.030F, 0.022F}, 0.20F, 36.0F);
    const int shirt = mesh.addMaterial("shirt_white", {0.88F, 0.93F, 0.96F}, 0.22F, 38.0F);
    const int shirtShade = mesh.addMaterial("shirt_seams", {0.68F, 0.76F, 0.82F}, 0.16F, 30.0F);
    const int skirt = mesh.addMaterial("skirt_navy", {0.055F, 0.075F, 0.11F}, 0.20F, 34.0F);
    const int skirtLight = mesh.addMaterial("skirt_pleat_edges", {0.09F, 0.11F, 0.15F}, 0.22F, 36.0F);
    const int shoe = mesh.addMaterial("loafers_black", {0.025F, 0.030F, 0.040F}, 0.48F, 72.0F);
    const int sole = mesh.addMaterial("sole", {0.012F, 0.014F, 0.018F}, 0.10F, 20.0F);
    const int sock = mesh.addMaterial("socks_white", {0.92F, 0.94F, 0.96F}, 0.12F, 24.0F);
    const int eyeWhite = mesh.addMaterial("eye_white", {0.98F, 0.99F, 1.0F}, 0.30F, 48.0F);
    const int iris = mesh.addMaterial("iris_blue", {0.10F, 0.55F, 0.78F}, 0.50F, 64.0F);
    const int pupil = mesh.addMaterial("pupil", {0.015F, 0.040F, 0.070F}, 0.35F, 56.0F);
    const int lash = mesh.addMaterial("lashes", {0.080F, 0.035F, 0.025F}, 0.12F, 24.0F);
    const int mouth = mesh.addMaterial("mouth", {0.55F, 0.25F, 0.25F}, 0.08F, 20.0F);
    const int button = mesh.addMaterial("buttons", {0.35F, 0.42F, 0.48F}, 0.35F, 48.0F);

    for (const float side : {-1.0F, 1.0F}) {
        const float x = side * 0.31F;
        mesh.addTube(
            {{x, 3.34F, -0.02F}, {side * 0.35F, 2.40F, 0.00F}, {side * 0.34F, 1.92F, 0.02F}, {side * 0.36F, 1.20F, -0.01F}, {x, 0.48F, 0.00F}},
            {0.25F, 0.23F, 0.19F, 0.17F, 0.125F}, skin, 20);
        mesh.addEllipsoid({side * 0.34F, 1.92F, 0.02F}, {0.195F, 0.21F, 0.19F}, skin, 24, 16);
        mesh.addTube({{x, 0.36F, 0.0F}, {x, 0.64F, 0.0F}, {x, 0.88F, -0.01F}}, {0.15F, 0.17F, 0.18F}, sock, 20);
        mesh.addEllipsoid({x, 0.10F, 0.13F}, {0.31F, 0.075F, 0.50F}, sole, 28, 12);
        mesh.addEllipsoid({x, 0.23F, 0.15F}, {0.30F, 0.17F, 0.47F}, shoe, 32, 18);
        mesh.addBox({x, 0.32F, 0.20F}, {0.48F, 0.055F, 0.15F}, shoe);

        const Vec3 shoulder{side * 0.60F, 4.92F, 0.0F};
        const Vec3 elbow{side * 1.00F, 4.20F, 0.02F};
        const Vec3 cuff{side * 1.24F, 3.72F, 0.06F};
        const Vec3 wrist{side * 1.52F, 3.00F, 0.10F};
        const Vec3 palm{side * 1.68F, 2.72F, 0.12F};
        mesh.addTube({shoulder, elbow, cuff}, {0.27F, 0.23F, 0.19F}, shirt, 20);
        mesh.addEllipsoid(shoulder, {0.28F, 0.28F, 0.26F}, shirt, 24, 16);
        mesh.addTube({cuff + Vec3{-side * 0.035F, 0.10F, -0.01F}, cuff - Vec3{side * 0.035F, 0.08F, -0.01F}}, {0.22F, 0.22F}, shirtShade, 20);
        mesh.addTube({cuff, wrist, palm}, {0.135F, 0.105F, 0.11F}, skin, 16);
        mesh.addEllipsoid(palm, {0.13F, 0.18F, 0.085F}, skin, 20, 12);

        for (int finger = 0; finger < 4; ++finger) {
            const float offset = (static_cast<float>(finger) - 1.5F) * 0.055F;
            const Vec3 start = palm + Vec3{offset * 0.45F, -0.08F, 0.0F};
            const Vec3 end = palm + Vec3{offset + side * 0.025F, -0.25F + std::abs(offset) * 0.20F, 0.015F};
            mesh.addTube({start, end}, {0.029F, 0.016F}, skin, 8);
        }
        mesh.addTube(
            {palm + Vec3{-side * 0.08F, 0.01F, 0.0F}, palm + Vec3{-side * 0.18F, -0.11F, 0.03F}},
            {0.035F, 0.018F}, skin, 8);
    }

    mesh.addTube({{0.0F, 5.02F, -0.02F}, {0.0F, 5.56F, 0.02F}}, {0.20F, 0.18F}, skin, 24);
    mesh.addLoft({
        {3.48F, 0.46F, 0.27F, 0.0F, 0.0F},
        {3.66F, 0.50F, 0.30F, 0.0F, 0.0F},
        {4.10F, 0.53F, 0.33F, 0.0F, 0.0F},
        {4.55F, 0.62F, 0.35F, 0.0F, 0.0F},
        {4.92F, 0.70F, 0.30F, 0.0F, 0.0F},
        {5.12F, 0.52F, 0.25F, 0.0F, 0.0F},
        {5.18F, 0.23F, 0.19F, 0.0F, 0.0F}
    }, shirt, 56);

    mesh.addTube({{0.0F, 3.72F, 0.305F}, {0.0F, 4.30F, 0.355F}, {0.0F, 4.94F, 0.315F}}, {0.022F, 0.022F, 0.022F}, shirtShade, 8, 0.45F);
    for (const float y : {3.88F, 4.18F, 4.48F, 4.78F}) {
        const float z = y < 4.1F ? 0.325F : (y < 4.6F ? 0.365F : 0.345F);
        mesh.addEllipsoid({0.0F, y, z}, {0.027F, 0.027F, 0.018F}, button, 12, 8);
    }

    mesh.addQuad({-0.03F, 5.34F, 0.20F}, {-0.38F, 5.18F, 0.27F}, {-0.20F, 4.98F, 0.35F}, {0.0F, 5.14F, 0.39F}, shirt);
    mesh.addQuad({0.03F, 5.34F, 0.20F}, {0.0F, 5.14F, 0.39F}, {0.20F, 4.98F, 0.35F}, {0.38F, 5.18F, 0.27F}, shirt);

    mesh.addLoft({
        {2.78F, 0.82F, 0.54F, 0.0F, 0.075F},
        {2.96F, 0.76F, 0.49F, 0.0F, 0.065F},
        {3.30F, 0.60F, 0.39F, 0.0F, 0.035F},
        {3.55F, 0.50F, 0.32F, 0.0F, 0.0F}
    }, skirt, 160, 20, true, false, false);
    mesh.addLoft({
        {3.52F, 0.51F, 0.33F, 0.0F, 0.0F},
        {3.68F, 0.52F, 0.34F, 0.0F, 0.0F}
    }, skirtLight, 56);

    mesh.addLoft({
        {5.45F, 0.08F, 0.10F, 0.08F, 0.0F},
        {5.52F, 0.24F, 0.23F, 0.06F, 0.0F},
        {5.68F, 0.41F, 0.36F, 0.03F, 0.0F},
        {5.96F, 0.55F, 0.47F, 0.00F, 0.0F},
        {6.25F, 0.60F, 0.50F, 0.00F, 0.0F},
        {6.55F, 0.54F, 0.47F, -0.02F, 0.0F},
        {6.78F, 0.36F, 0.32F, -0.03F, 0.0F},
        {6.88F, 0.05F, 0.06F, -0.03F, 0.0F}
    }, skin, 64);
    mesh.addEllipsoid({-0.57F, 6.13F, 0.0F}, {0.10F, 0.18F, 0.08F}, skin, 20, 12);
    mesh.addEllipsoid({0.57F, 6.13F, 0.0F}, {0.10F, 0.18F, 0.08F}, skin, 20, 12);

    addHairCap(mesh, {0.0F, 6.18F, -0.04F}, {0.65F, 0.80F, 0.58F}, hair);

    for (int lock = 0; lock < 7; ++lock) {
        const float x = -0.45F + static_cast<float>(lock) * 0.15F;
        const float endY = 6.20F + (lock % 2 == 0 ? 0.08F : -0.02F);
        mesh.addTube(
            {{x * 0.60F, 6.82F, 0.28F}, {x * 0.90F, 6.60F, 0.47F}, {x, 6.40F, 0.54F}, {x * 1.05F, endY, 0.50F}},
            {0.10F, 0.095F, 0.070F, 0.018F}, lock % 3 == 0 ? hairLight : hair, 10, 0.62F);
    }

    for (const float side : {-1.0F, 1.0F}) {
        mesh.addTube(
            {{side * 0.43F, 6.70F, 0.02F}, {side * 0.64F, 6.20F, 0.08F}, {side * 0.66F, 5.75F, 0.02F}, {side * 0.54F, 5.34F, -0.04F}},
            {0.14F, 0.13F, 0.10F, 0.022F}, hair, 12, 0.72F);
        mesh.addTube(
            {{side * 0.50F, 6.60F, -0.20F}, {side * 0.68F, 6.05F, -0.28F}, {side * 0.60F, 5.48F, -0.30F}},
            {0.12F, 0.10F, 0.020F}, hairLight, 10, 0.70F);
    }

    for (int lock = 0; lock < 7; ++lock) {
        const float x = -0.48F + static_cast<float>(lock) * 0.16F;
        mesh.addTube(
            {{x * 0.70F, 6.76F, -0.34F}, {x, 6.20F, -0.53F}, {x * 1.15F, 5.72F, -0.48F}, {x * 1.25F, 5.28F + 0.05F * static_cast<float>(lock % 2), -0.34F}},
            {0.13F, 0.12F, 0.09F, 0.020F}, lock % 3 == 0 ? hairLight : hairDark, 10, 0.72F);
    }

    const Vec3 bunCenter{-0.58F, 6.72F, -0.18F};
    mesh.addEllipsoid(bunCenter, {0.30F, 0.28F, 0.27F}, hairDark, 32, 20);
    mesh.addEllipsoid(bunCenter + Vec3{-0.05F, 0.04F, 0.08F}, {0.23F, 0.21F, 0.20F}, hair, 28, 18);
    for (int strand = 0; strand < 2; ++strand) {
        std::vector<Vec3> points;
        std::vector<float> radii;
        for (int step = 0; step <= 16; ++step) {
            const float angle = 2.0F * kPi * static_cast<float>(step) / 16.0F;
            const float radius = 0.15F + 0.025F * static_cast<float>(strand);
            points.push_back(bunCenter + Vec3{radius * std::cos(angle), radius * std::sin(angle), 0.255F + 0.012F * static_cast<float>(strand)});
            radii.push_back(0.018F);
        }
        mesh.addTube(points, radii, hairLight, 8);
    }

    for (const float side : {-1.0F, 1.0F}) {
        const float x = side * 0.21F;
        mesh.addEllipsoid({x, 6.18F, 0.455F}, {0.15F, 0.18F, 0.045F}, eyeWhite, 28, 18);
        mesh.addEllipsoid({x, 6.17F, 0.498F}, {0.085F, 0.12F, 0.022F}, iris, 24, 16);
        mesh.addEllipsoid({x, 6.16F, 0.517F}, {0.040F, 0.078F, 0.014F}, pupil, 20, 14);
        mesh.addEllipsoid({x - 0.025F, 6.22F, 0.532F}, {0.025F, 0.035F, 0.010F}, eyeWhite, 16, 10);
        mesh.addEllipsoid({x + 0.030F, 6.12F, 0.531F}, {0.012F, 0.018F, 0.008F}, eyeWhite, 12, 8);
        mesh.addTube(
            {{x - 0.15F, 6.25F, 0.49F}, {x, 6.35F, 0.52F}, {x + 0.15F, 6.26F, 0.49F}},
            {0.014F, 0.020F, 0.012F}, lash, 8);
        mesh.addTube(
            {{x - 0.13F, 6.46F, 0.45F}, {x, 6.50F, 0.47F}, {x + 0.13F, 6.47F, 0.45F}},
            {0.012F, 0.015F, 0.010F}, hairDark, 8);
        mesh.addEllipsoid({side * 0.37F, 5.94F, 0.39F}, {0.11F, 0.045F, 0.018F}, blush, 20, 10);
    }

    mesh.addEllipsoid({0.0F, 5.98F, 0.49F}, {0.040F, 0.060F, 0.045F}, skin, 16, 10);
    mesh.addTube({{-0.08F, 5.79F, 0.41F}, {0.0F, 5.76F, 0.44F}, {0.08F, 5.79F, 0.41F}}, {0.010F, 0.012F, 0.010F}, mouth, 8);

    mesh.recomputeNormals();
    return mesh;
}

bool exportObj(const Mesh& mesh, const std::string& objPath) {
    if (mesh.normals.size() != mesh.vertices.size()) {
        return false;
    }

    const std::string mtlPath = replaceExtension(objPath, ".mtl");
    const std::string mtlName = filenameOf(mtlPath);
    std::ofstream obj(objPath);
    std::ofstream mtl(mtlPath);
    if (!obj || !mtl) {
        return false;
    }

    obj << std::fixed << std::setprecision(6);
    obj << "mtllib " << mtlName << '\n';
    obj << "o ProceduralCharacter\n";
    for (const Vec3& vertex : mesh.vertices) {
        obj << "v " << vertex.x << ' ' << vertex.y << ' ' << vertex.z << '\n';
    }
    for (const Vec3& normal : mesh.normals) {
        obj << "vn " << normal.x << ' ' << normal.y << ' ' << normal.z << '\n';
    }

    int currentMaterial = -1;
    for (const Face& face : mesh.faces) {
        if (face.material != currentMaterial) {
            currentMaterial = face.material;
            obj << "usemtl " << mesh.materials[currentMaterial].name << '\n';
        }
        obj << "f";
        for (const int index : face.vertices) {
            obj << ' ' << index + 1 << "//" << index + 1;
        }
        obj << '\n';
    }

    mtl << std::fixed << std::setprecision(6);
    for (const Material& material : mesh.materials) {
        mtl << "newmtl " << material.name << '\n';
        mtl << "Ka 0.100000 0.100000 0.100000\n";
        mtl << "Kd " << material.color.x << ' ' << material.color.y << ' ' << material.color.z << '\n';
        mtl << "Ks " << material.specular << ' ' << material.specular << ' ' << material.specular << '\n';
        mtl << "Ns " << material.shininess << '\n';
        mtl << "d 1.000000\nillum 2\n\n";
    }

    return obj.good() && mtl.good();
}

}
