#include "mesh.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

namespace {

bool finite(const character::Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

}

int main() {
    const character::Mesh mesh = character::buildCharacter();
    assert(mesh.vertices.size() > 1000);
    assert(mesh.faces.size() > 1000);
    assert(mesh.materials.size() >= 15);
    assert(mesh.normals.size() == mesh.vertices.size());

    float minY = mesh.vertices.front().y;
    float maxY = mesh.vertices.front().y;
    for (const character::Vec3& vertex : mesh.vertices) {
        assert(finite(vertex));
        minY = std::min(minY, vertex.y);
        maxY = std::max(maxY, vertex.y);
    }
    assert(minY >= 0.0F);
    assert(maxY - minY > 6.5F);
    assert(maxY - minY < 7.5F);

    for (const character::Vec3& normal : mesh.normals) {
        assert(finite(normal));
        const float magnitude = character::length(normal);
        assert(magnitude < 1.0e-5F || std::abs(magnitude - 1.0F) < 1.0e-4F);
    }
    for (const character::Face& face : mesh.faces) {
        assert(face.material >= 0 && face.material < static_cast<int>(mesh.materials.size()));
        for (const int index : face.vertices) {
            assert(index >= 0 && index < static_cast<int>(mesh.vertices.size()));
        }
    }

    character::Mesh box;
    const int material = box.addMaterial("test", {0.5F, 0.5F, 0.5F});
    box.addBox({0.0F, 0.0F, 0.0F}, {1.0F, 2.0F, 3.0F}, material);
    box.recomputeNormals();
    assert(box.vertices.size() == 24);
    assert(box.faces.size() == 12);

    const std::string objPath = "build/test-character.obj";
    assert(character::exportObj(mesh, objPath));
    std::ifstream obj(objPath);
    std::string firstLine;
    std::getline(obj, firstLine);
    assert(firstLine == "mtllib test-character.mtl");
    std::ifstream mtl("build/test-character.mtl");
    assert(mtl.good());

    std::cout << "Mesh validation passed: " << mesh.vertices.size() << " vertices, " << mesh.faces.size() << " triangles.\n";
    return 0;
}
