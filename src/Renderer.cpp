#include "Renderer.h"
#include <CanvasTriangle.h>
#include <algorithm>
#include <tuple>
#include <RayTriangleIntersection.h>
#include <numeric>
#include <cmath>


std::unique_ptr<Renderer> Renderer::getRenderer(RenderType type) {
    switch (type) {
        case RenderType::Wireframe:
            return std::make_unique<WireframeRenderer>();
        case RenderType::Rasterized:
            return std::make_unique<RasterizedRenderer>();
        case RenderType::Raytraced:
            return std::make_unique<RaytracedRenderer>();
        default:
            throw std::runtime_error("Type Error!");
            break;
    }
}

#pragma region WireframeRenderer
void WireframeRenderer::draw(DrawingWindow& window, Camera& camera, const std::vector<ModelTriangle>& triangles,
    Config& config) {
    for (auto& t : triangles) {
        auto triangle = CanvasTriangle::calcTransTriangle(t, camera, (float)window.width, (float)window.height);
        triangle.setLineColour(std::make_unique<Colour>(Colour(255, 255, 255)));
        for (auto& line : triangle.getLines()) {
            for (const auto& pixel : line.getPixels()) {
                if (pixel.x >= 0 && pixel.x < window.width && pixel.y >= 0 && pixel.y < window.height) {
                    window.setPixelColour((size_t)pixel.x, (size_t)pixel.y, line.getColour().Value());
                }
            }
        }
    }
}
#pragma endregion

#pragma region RasterizedRenderer
void RasterizedRenderer::draw(DrawingWindow& window, Camera& camera, const std::vector<ModelTriangle>& triangles, Config& config) {
    std::vector<double> depthBuf;
    depthBuf.resize(window.width * window.height, 0.0);
    for (auto& triangle : triangles) {
        auto tria = CanvasTriangle::calcTransTriangle(triangle, camera, (float)window.width, (float)window.height);
        if (!tria.inBox(0, 0, (int32_t)window.width, (int32_t)window.height)) 
            continue;
        if (!tria.getColour().get() && !tria.getTextureMap().get())
            continue;

        auto& vertices = tria.getVertices();
        auto yMin = (int32_t)std::min({ vertices[0].y, vertices[1].y, vertices[2].y });
        auto yMax = (int32_t)std::max({ vertices[0].y, vertices[1].y, vertices[2].y });

        auto xCoords = tria.getY2XMap();
        std::map<int32_t, std::tuple<int32_t, int32_t>> map;
        for (const auto& i : xCoords) {
            int32_t min = *std::min_element(std::begin(i.second), std::end(i.second));
            int32_t max = *std::max_element(std::begin(i.second), std::end(i.second));
            map[i.first] = std::tuple<int32_t, int32_t>(min, max);
        }
        
        // only draw coordinates in the screen
        yMin = std::max(yMin, 0);
        yMax = std::min(yMax, (int32_t)window.height);

        for (int32_t y = yMin; y < yMax; y++) {
            auto xMin = std::get<0>(map[y]);
            auto xMax = std::get<1>(map[y]);
            // only draw coordinates in the screen
            xMin = std::max(xMin, 0);
            xMax = std::min(xMax, (int32_t)window.width);
            for (int32_t x = xMin; x < xMax; ++x) {
                auto center = tria.calcBarycentricCoord((float)x, (float)y);
                auto zValue = (1.0 / vertices[0].depth * center[0]) + (1.0 / vertices[1].depth * center[1]) + (1.0 / vertices[2].depth * center[2]);
                if (tria.getTextureMap().get()) {
                    // for Perspective Correction
                    auto pixel = getPerspTexturePixel(center, *(tria.getTextureMap().get()), vertices, zValue);
                    if (zValue > depthBuf[(y * window.width) + x]) {
                        window.setPixelColour(x, y, pixel);
                        depthBuf[(y * window.width) + x] = zValue;
                    }
                }
                else if (tria.getColour().get()) {
                    if (zValue > depthBuf[(y * window.width) + x]) {
                        window.setPixelColour(x, y, tria.getColour()->Value());
                        depthBuf[(y * window.width) + x] = zValue;
                    }
                }
            }
        }
    }
}

