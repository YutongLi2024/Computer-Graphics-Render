#include <algorithm>
#include <sstream>
#include "Utils.h"
#include <map>
#include <ModelTriangle.h>

std::vector<std::string> split(const std::string &line, char delimiter) {
	auto haystack = line;
	std::vector<std::string> tokens;
	size_t pos;
	while ((pos = haystack.find(delimiter)) != std::string::npos) {
		tokens.push_back(haystack.substr(0, pos));
		haystack.erase(0, pos + 1);
	}
	// Push the remaining chars onto the vector
	tokens.push_back(haystack);
	return tokens;
}

struct Material {
    Colour colour;
    uint32_t illum;
    std::unique_ptr<TextureMap> textureMap;
    
    Material() {}
    Material(const Material& v) {
        colour = v.colour;
        illum = v.illum;
        if (v.textureMap.get()) {
            textureMap = std::make_unique<TextureMap>(*v.textureMap.get());
        }
    }
};

std::map<std::string, Material> readMatFile(const std::string& filename) {
    std::ifstream file(filename, std::ifstream::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Could not find mtl file. Maybe you can move the file to the project directory!");
    }
    std::string line;
    std::map<std::string, Material> materials;
    std::string matName;
    while (std::getline(file, line)) {
        auto strs = split(line, ' ');
        if (strs.empty() || 
            strs.size() == 1 && strs[0].empty() ||
            strs[0].rfind("#", 0) == 0)
            continue;

        if (strs[0] == "newmtl") {
            matName = strs[1];
        } else if (strs[0] == "illum") {
            materials[matName].illum = std::stoi(strs[1]);
        } else if (strs[0] == "Kd") {
            auto c = Colour((int)round(std::stof(strs[1]) * 255.0), (int)round(std::stof(strs[2]) * 255.0), (int)round(std::stof(strs[3]) * 255.0));
            materials[matName].colour = c;
        } else if (strs[0] == "map_Kd") {
            auto map = TextureMap(strs[1]);
            materials[matName].textureMap = std::make_unique<TextureMap>(map);
        }
        else {
            std::cout << "Mtl file attr header error: " << strs[0] << std::endl;
        }
    }
    file.close();
    return materials;
}

std::vector<ModelTriangle> readOBJFile(const std::string& filename, float scale, const Colour& color) {
    std::ifstream file(filename, std::ifstream::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Could not find obj file. Maybe you can move the file to the project directory!");
    }
    std::string line;
    std::vector<glm::vec3> vertices;         // (v)
    std::vector<glm::vec3> normals;          // (vn)
    std::vector<glm::vec2> texCoords;        // (vt)
    std::vector<ModelTriangle> triangles;
    std::map<std::string, Material> materials;
    std::unique_ptr<Material> currentMaterial;

    while (std::getline(file, line)) {
        auto strs = split(line, ' ');

        if (strs.empty() ||
            strs.size() == 1 && strs[0].empty() ||
            strs[0].rfind("#", 0) == 0 ||
            strs[0] == "o") 
            continue;

        if (strs[0] == "v") {
            vertices.emplace_back(-std::stof(strs[1]) * scale, std::stof(strs[2]) * scale, std::stof(strs[3]) * scale);
        } else if (strs[0] == "vt") {
            texCoords.emplace_back(std::stof(strs[1]), std::stof(strs[2]));
        } else if (strs[0] == "vn") {
            auto norm = -glm::normalize(glm::vec3{ std::stof(strs[1]), std::stof(strs[2]), std::stof(strs[3]) });
            normals.emplace_back(norm);
        } else if (strs[0] == "f") {
            auto triangle = ModelTriangle();
            for (int i= 0; i < 3; i++) {
                auto attrs = split(strs[i + 1], '/');
                triangle.vertices[i] = vertices[std::stoi(attrs[0]) - 1];
                if (attrs.size() > 1 && !attrs[1].empty()) {
                    auto tv = texCoords[std::stoi(attrs[1]) - 1];
                    triangle.texturePoints[i] = TexturePoint(tv[0], tv[1]);
                }
                if (attrs.size() > 2 && !attrs[2].empty()) {
                    auto vn = normals[std::stoi(attrs[2]) - 1];
                    triangle.normals[i] = vn;
                }
            }
            if (currentMaterial.get()) {
                triangle.colour = currentMaterial->colour;
                if (currentMaterial->textureMap.get()) {
                    triangle.textureMap = std::make_unique<TextureMap>(*(currentMaterial->textureMap.get()));
                }
                if (currentMaterial->illum == 3) {
                    triangle.reflection = true;
                }
                if (currentMaterial->illum == 6) {
                    triangle.refraction = true;
                }
            }
            else {
                triangle.colour = color;
            }
            triangles.emplace_back(triangle);
        } else if (strs[0] == "usemtl") {
            currentMaterial = std::make_unique<Material>(materials.at(strs[1]));
        } else if (strs[0] == "mtllib") {
            auto mtlT = readMatFile(strs[1]);
            materials.insert(mtlT.begin(), mtlT.end());
            if (!currentMaterial.get()) {
                if (materials.count("")) {
                    currentMaterial = std::make_unique<Material>(materials[""]);
                }
            }
        } else {
            std::cout << "Obj file attr header error: " << strs[0] << std::endl;
        }
    }
    file.close();
    return triangles;
}
