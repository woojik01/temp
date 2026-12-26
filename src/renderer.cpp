#include "renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace character {
namespace {

constexpr float kPi = 3.14159265358979323846F;

struct Camera {
    Vec3 position;
    Vec3 forward;
    Vec3 right;
    Vec3 up;
    float focal = 0.0F;
};

struct Projected {
    Vec3 world;
    Vec3 normal;
    float x = 0.0F;
    float y = 0.0F;
    float inverseDepth = 0.0F;
    float depth = 0.0F;
};

struct Image {
    int width = 0;
    int height = 0;
    std::vector<Vec3> pixels;
};

Camera makeCamera(View view, int width, int height) {
    Vec3 position;
    const Vec3 target{0.0F, 3.50F, 0.0F};
    switch (view) {
        case View::ThreeQuarter:
            position = {7.0F, 4.7F, 11.0F};
            break;
        case View::Front:
            position = {0.0F, 3.8F, 13.5F};
            break;
        case View::Side:
            position = {13.5F, 3.8F, 0.0F};
            break;
        case View::Back:
            position = {0.0F, 3.8F, -13.5F};
            break;
    }

    Camera camera;
    camera.position = position;
    camera.forward = normalize(target - position);
    camera.right = normalize(cross(camera.forward, {0.0F, 1.0F, 0.0F}));
    camera.up = normalize(cross(camera.right, camera.forward));
    const float fov = 35.0F * kPi / 180.0F;
    camera.focal = static_cast<float>(height) * 0.5F / std::tan(fov * 0.5F);
    (void)width;
    return camera;
}

Projected project(const Vec3& world, const Vec3& normal, const Camera& camera, int width, int height) {
    const Vec3 relative = world - camera.position;
    const float depth = dot(relative, camera.forward);
    const float x = dot(relative, camera.right);
    const float y = dot(relative, camera.up);
    Projected result;
    result.world = world;
    result.normal = normal;
    result.depth = depth;
    result.inverseDepth = depth > 0.001F ? 1.0F / depth : -1.0F;
    result.x = static_cast<float>(width) * 0.5F + x * camera.focal / depth;
    result.y = static_cast<float>(height) * 0.5F - y * camera.focal / depth;
    return result;
}

float edge(const Projected& a, const Projected& b, float x, float y) {
    return (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x);
}

Vec3 shade(const Vec3& base, const Vec3& normal, const Vec3& world, const Camera& camera, const Material& material, const Vec3& lightDirection) {
    Vec3 n = normalize(normal);
    const Vec3 viewDirection = normalize(camera.position - world);
    if (dot(n, viewDirection) < 0.0F) {
        n = -n;
    }
    const float diffuse = std::max(0.0F, dot(n, lightDirection));
    const Vec3 halfway = normalize(lightDirection + viewDirection);
    const float specular = material.specular * std::pow(std::max(0.0F, dot(n, halfway)), material.shininess);
    const float rim = 0.055F * std::pow(1.0F - std::max(0.0F, dot(n, viewDirection)), 3.0F);
    const float brightness = 0.42F + 0.58F * diffuse;
    return {
        std::clamp(base.x * brightness + specular + rim, 0.0F, 1.0F),
        std::clamp(base.y * brightness + specular + rim, 0.0F, 1.0F),
        std::clamp(base.z * brightness + specular + rim, 0.0F, 1.0F)
    };
}

Image render(const Mesh& mesh, View view, int width, int height) {
    constexpr int scale = 2;
    const int internalWidth = width * scale;
    const int internalHeight = height * scale;
    Image image{internalWidth, internalHeight, std::vector<Vec3>(static_cast<std::size_t>(internalWidth) * internalHeight)};
    std::vector<float> depthBuffer(image.pixels.size(), std::numeric_limits<float>::infinity());

    for (int y = 0; y < internalHeight; ++y) {
        const float amount = static_cast<float>(y) / static_cast<float>(internalHeight - 1);
        const Vec3 color = mix({0.94F, 0.97F, 0.99F}, {0.72F, 0.78F, 0.84F}, amount);
        for (int x = 0; x < internalWidth; ++x) {
            image.pixels[static_cast<std::size_t>(y) * internalWidth + x] = color;
        }
    }

    Mesh scene = mesh;
    const int floor = scene.addMaterial("preview_floor", {0.73F, 0.77F, 0.81F}, 0.05F, 16.0F);
    const int shadow = scene.addMaterial("preview_shadow", {0.43F, 0.47F, 0.52F}, 0.0F, 8.0F);
    scene.addBox({0.0F, -0.11F, 0.0F}, {12.0F, 0.10F, 12.0F}, floor);
    scene.addEllipsoid({0.0F, -0.045F, 0.0F}, {1.15F, 0.012F, 0.72F}, shadow, 48, 8);
    scene.recomputeNormals();

    const Camera camera = makeCamera(view, internalWidth, internalHeight);
    const Vec3 lightDirection = normalize(camera.right * -0.45F + camera.up * 0.80F - camera.forward * 0.65F);

    for (const Face& face : scene.faces) {
        if (face.material < 0 || face.material >= static_cast<int>(scene.materials.size())) {
            continue;
        }
        std::array<Projected, 3> p{{
            project(scene.vertices[face.vertices[0]], scene.normals[face.vertices[0]], camera, internalWidth, internalHeight),
            project(scene.vertices[face.vertices[1]], scene.normals[face.vertices[1]], camera, internalWidth, internalHeight),
            project(scene.vertices[face.vertices[2]], scene.normals[face.vertices[2]], camera, internalWidth, internalHeight)
        }};
        if (p[0].depth <= 0.15F || p[1].depth <= 0.15F || p[2].depth <= 0.15F) {
            continue;
        }

        const float area = edge(p[0], p[1], p[2].x, p[2].y);
        if (std::abs(area) < 1.0e-7F) {
            continue;
        }

        const int minX = std::max(0, static_cast<int>(std::floor(std::min({p[0].x, p[1].x, p[2].x}))));
        const int maxX = std::min(internalWidth - 1, static_cast<int>(std::ceil(std::max({p[0].x, p[1].x, p[2].x}))));
        const int minY = std::max(0, static_cast<int>(std::floor(std::min({p[0].y, p[1].y, p[2].y}))));
        const int maxY = std::min(internalHeight - 1, static_cast<int>(std::ceil(std::max({p[0].y, p[1].y, p[2].y}))));
        const Material& material = scene.materials[face.material];

        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                const float px = static_cast<float>(x) + 0.5F;
                const float py = static_cast<float>(y) + 0.5F;
                const float b0 = edge(p[1], p[2], px, py) / area;
                const float b1 = edge(p[2], p[0], px, py) / area;
                const float b2 = edge(p[0], p[1], px, py) / area;
                if (b0 < -1.0e-6F || b1 < -1.0e-6F || b2 < -1.0e-6F) {
                    continue;
                }

                const float inverseDepth = b0 * p[0].inverseDepth + b1 * p[1].inverseDepth + b2 * p[2].inverseDepth;
                if (inverseDepth <= 0.0F) {
                    continue;
                }
                const float depth = 1.0F / inverseDepth;
                const std::size_t index = static_cast<std::size_t>(y) * internalWidth + x;
                if (depth >= depthBuffer[index]) {
                    continue;
                }

                const Vec3 world = (p[0].world * (p[0].inverseDepth * b0) + p[1].world * (p[1].inverseDepth * b1) + p[2].world * (p[2].inverseDepth * b2)) / inverseDepth;
                const Vec3 normal = p[0].normal * (p[0].inverseDepth * b0) + p[1].normal * (p[1].inverseDepth * b1) + p[2].normal * (p[2].inverseDepth * b2);
                image.pixels[index] = shade(material.color, normal, world, camera, material, lightDirection);
                depthBuffer[index] = depth;
            }
        }
    }

    Image result{width, height, std::vector<Vec3>(static_cast<std::size_t>(width) * height)};
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Vec3 color;
            for (int oy = 0; oy < scale; ++oy) {
                for (int ox = 0; ox < scale; ++ox) {
                    color += image.pixels[static_cast<std::size_t>(y * scale + oy) * internalWidth + x * scale + ox];
                }
            }
            result.pixels[static_cast<std::size_t>(y) * width + x] = color / static_cast<float>(scale * scale);
        }
    }
    return result;
}

