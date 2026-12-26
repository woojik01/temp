#include "mesh.hpp"
#include "renderer.hpp"

#include <array>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

struct ViewOutput {
    character::View view;
    const char* filename;
};

}

int main(int argc, char** argv) {
    if (argc > 4) {
        std::cerr << "Usage: character_model [output_dir] [width] [height]\n";
        return 2;
    }

    const std::filesystem::path outputDirectory = argc > 1 ? argv[1] : "output";
    int width = 640;
    int height = 800;
    try {
        if (argc > 2) {
            width = std::stoi(argv[2]);
        }
        if (argc > 3) {
            height = std::stoi(argv[3]);
        }
    } catch (const std::exception&) {
        std::cerr << "Width and height must be integers.\n";
        return 2;
    }
    if (width < 64 || height < 64 || width > 2048 || height > 2048) {
        std::cerr << "Width and height must be between 64 and 2048.\n";
        return 2;
    }

    std::error_code error;
    std::filesystem::create_directories(outputDirectory, error);
    if (error) {
        std::cerr << "Cannot create output directory: " << error.message() << '\n';
        return 1;
    }

    const character::Mesh model = character::buildCharacter();
    const std::filesystem::path objPath = outputDirectory / "character.obj";
    const std::filesystem::path glbPath = outputDirectory / "character.glb";
    if (!character::exportObj(model, objPath.string()) || !character::exportGlb(model, glbPath.string())) {
        std::cerr << "Failed to export OBJ, MTL, and GLB files.\n";
        return 1;
    }

    constexpr std::array<ViewOutput, 4> views{{
        {character::View::ThreeQuarter, "preview.png"},
        {character::View::Front, "front.png"},
        {character::View::Side, "side.png"},
        {character::View::Back, "back.png"}
    }};
    for (const ViewOutput& view : views) {
        const std::filesystem::path path = outputDirectory / view.filename;
        if (!character::renderPng(model, view.view, width, height, path.string())) {
            std::cerr << "Failed to render " << path << '\n';
            return 1;
        }
    }

    std::cout << "Created " << model.vertices.size() << " vertices and " << model.faces.size() << " triangles.\n";
    std::cout << "Model: " << objPath << '\n';
    std::cout << "GLB: " << glbPath << '\n';
    std::cout << "Previews: " << outputDirectory << '\n';
    return 0;
}
