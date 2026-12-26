#include "mesh.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace character {
namespace {

bool isFinite(const Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

void appendU32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value & 0xffU));
    bytes.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xffU));
    bytes.push_back(static_cast<std::uint8_t>((value >> 16U) & 0xffU));
    bytes.push_back(static_cast<std::uint8_t>((value >> 24U) & 0xffU));
}

void appendFloat(std::vector<std::uint8_t>& bytes, float value) {
    static_assert(sizeof(float) == sizeof(std::uint32_t), "32-bit float required");
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    appendU32(bytes, bits);
}

std::string jsonFloat(float value) {
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<float>::max_digits10) << value;
    return out.str();
}

std::string quoteJson(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for (const unsigned char character : value) {
        switch (character) {
            case '"':
                out << "\\\"";
                break;
            case '\\':
                out << "\\\\";
                break;
            case '\b':
                out << "\\b";
                break;
            case '\f':
                out << "\\f";
                break;
            case '\n':
                out << "\\n";
                break;
            case '\r':
                out << "\\r";
                break;
            case '\t':
                out << "\\t";
                break;
            default:
                if (character < 0x20U) {
                    out << "\\u00" << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(character) << std::dec;
                } else {
                    out << static_cast<char>(character);
                }
        }
    }
    out << '"';
    return out.str();
}

std::string join(const std::vector<std::string>& values) {
    std::ostringstream out;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index != 0) {
            out << ',';
        }
        out << values[index];
    }
    return out.str();
}

int addBufferView(std::vector<std::string>& views, std::size_t offset, std::size_t length, int target) {
    std::ostringstream view;
    view << "{\"buffer\":0,\"byteOffset\":" << offset << ",\"byteLength\":" << length << ",\"target\":" << target << '}';
    views.push_back(view.str());
    return static_cast<int>(views.size()) - 1;
}

int addAccessor(std::vector<std::string>& accessors, int bufferView, int componentType, std::size_t count, const std::string& type, const Vec3* minimum = nullptr, const Vec3* maximum = nullptr) {
    std::ostringstream accessor;
    accessor << "{\"bufferView\":" << bufferView << ",\"componentType\":" << componentType << ",\"count\":" << count << ",\"type\":\"" << type << '"';
    if (minimum != nullptr && maximum != nullptr) {
        accessor << ",\"min\":[" << jsonFloat(minimum->x) << ',' << jsonFloat(minimum->y) << ',' << jsonFloat(minimum->z) << ']';
        accessor << ",\"max\":[" << jsonFloat(maximum->x) << ',' << jsonFloat(maximum->y) << ',' << jsonFloat(maximum->z) << ']';
    }
    accessor << '}';
    accessors.push_back(accessor.str());
    return static_cast<int>(accessors.size()) - 1;
}

}