uint32_t RasterizedRenderer::getPerspTexturePixel(const glm::vec3& center, const TextureMap& textureMap, const std::array<CanvasPoint, 3>& vertices, double zValue) {
    auto u = (center[0] * vertices[0].texturePoint.x / vertices[0].depth)
        + (center[1] * vertices[1].texturePoint.x / vertices[1].depth)
        + (center[2] * vertices[2].texturePoint.x / vertices[2].depth);
    auto v = (center[0] * vertices[0].texturePoint.y / vertices[0].depth)
        + (center[1] * vertices[1].texturePoint.y / vertices[1].depth)
        + (center[2] * vertices[2].texturePoint.y / vertices[2].depth);
    auto x = (int32_t)round(u * textureMap.width / zValue);
    auto y = (int32_t)round(v * textureMap.height / zValue);
    return textureMap.getPixel(x, y);
}

#pragma endregion

#pragma region RaytracedRenderer
const uint32_t RaytracedRenderer::maxReflection = 15;
const uint32_t RaytracedRenderer::maxRefraction = 15;
const float RaytracedRenderer::minShadowDist = 0.01;
const float RaytracedRenderer::refractionRatio = 2.0;

void RaytracedRenderer::draw(DrawingWindow& window, Camera& camera, const std::vector<ModelTriangle>& triangles,
    Config& config) {
    for (size_t y = 0; y < window.height; y++) {
        for (size_t x = 0; x < window.width; x++) {
            auto surfPt = glm::vec3{ x - 0.5f * window.width, y - 0.5f * window.height, camera.focal_length };
            auto rayOrig = camera.position;
            auto rayDir = (camera.position - surfPt) * inverse(camera.orient);
            auto intersection = rayTraceRecursively(rayOrig, rayDir, triangles);
            if (!intersection.get())
                continue;

            auto val = intersection.get();
            auto colour = val->intersectedTriangle.colour;
            colour.brightness = 0;

            if (config.softShadow) {
                auto cluster = getLightCluster(val->intersectionPoint, config.lightPosition, config.lightPointNum, config.lightRadius);
                size_t receiveLights = 0;
                for (auto& l : cluster) {
                    if (isReceiveLight(val->intersectionPoint, l, triangles, val->triangleIndex))
                        receiveLights++;
                }
                auto ratio =  (float)receiveLights / (float)cluster.size();
                colour.brightness = calcBrightness(camera, val->intersectionPoint, val->intersectedTriangle, config);
                colour.brightness *= ratio;
            }
            else {
                if (isReceiveLight(val->intersectionPoint, config.lightPosition, triangles, val->triangleIndex)) {
                    colour.brightness = calcBrightness(camera, val->intersectionPoint, val->intersectedTriangle, config);
                }
            }
            colour.brightness = std::max(colour.brightness, config.ambient);

            window.setPixelColour(x, y, colour.Value());
        }
    }
}

