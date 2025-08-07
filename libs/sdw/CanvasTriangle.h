#pragma once

#include <CanvasPoint.h>
#include <CanvasLine.h>
#include <array>
#include <TextureMap.h>

#include "glm/glm.hpp"
#include <ModelTriangle.h>
#include "Camera.h"

class CanvasTriangle {

public:
    explicit CanvasTriangle(std::array<CanvasPoint, 3> vertices) :
        lines({ CanvasLine(vertices[0], vertices[1]), CanvasLine(vertices[1], vertices[2]), CanvasLine(vertices[2], vertices[0]) }),
        vertices(vertices) { }
    CanvasTriangle(CanvasPoint x, CanvasPoint y, CanvasPoint z) :
        lines({ CanvasLine(x, y), CanvasLine(y, z), CanvasLine(z, x) }), vertices({ x, y, z }) {}

    // getter & setter
    const std::array<CanvasPoint, 3>& getVertices() const { return vertices; }
    const std::unique_ptr<TextureMap>& getTextureMap() const { return textureMap; }
    void setTextureMap(const std::unique_ptr<TextureMap>& v) { this->textureMap = std::make_unique<TextureMap>(*v.get()); }
    const std::unique_ptr<Colour>& getColour() const { return this->colour; };
    void setColour(const Colour& v) { this->colour = std::make_unique<Colour>(v); }
    const std::array<CanvasLine, 3>& getLines() const { return lines; }
    const std::unique_ptr<Colour>& getLineColour() const { return lineColour; }
    void setLineColour(const std::unique_ptr<Colour>& v) {
        if (v.get())
            this->lineColour = std::make_unique<Colour>(*v.get());
        for (auto& l : lines) {
            if (v.get()) {
                l.setColour(*v.get());
            }
            else {
                l.setColour(Colour());
            }
        }
    }

    std::map<int32_t, std::vector<int32_t>> getY2XMap() const;
    bool inBox(int32_t start_x, int32_t end_x, int32_t start_y, int32_t end_y) const;
    glm::vec3 calcBarycentricCoord(float x, float y) const;
    static CanvasTriangle calcTransTriangle(const ModelTriangle& triangle, Camera& camera, float canvas_width, float canvas_height);

    friend std::ostream& operator<<(std::ostream& os, const CanvasTriangle& triangle);

private:
    std::array<CanvasPoint, 3> vertices;
    std::unique_ptr<TextureMap> textureMap;

    std::array<CanvasLine, 3> lines;
    std::unique_ptr<Colour> lineColour;
    std::unique_ptr<Colour> colour;

};

std::ostream& operator<<(std::ostream& os, const CanvasTriangle& triangle);
