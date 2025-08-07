#pragma once
#include <vector>
#include <array>
#include <CanvasPoint.h>
#include "Colour.h"
#include "DrawingWindow.h"
#include <map>

class CanvasLine {

public:
    CanvasLine(CanvasPoint start, CanvasPoint end) : CanvasLine(start, end, Colour()) {}
    CanvasLine(CanvasPoint start, CanvasPoint end, Colour colour) : colour(std::move(colour)), points({ start, end }) {
        std::vector<CanvasPoint> pts;
        float steps = std::max(abs(end.x - start.x), abs(end.y - start.y));
        float xStep = (end.x - start.x) / steps;
        float yStep = (end.y - start.y) / steps;
        for (int i = 0; i < steps; i++) {
            float x = round(start.x + i * xStep);
            float y = round(start.y + i * yStep);
            pts.emplace_back(x, y);
        }
        pixels = pts;
    }
    const std::array<CanvasPoint, 2>& getPoints() const { return points; }
    const std::vector<CanvasPoint>& getPixels() const { return pixels; }
    const Colour& getColour() const { return colour; }
    void setColour(const Colour& v) { colour = v; }

    // a y-coord to vec(x-coord) map
    std::map<int32_t, std::vector<int32_t>> getY2XMap() const {
        std::map<int32_t, std::vector<int32_t>> y2xMap;
        for (const auto& pixel : this->pixels) {
            y2xMap[(int32_t)pixel.y].emplace_back((int32_t)pixel.x);
        }
        return y2xMap;
    }
private:
    std::array<CanvasPoint, 2> points;
    std::vector<CanvasPoint> pixels;
    Colour colour;
};