std::unique_ptr<RayTriangleIntersection> RaytracedRenderer::rayTraceRecursively(
    glm::vec3& rayOrig, glm::vec3& rayDir, const std::vector<ModelTriangle>& triangles) {
    auto intersection = rayTrace(rayOrig, rayDir, triangles);
    uint32_t reflections = 0;
    uint32_t refractions = 0;
    glm::vec3 curRayDir = rayDir;
    while (intersection.get() && intersection.get()->intersectedTriangle.reflection) {
        if (reflections > maxReflection) {
            return std::unique_ptr<RayTriangleIntersection>(nullptr);
            //break;
        }
        auto norm = intersection->intersectedTriangle.calcNormal();
        auto reflectDir = curRayDir - (2.0f * norm * glm::dot(curRayDir, norm));
        intersection = rayTrace(intersection->intersectionPoint, reflectDir, triangles, intersection->distanceFromCamera);
        //curRayDir = reflectDir;
        reflections++;
    }

    curRayDir = rayDir;
    while (intersection.get() && intersection.get()->intersectedTriangle.refraction) {
        if (refractions > maxRefraction) {
            return std::unique_ptr<RayTriangleIntersection>(nullptr);
        }
        auto norm = intersection->intersectedTriangle.calcNormal();
        //auto refractDir = rayDir - (2.0f * norm * glm::dot(rayDir, norm)); 
        //float itea = refractionRatio;
        ////float cosa1 = abs(glm::dot(rayDir, norm));
        //float cosa1 = -(glm::dot(curRayDir, norm));
        //float cosa2 = sqrt(1 - (1 / (itea * itea) * (1 - cosa1 * cosa1)));
        //auto refractDir = (1 / itea) * curRayDir + (cosa1 / itea - cosa2) * norm;

        auto refract_dir = getRefractDir(curRayDir, norm, refractionRatio);
        //auto refract_dir = rayDir - (2.0f * norm * glm::dot(rayDir, norm));
        glm::vec3 refract_orig = glm::dot(refract_dir , norm) < 0 ? intersection->intersectionPoint - norm * 0.03f : intersection->intersectionPoint + norm * 0.03f;
        intersection = rayTrace(refract_orig, refract_dir, triangles, intersection->distanceFromCamera);
        //curRayDir = refract_dir;
        refractions++;
    }
    
    return intersection;
}

glm::vec3 RaytracedRenderer::getRefractDir(const glm::vec3& I, const glm::vec3& N, const float eta_t, const float eta_i)
{
    float cosi = -std::max(-1.f, std::min(1.f, glm::dot( I, N)));
    if (cosi < 0) return getRefractDir(I, -N, eta_i, eta_t);
    float eta = eta_i / eta_t;
    float k = 1 - eta * eta * (1 - cosi * cosi);
    return k < 0 ? glm::vec3{ 0,0,0 } : I * eta + N * (eta * cosi - std::sqrt(k));
}


std::unique_ptr<RayTriangleIntersection> RaytracedRenderer::rayTrace(
    glm::vec3& rayOrig, glm::vec3& rayDir, const std::vector<ModelTriangle>& triangles, float dist) {
    std::unique_ptr<RayTriangleIntersection> intersection;
    for (int i = 0; i < triangles.size(); i++) {
        auto& triangle = triangles[i];
        auto tempIntersection = calcIntersection(rayOrig, rayDir, triangle);
        if (tempIntersection.get()) {
            auto distance = (*tempIntersection.get())[0];
            if (!intersection.get() || distance < intersection.get()->distanceFromCamera) {
                auto point = rayOrig + (distance * rayDir);
                intersection = std::make_unique<RayTriangleIntersection>(RayTriangleIntersection(point, distance + dist, triangle, i));
            }
        }
    }
    return intersection;
}

inline std::unique_ptr<glm::vec3> RaytracedRenderer::calcIntersection(
    glm::vec3& rayOrig, glm::vec3& rayDir, const ModelTriangle& triangle) {
    glm::vec3 pointVec = rayOrig - triangle.vertices[0];
    glm::mat3 mat(-rayDir, triangle.vertices[1] - triangle.vertices[0], triangle.vertices[2] - triangle.vertices[0]);

    glm::vec3 intersection = glm::inverse(mat) * pointVec;
    auto t = intersection[0];
    auto u = intersection[1];
    auto v = intersection[2];
    if ((t > 0) && (u >= 0.0) && (u <= 1.0) && (v >= 0.0) && (v <= 1.0) && ((u + v) <= 1.0) ) {
        return std::make_unique<glm::vec3>(intersection);
    }
    return std::unique_ptr<glm::vec3>(nullptr);
}

