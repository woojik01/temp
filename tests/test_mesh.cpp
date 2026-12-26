#include "mesh.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {

bool finite(const character::Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

std::uint32_t readU32(const std::vector<std::uint8_t>& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24U);
}

bool balancedJson(const std::string& json) {
    std::vector<char> stack;
    bool inString = false;
    bool escaped = false;
    for (const char value : json) {
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (value == '\\') {
                escaped = true;
            } else if (value == '"') {
                inString = false;
            }
            continue;
        }
        if (value == '"') {
            inString = true;
        } else if (value == '{' || value == '[') {
            stack.push_back(value);
        } else if (value == '}' || value == ']') {
            if (stack.empty() || (value == '}' && stack.back() != '{') || (value == ']' && stack.back() != '[')) {
                return false;
            }
            stack.pop_back();
        }
    }
    return !inString && !escaped && stack.empty();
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

    const std::string glbPath = "build/test-character.glb";
    assert(character::exportGlb(mesh, glbPath));
    std::ifstream glbFile(glbPath, std::ios::binary);
    assert(glbFile.good());
    std::vector<std::uint8_t> glb;
    glb.assign(std::istreambuf_iterator<char>(glbFile), std::istreambuf_iterator<char>());
    assert(glb.size() >= 28);
    assert(readU32(glb, 0) == 0x46546c67U);
    assert(readU32(glb, 4) == 2U);
    assert(readU32(glb, 8) == glb.size());
    assert(readU32(glb, 16) == 0x4e4f534aU);

    const std::uint32_t jsonLength = readU32(glb, 12);
    const std::size_t binHeader = 20U + jsonLength;
    assert(jsonLength % 4U == 0U);
    assert(binHeader + 8U <= glb.size());
    const std::string json(reinterpret_cast<const char*>(glb.data() + 20), jsonLength);
    assert(balancedJson(json));
    assert(json.find("\"version\":\"2.0\"") != std::string::npos);
    assert(json.find("\"POSITION\"") != std::string::npos);
    assert(json.find("\"NORMAL\"") != std::string::npos);
    assert(json.find("\"materials\"") != std::string::npos);
    assert(json.find("\"bufferViews\"") != std::string::npos);
    assert(json.find("\"accessors\"") != std::string::npos);

    const std::uint32_t binLength = readU32(glb, binHeader);
    assert(readU32(glb, binHeader + 4U) == 0x004e4942U);
    assert(binLength % 4U == 0U);
    assert(binHeader + 8U + binLength == glb.size());

    std::cout << "Mesh and GLB validation passed: " << mesh.vertices.size() << " vertices, " << mesh.faces.size() << " triangles.\n";
    return 0;
}
