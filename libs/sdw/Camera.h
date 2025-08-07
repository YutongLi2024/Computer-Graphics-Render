#pragma once
#include <glm/glm.hpp>
#define _USE_MATH_DEFINES
#include <math.h>
#define RADIANS(a) a*M_PI/180.0
class Camera {
public:
    Camera(glm::vec3 position, float focal_length) : position(position), focal_length(focal_length) {
    }
    glm::vec3 position;
    glm::mat3 orient{};
    float focal_length;
    void rotateXPos(float deg) {
        auto rad = RADIANS(deg);
        auto m = glm::mat3(
            1, 0, 0,
            0, cos(rad), sin(rad),
            0, -sin(rad), cos(rad)
        );
        position = m * position;
    }
    void rotateYPos(float deg) {
        auto rad = RADIANS(deg);
        auto m = glm::mat3(
            cos(rad), 0, -sin(rad),
            0, 1, 0,
            sin(rad), 0, cos(rad)
        );
        position = m * position;
    }
    void lookAt(glm::vec3 point) {
        // Forward
        orient[2] = glm::normalize(position - point);
        // Right
        orient[0] = glm::normalize(glm::cross(glm::vec3(0, 1, 0), orient[2]));
        // Up
        orient[1] = glm::normalize(glm::cross(orient[2], orient[0]));
    }
};