bool exportGlb(const Mesh& mesh, const std::string& path) {
    if (mesh.vertices.empty() || mesh.faces.empty() || mesh.materials.empty() || mesh.normals.size() != mesh.vertices.size()) {
        return false;
    }
    for (const Vec3& vertex : mesh.vertices) {
        if (!isFinite(vertex)) {
            return false;
        }
    }
    for (const Vec3& normal : mesh.normals) {
        if (!isFinite(normal)) {
            return false;
        }
    }
    for (const Material& material : mesh.materials) {
        if (!isFinite(material.color) || !std::isfinite(material.specular) || !std::isfinite(material.shininess)) {
            return false;
        }
    }

    std::vector<std::vector<std::uint32_t>> indices(mesh.materials.size());
    for (const Face& face : mesh.faces) {
        if (face.material < 0 || face.material >= static_cast<int>(mesh.materials.size())) {
            return false;
        }
        for (const int index : face.vertices) {
            if (index < 0 || index >= static_cast<int>(mesh.vertices.size())) {
                return false;
            }
            indices[face.material].push_back(static_cast<std::uint32_t>(index));
        }
    }

    std::vector<std::uint8_t> binary;
    std::vector<std::string> bufferViews;
    std::vector<std::string> accessors;
    std::vector<std::string> primitives;
    std::vector<std::string> materials;

    Vec3 minimum = mesh.vertices.front();
    Vec3 maximum = mesh.vertices.front();
    for (const Vec3& vertex : mesh.vertices) {
        minimum.x = std::min(minimum.x, vertex.x);
        minimum.y = std::min(minimum.y, vertex.y);
        minimum.z = std::min(minimum.z, vertex.z);
        maximum.x = std::max(maximum.x, vertex.x);
        maximum.y = std::max(maximum.y, vertex.y);
        maximum.z = std::max(maximum.z, vertex.z);
    }

    std::size_t offset = binary.size();
    for (const Vec3& vertex : mesh.vertices) {
        appendFloat(binary, vertex.x);
        appendFloat(binary, vertex.y);
        appendFloat(binary, vertex.z);
    }
    const int positionView = addBufferView(bufferViews, offset, binary.size() - offset, 34962);
    const int positionAccessor = addAccessor(accessors, positionView, 5126, mesh.vertices.size(), "VEC3", &minimum, &maximum);

    offset = binary.size();
    for (const Vec3& value : mesh.normals) {
        const Vec3 normal = length(value) > 1.0e-8F ? normalize(value) : Vec3{0.0F, 1.0F, 0.0F};
        appendFloat(binary, normal.x);
        appendFloat(binary, normal.y);
        appendFloat(binary, normal.z);
    }
    const int normalView = addBufferView(bufferViews, offset, binary.size() - offset, 34962);
    const int normalAccessor = addAccessor(accessors, normalView, 5126, mesh.normals.size(), "VEC3");

    for (const Material& material : mesh.materials) {
        const float roughness = std::clamp(std::sqrt(2.0F / (std::max(0.0F, material.shininess) + 2.0F)), 0.04F, 1.0F);
        std::ostringstream json;
        json << "{\"name\":" << quoteJson(material.name) << ",\"pbrMetallicRoughness\":{\"baseColorFactor\":["
             << jsonFloat(std::clamp(material.color.x, 0.0F, 1.0F)) << ','
             << jsonFloat(std::clamp(material.color.y, 0.0F, 1.0F)) << ','
             << jsonFloat(std::clamp(material.color.z, 0.0F, 1.0F)) << ",1.0],\"metallicFactor\":0.0,\"roughnessFactor\":"
             << jsonFloat(roughness) << "},\"doubleSided\":true}";
        materials.push_back(json.str());
    }

    for (std::size_t material = 0; material < indices.size(); ++material) {
        if (indices[material].empty()) {
            continue;
        }
        offset = binary.size();
        for (const std::uint32_t index : indices[material]) {
            appendU32(binary, index);
        }
        const int indexView = addBufferView(bufferViews, offset, binary.size() - offset, 34963);
        const int indexAccessor = addAccessor(accessors, indexView, 5125, indices[material].size(), "SCALAR");
        std::ostringstream primitive;
        primitive << "{\"attributes\":{\"POSITION\":" << positionAccessor << ",\"NORMAL\":" << normalAccessor
                  << "},\"indices\":" << indexAccessor << ",\"material\":" << material << '}';
        primitives.push_back(primitive.str());
    }
    if (primitives.empty()) {
        return false;
    }

    while (binary.size() % 4 != 0) {
        binary.push_back(0);
    }

    std::ostringstream json;
    json << "{\"asset\":{\"version\":\"2.0\",\"generator\":\"ProceduralCharacter\"},\"scene\":0,"
         << "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"ProceduralCharacter\",\"mesh\":0}],"
         << "\"meshes\":[{\"name\":\"ProceduralCharacter\",\"primitives\":[" << join(primitives) << "]}],"
         << "\"materials\":[" << join(materials) << "],\"buffers\":[{\"byteLength\":" << binary.size() << "}],"
         << "\"bufferViews\":[" << join(bufferViews) << "],\"accessors\":[" << join(accessors) << "]}";
    std::string jsonChunk = json.str();
    while (jsonChunk.size() % 4 != 0) {
        jsonChunk.push_back(' ');
    }

    constexpr std::uint64_t maximumSize = std::numeric_limits<std::uint32_t>::max();
    const std::uint64_t totalSize = 12U + 8U + jsonChunk.size() + 8U + binary.size();
    if (jsonChunk.size() > maximumSize || binary.size() > maximumSize || totalSize > maximumSize) {
        return false;
    }

    std::vector<std::uint8_t> glb;
    glb.reserve(static_cast<std::size_t>(totalSize));
    appendU32(glb, 0x46546c67U);
    appendU32(glb, 2U);
    appendU32(glb, static_cast<std::uint32_t>(totalSize));
    appendU32(glb, static_cast<std::uint32_t>(jsonChunk.size()));
    appendU32(glb, 0x4e4f534aU);
    glb.insert(glb.end(), jsonChunk.begin(), jsonChunk.end());
    appendU32(glb, static_cast<std::uint32_t>(binary.size()));
    appendU32(glb, 0x004e4942U);
    glb.insert(glb.end(), binary.begin(), binary.end());

    std::ofstream output(path, std::ios::binary);
    if (!output) {
        return false;
    }
    output.write(reinterpret_cast<const char*>(glb.data()), static_cast<std::streamsize>(glb.size()));
    return output.good();
}

}
