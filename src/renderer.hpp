#pragma once

#include "mesh.hpp"

#include <string>

namespace character {

enum class View {
    ThreeQuarter,
    Front,
    Side,
    Back
};

bool renderPng(const Mesh& mesh, View view, int width, int height, const std::string& path);

}