bool RaytracedRenderer::isReceiveLight(glm::vec3& point, glm::vec3& light, const std::vector<ModelTriangle>& triangles, size_t currTriangleIdx) {
    auto shadowRay = light - point;
    for (int i = 0; i < triangles.size(); i++) {
        if (i == currTriangleIdx) continue;
        auto& triangle = triangles[i];
        auto intersection = calcIntersection(point, shadowRay, triangle);
        if (intersection.get()) {
            auto distance = (*intersection.get())[0];
            if (distance > minShadowDist && distance < glm::length(shadowRay)) {
                return false;
            }
        }
    }
    return true;
}

std::vector<glm::vec3> RaytracedRenderer::getLightCluster(glm::vec3 orig, glm::vec3& lightPos, uint32_t lightPointNum, float lightRadius) const {
    uint32_t row = floor(sqrt(lightPointNum));
    auto step = (lightRadius * 2.0) / row;
    // create a light plane
    std::vector<glm::vec3> cluster;
    for (uint32_t i = 0; i < row; i++) {
        for (uint32_t j = 0; j < row; j++) {
            auto x = step * i - lightRadius;
            auto y = step * j - lightRadius;
            cluster.emplace_back(x, y, 0);
        }
    }
    // rotate the light plane to face the point
    if (orig != lightPos) {
        auto currDir = glm::vec3{ 0, 0, 1 };
        auto newDir = orig - lightPos;
        auto angle = float(acos(glm::dot(currDir, newDir)));
        auto axis = glm::normalize(glm::cross(currDir, newDir));
        for (auto& l : cluster) {
            auto a = float(cos(angle)) * l;
            auto b = float(sin(angle)) * glm::cross(axis, l);
            auto c = (float)(1.0 - cos(angle)) * glm::dot(axis, l) * axis;
            l = a + b + c;
        }
    }
    for (auto& l : cluster) {
        l += lightPos;
    }
    return cluster;
}

double RaytracedRenderer::calcBrightness(Camera& camera, glm::vec3 point, ModelTriangle& triangle, Config& config) {
    double result = 0.0f;
    const auto totalWeight = config.intensityWeight + config.diffuseWeight + config.specularWeight;
    const double intensityWeight = config.intensityWeight / totalWeight;
    const double diffuseWeight = config.diffuseWeight / totalWeight;
    const double specularWeight = config.specularWeight / totalWeight;
    const uint32_t specularExponent = config.specularExponent;

    switch (config.shadingMode) {
    case ShadingMode::None: {
        auto normal = triangle.calcNormal();
        result += intensityWeight * getIntensityFactor(point, normal, config.lightPosition, config.lightStrength);
        result += diffuseWeight * getDiffuseFactor(point, normal, config.lightPosition);
        result += specularWeight * getSpecularFactor(point, normal, config.lightPosition, camera.position, specularExponent);
        break;
    }
    case ShadingMode::Gouraud: {
        double intensity = 0.f;
        double diffuse = 0.f;
        double specular = 0.f;
        auto center = triangle.calcBarycentric(point);
        for (int i = 0; i < 3; ++i) {
            intensity += center[i] * getIntensityFactor(point, triangle.normals[i], config.lightPosition, config.lightStrength);
            diffuse += center[i] * getDiffuseFactor(point, triangle.normals[i], config.lightPosition);
            specular += center[i] * getSpecularFactor(point, triangle.normals[i], config.lightPosition, camera.position, specularExponent);
        }
        result += intensityWeight * intensity;
        result += diffuseWeight * diffuse;
        result += specularWeight * specular;
        break;
    }
    case ShadingMode::Phong: {
        auto center = triangle.calcBarycentric(point);
        auto averageNorm = (triangle.normals[0] * center[0]) + (triangle.normals[1] * center[1]) + (triangle.normals[2] * center[2]);
        result += intensityWeight * getIntensityFactor(point, averageNorm, config.lightPosition, config.lightStrength);
        result += diffuseWeight * getDiffuseFactor(point, averageNorm, config.lightPosition);
        result += specularWeight * getSpecularFactor(point, averageNorm, config.lightPosition, camera.position, specularExponent);
        break;
    }
    default:
        break;
    }
    return result;
}
#pragma endregion


