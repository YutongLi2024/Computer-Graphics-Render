#include "CanvasTriangle.h"
#include <algorithm>

bool CanvasTriangle::inBox(int32_t xMin, int32_t yMin, int32_t xMax, int32_t yMax) const {
    bool xInBox = false;
    bool yInBox = false;
    for (int i = 0; i < 3; i++) {
        if (vertices[i].x > xMin && vertices[i].x < xMax) {
            xInBox = true;
        }
        if (vertices[i].y > xMin && vertices[i].y < xMax) {
            yInBox = true;
        }
        if (xInBox && yInBox) return true;
    }
    return false;
}

std::map<int32_t, std::vector<int32_t>> CanvasTriangle::getY2XMap() const {
    auto x = std::map<int32_t, std::vector<int32_t>>();
    for (auto& line : lines) {
        auto xs = line.getY2XMap();
        for (const auto& v : xs) {
            auto& a = x[v.first];
            a.insert(std::end(a), std::begin(v.second), std::end(v.second));
        }
    }
    return x;
}

glm::vec3 CanvasTriangle::calcBarycentricCoord(float x, float y) const {
    auto u = (vertices[1].y - vertices[2].y) * (x - vertices[2].x) 
           + (vertices[2].x - vertices[1].x) * (y - vertices[2].y);
    auto uDenom = (vertices[1].y - vertices[2].y) * (vertices[0].x - vertices[2].x) 
                + (vertices[2].x - vertices[1].x) * (vertices[0].y - vertices[2].y);

    u /= uDenom;

    auto v = (vertices[2].y - vertices[0].y) * (x - vertices[2].x) 
           + (vertices[0].x - vertices[2].x) * (y - vertices[2].y);
    auto vDenom = (vertices[1].y - vertices[2].y) * (vertices[0].x - vertices[2].x) 
                + (vertices[2].x - vertices[1].x) * (vertices[0].y - vertices[2].y);
    
    v /= vDenom;
    return glm::vec3(u, v, (1.0 - u - v));
}

CanvasTriangle CanvasTriangle::calcTransTriangle(const ModelTriangle& triangle, Camera& camera, float width, float height) {
    auto points = std::array<CanvasPoint, 3>();
    for (int i= 0; i < 3; i++) {
        auto vertex = (triangle.vertices[i] - camera.position) * camera.orient;
        auto u = (camera.focal_length * vertex[0] / vertex[2]) + 0.5f * width;
        auto v = (camera.focal_length * vertex[1] / vertex[2]) + 0.5f * height;
        points[i].x = u;
        points[i].y = v;
        points[i].depth = -vertex[2];
        points[i].brightness = 1.0f;
        points[i].texturePoint = triangle.texturePoints[i];
    }
    auto transTriangle = CanvasTriangle(points);
    transTriangle.setColour(triangle.colour);
    if (triangle.textureMap.get()) {
        transTriangle.setTextureMap(triangle.textureMap);
    }
    return transTriangle;
}


std::ostream& operator<<(std::ostream& os, const CanvasTriangle& triangle) {
    os << triangle.vertices[0] << triangle.vertices[1] << triangle.vertices[2];
    return os;
}
