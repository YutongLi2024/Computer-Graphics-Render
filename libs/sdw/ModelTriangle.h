#pragma once

#include <glm/glm.hpp>
#include <string>
#include <array>
#include "Colour.h"
#include "TexturePoint.h"
#include "TextureMap.h"

struct ModelTriangle {
    std::array<glm::vec3, 3> vertices{};
    std::array<TexturePoint, 3> texturePoints{};
    std::array<glm::vec3, 3> normals{};
    Colour colour{};
    std::unique_ptr<TextureMap> textureMap{};
    glm::vec3 calcNormal();
    bool reflection = false;
    bool refraction = false;

    ModelTriangle();
    ModelTriangle(const glm::vec3 &v0, const glm::vec3 &v1, const glm::vec3 &v2, Colour trigColour);
    ModelTriangle(const ModelTriangle&);


    friend std::ostream &operator<<(std::ostream &os, const ModelTriangle &triangle);
    glm::vec3 calcBarycentric(glm::vec3 point);
};
