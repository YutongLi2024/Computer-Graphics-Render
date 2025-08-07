#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>
//#include <ModelTriangle.h>
#include <Colour.h>

class ModelTriangle;
std::vector<std::string> split(const std::string &line, char delimiter);
std::vector<ModelTriangle> readOBJFile(const std::string& filename, float scale = 1.0, const Colour& default_colour = Colour());