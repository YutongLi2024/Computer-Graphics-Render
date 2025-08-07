#pragma once
#include "glm/glm.hpp"

enum class ShadingMode {
    None,
    Gouraud,
    Phong
};

struct Config {
    ShadingMode shadingMode = ShadingMode::None;
    glm::vec3 lightPosition = glm::vec3{ 0, 0.34f, 0 };
    float lightStrength = 4.0f;
    double ambient = 0.3f;
    double intensityWeight = 0.7f;
    double diffuseWeight = 0.2f;
    double specularWeight = 0.1f;
    uint32_t specularExponent = 16;
    // for softShadow setting
    bool softShadow = false;
    float lightRadius = 0.1;
    uint32_t lightPointNum = 100;
};