void appendBigEndian(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<std::uint8_t>((value >> 24U) & 0xffU));
    bytes.push_back(static_cast<std::uint8_t>((value >> 16U) & 0xffU));
    bytes.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xffU));
    bytes.push_back(static_cast<std::uint8_t>(value & 0xffU));
}

std::uint32_t crc32(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0xffffffffU;
    for (std::size_t index = 0; index < size; ++index) {
        crc ^= data[index];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1U) ^ ((crc & 1U) != 0U ? 0xedb88320U : 0U);
        }
    }
    return crc ^ 0xffffffffU;
}

void appendChunk(std::vector<std::uint8_t>& png, const std::array<char, 4>& type, const std::vector<std::uint8_t>& data) {
    appendBigEndian(png, static_cast<std::uint32_t>(data.size()));
    const std::size_t crcStart = png.size();
    for (const char value : type) {
        png.push_back(static_cast<std::uint8_t>(value));
    }
    png.insert(png.end(), data.begin(), data.end());
    appendBigEndian(png, crc32(png.data() + crcStart, 4 + data.size()));
}

std::vector<std::uint8_t> encodePng(const Image& image) {
    std::vector<std::uint8_t> raw;
    raw.reserve(static_cast<std::size_t>(image.height) * (1 + static_cast<std::size_t>(image.width) * 3));
    for (int y = 0; y < image.height; ++y) {
        raw.push_back(0);
        for (int x = 0; x < image.width; ++x) {
            const Vec3& color = image.pixels[static_cast<std::size_t>(y) * image.width + x];
            raw.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(color.x, 0.0F, 1.0F) * 255.0F)));
            raw.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(color.y, 0.0F, 1.0F) * 255.0F)));
            raw.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(color.z, 0.0F, 1.0F) * 255.0F)));
        }
    }

    std::vector<std::uint8_t> zlib{0x78, 0x01};
    std::size_t offset = 0;
    while (offset < raw.size()) {
        const std::size_t blockSize = std::min<std::size_t>(65535, raw.size() - offset);
        const bool final = offset + blockSize == raw.size();
        zlib.push_back(final ? 1 : 0);
        const std::uint16_t length = static_cast<std::uint16_t>(blockSize);
        const std::uint16_t inverse = static_cast<std::uint16_t>(~length);
        zlib.push_back(static_cast<std::uint8_t>(length & 0xffU));
        zlib.push_back(static_cast<std::uint8_t>((length >> 8U) & 0xffU));
        zlib.push_back(static_cast<std::uint8_t>(inverse & 0xffU));
        zlib.push_back(static_cast<std::uint8_t>((inverse >> 8U) & 0xffU));
        zlib.insert(zlib.end(), raw.begin() + static_cast<std::ptrdiff_t>(offset), raw.begin() + static_cast<std::ptrdiff_t>(offset + blockSize));
        offset += blockSize;
    }

    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (const std::uint8_t value : raw) {
        a = (a + value) % 65521U;
        b = (b + a) % 65521U;
    }
    appendBigEndian(zlib, (b << 16U) | a);

    std::vector<std::uint8_t> png{137, 80, 78, 71, 13, 10, 26, 10};
    std::vector<std::uint8_t> header;
    appendBigEndian(header, static_cast<std::uint32_t>(image.width));
    appendBigEndian(header, static_cast<std::uint32_t>(image.height));
    header.insert(header.end(), {8, 2, 0, 0, 0});
    appendChunk(png, {'I', 'H', 'D', 'R'}, header);
    appendChunk(png, {'I', 'D', 'A', 'T'}, zlib);
    appendChunk(png, {'I', 'E', 'N', 'D'}, {});
    return png;
}

}

bool renderPng(const Mesh& mesh, View view, int width, int height, const std::string& path) {
    if (width <= 0 || height <= 0 || width > 2048 || height > 2048 || mesh.vertices.empty()) {
        return false;
    }
    const Image image = render(mesh, view, width, height);
    const std::vector<std::uint8_t> png = encodePng(image);
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        return false;
    }
    output.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    return output.good();
}

}
