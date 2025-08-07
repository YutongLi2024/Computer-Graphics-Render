#pragma once
#include <DrawingWindow.h>
#include <ModelTriangle.h>
#include "Camera.h"
#include "Config.h"
#include <memory>
#include <CanvasPoint.h>
#include <RayTriangleIntersection.h>

enum class RenderType { Wireframe, Rasterized, Raytraced };
class Renderer {
public:
    virtual void draw(DrawingWindow &window, Camera &camera, const std::vector<ModelTriangle> &triangles,
                      Config &config) = 0;
    static std::unique_ptr<Renderer> getRenderer(RenderType type);
};

class WireframeRenderer : public Renderer {
public:
    void draw(DrawingWindow& window, Camera& camera, const std::vector<ModelTriangle>& triangles, Config& config) override;
};

class RasterizedRenderer : public Renderer {
public:
    void draw(DrawingWindow& window, Camera& camera, const std::vector<ModelTriangle>& triangles, Config& config) override;
private:
    uint32_t getPerspTexturePixel(const glm::vec3& center, const TextureMap& textureMap, const std::array<CanvasPoint, 3>& vertices, double zValue);
};

class RaytracedRenderer : public Renderer {
public:
    void draw(DrawingWindow& window, Camera& camera, const std::vector<ModelTriangle>& triangles, Config& config) override;

protected:
    std::unique_ptr<RayTriangleIntersection> rayTraceRecursively(glm::vec3& rayOrig, glm::vec3& rayDir, const std::vector<ModelTriangle>& triangles);
    std::unique_ptr<RayTriangleIntersection> rayTrace(glm::vec3& rayOrig, glm::vec3& rayDir, const std::vector<ModelTriangle>& triangles, float existingDistance = 0);
    std::unique_ptr<glm::vec3> calcIntersection(glm::vec3& rayOrig, glm::vec3& rayDir, const ModelTriangle& triangle);
    bool isReceiveLight(glm::vec3& point, glm::vec3& light, const std::vector<ModelTriangle>& triangles, size_t currTriangleIdx);
    double calcBrightness(Camera& camera, glm::vec3 point, ModelTriangle& triangle, Config& config);
    // for soft shadow
    std::vector<glm::vec3> getLightCluster(glm::vec3 orig, glm::vec3& lightPos, uint32_t lightPointNum, float lightRadius) const;
    // for refraction
    glm::vec3 getRefractDir(const glm::vec3& I, const glm::vec3& N, const float eta_t, const float eta_i = 1.f);
private:
    // light components
    double getIntensityFactor(glm::vec3 point, glm::vec3& normal, glm::vec3& lightPos, float strength) {
        auto distance = glm::length(point - lightPos);
        auto intensity = strength / (4 * M_PI * std::pow(distance, 2));
        return (intensity > 1.0) ? 1.0 : intensity;
    }

    double getDiffuseFactor(glm::vec3& point, glm::vec3& normal, glm::vec3& lightPos) {
        auto lightDir = glm::normalize(point - lightPos);
        auto result = glm::dot(normal, lightDir);
        return (result < 0) ? 0 : result;
    }

    double getSpecularFactor(glm::vec3& point, glm::vec3& normal, glm::vec3& lightPos, glm::vec3& camPos, uint32_t exponentVal) {
        auto lightDir = glm::normalize(point - lightPos);
        auto reflection = lightDir - (2.0f * normal * glm::dot(lightPos, normal));
        auto view = glm::normalize(point - camPos);
        auto result = std::pow(glm::dot(glm::normalize(reflection), view), exponentVal);
        return (result < 0) ? 0 : result;
    }

    static const uint32_t maxReflection;
    static const uint32_t maxRefraction;
    static const float minShadowDist;
    static const float refractionRatio;
};
