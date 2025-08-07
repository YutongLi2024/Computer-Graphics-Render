#include <DrawingWindow.h>
#include <glm/glm.hpp>
#include "Renderer.h"
#include "Utils.h"


#define WIDTH 640
#define HEIGHT 480

static int frames = 0;

enum class Prefab {
    Sphere,
    CornellBox,
    CornellBoxCorrectTextured,
    CornellBoxSoftShadow,
    CornellBoxReflection,
    CornellBoxRefraction,
    Hackspace,
};

struct Model {
    Model() = default;
    explicit Model(Prefab config);
    void renderFrame(DrawingWindow& window, void(*eventHandler)(SDL_Event event, DrawingWindow& window, Model& m));

    RenderType renderer = RenderType::Raytraced;
    std::vector<ModelTriangle> triangles;
    Camera camera = Camera(glm::vec3(), 0);
    Config config;
    float moveSpeed = 1.0;
};

Model::Model(Prefab prefab) {
    switch (prefab) {
        case Prefab::Sphere:
            triangles = readOBJFile("sphere.obj", 1.0, Colour(255, 0, 0));
            camera = Camera(glm::vec3{ 0, 2.f, 6.f }, 800);
            camera.lookAt(glm::vec3(0, 1.5f, 0));
            moveSpeed = 5.0;
            config.lightPosition = glm::vec3{ 0.f, 4.f, 4.f };
            config.lightStrength = 200;
            config.specularExponent = 32;
            config.shadingMode = ShadingMode::Phong;
            config.intensityWeight = 0.5f;
            config.specularWeight = 0.3f;
            config.diffuseWeight = 0.2f;
            break;
        case Prefab::CornellBox:
            triangles = readOBJFile("cornell-box.obj", 0.17f);
            camera = Camera(glm::vec3{0, 0, 5.f}, 1500);
            break;
        case Prefab::CornellBoxCorrectTextured:
            triangles = readOBJFile("cornell-box-textured.obj", 0.17f);
            renderer = RenderType::Rasterized;
            camera = Camera(glm::vec3{0, 0, 5.f}, 1500);
            break;
        case Prefab::CornellBoxSoftShadow:
            triangles = readOBJFile("cornell-box.obj", 0.17f);
            renderer = RenderType::Raytraced;
            camera = Camera(glm::vec3{0, 0, 5.f}, 1500);
            moveSpeed=20;
            config.ambient = 0.1f;
            config.softShadow = true;
            config.lightRadius = 0.1f;
            config.lightPointNum = 100;
            break;
        case Prefab::CornellBoxReflection:
            triangles = readOBJFile("cornell-box-reflection.obj", 0.17f);
            renderer = RenderType::Raytraced;
            camera = Camera(glm::vec3{0, 0, 5.f}, 1500);
            break;
        case Prefab::CornellBoxRefraction:
            triangles = readOBJFile("cornell-box-refraction.obj", 0.17f);
            renderer = RenderType::Raytraced;
            camera = Camera(glm::vec3{ 0, 0, 5.f }, 1500);
            break;
        case Prefab::Hackspace:
            triangles = readOBJFile("hackspace.obj", 1.0);
            renderer = RenderType::Rasterized;
            moveSpeed = 100;
            camera = Camera(glm::vec3{ 0, 0, 600 }, 600);
            camera.lookAt(glm::vec3{ -225, 225, 0 });
            break;
        default:
            break;
    }
}

void Model::renderFrame(DrawingWindow &window, void(*eventHandler)(SDL_Event event, DrawingWindow &window, Model &m)) {
    SDL_Event event;
    if (window.pollForInputEvents(event) && eventHandler != nullptr) {
        eventHandler(event, window, (Model &) *this);
    };
    window.clearPixels();
    auto r = Renderer::getRenderer(renderer);
    r->draw(window, camera, triangles, config);
    window.renderFrame();
}

void handleEvent(SDL_Event event, DrawingWindow &window, Model &m) {
    if (event.type == SDL_KEYDOWN) {
        // control camera position 
        if (event.key.keysym.sym == SDLK_w) {               // forward
            m.camera.position[2] -= (0.01f * m.moveSpeed);
        } else if (event.key.keysym.sym == SDLK_s) {        // backward
            m.camera.position[2] += (0.01f * m.moveSpeed);
        } else if (event.key.keysym.sym == SDLK_a) {        // left
            m.camera.position[0] += (0.01f * m.moveSpeed);
        } else if (event.key.keysym.sym == SDLK_d) {        // right
            m.camera.position[0] -= (0.01f * m.moveSpeed);
        } else if (event.key.keysym.sym == SDLK_LSHIFT) {   // up
            m.camera.position[1] += (0.01f * m.moveSpeed);
        } else if (event.key.keysym.sym == SDLK_LCTRL) {    // down
            m.camera.position[1] -= (0.01f * m.moveSpeed);

        // control camera rotation 
        } else if (event.key.keysym.sym == SDLK_UP) {
            m.camera.rotateXPos(1);
        } else if (event.key.keysym.sym == SDLK_DOWN) {
            m.camera.rotateXPos(-1);
        } else if (event.key.keysym.sym == SDLK_RIGHT) {
            m.camera.rotateYPos(1);
        } else if (event.key.keysym.sym == SDLK_LEFT) {
            m.camera.rotateYPos(-1);

        // control renderer switch
        } else if (event.key.keysym.sym == SDLK_1) {
            m.renderer = RenderType::Wireframe;
        } else if (event.key.keysym.sym == SDLK_2) {
            m.renderer = RenderType::Rasterized;
        } else if (event.key.keysym.sym == SDLK_3) {
            m.renderer = RenderType::Raytraced;

        // control shading mode switch
        } else if (event.key.keysym.sym == SDLK_4) {
            m.config.shadingMode = ShadingMode::None;
        } else if (event.key.keysym.sym == SDLK_5) {
            m.config.shadingMode = ShadingMode::Gouraud;
        } else if (event.key.keysym.sym == SDLK_6) {
            m.config.shadingMode = ShadingMode::Phong;
        }
    } else if (event.type == SDL_MOUSEBUTTONDOWN) window.savePPM("output.ppm");
}

void renderAndSaveFrame(DrawingWindow& window, Model& model) {
    model.renderFrame(window, nullptr);
    auto fileName = "./video/" + std::to_string(frames) + ".bmp";
    window.saveBMP(fileName);
    frames++;
}

void recordVideo(DrawingWindow& window)
{
    Model model;
    frames = 0;

    // Task: Sphere Shading
    std::cout << "Task:  Sphere Shading" << std::endl;
    model = Model(Prefab::Sphere);
    model.config.shadingMode = ShadingMode::None;
    auto sphereFrames = 75;
    for (int i = 0; i < sphereFrames; i++) {
        if (i == round(sphereFrames / 3)) model.config.shadingMode = ShadingMode::Gouraud;
        if (i == round(2.0 * sphereFrames / 3)) model.config.shadingMode = ShadingMode::Phong;
        renderAndSaveFrame(window, model);
        model.camera.rotateYPos(0.1);
        model.camera.rotateXPos(0.1);
        model.camera.lookAt(glm::vec3(0, 1.5, 0));
    }

    // Task: Perspective Correction
    std::cout << "Task: Perspective Correction" << std::endl;
    model = Model(Prefab::CornellBoxCorrectTextured);
    auto texturedFrames = 75;
    for (int i = 0; i < texturedFrames; i++) {
        model.camera.rotateXPos(90.0f / (float)texturedFrames);
        model.camera.lookAt(glm::vec3{0,0,0});
        renderAndSaveFrame(window, model);
    }

    model = Model(Prefab::Hackspace);
    auto hackspaceFrames = 75;
    for (int i = 0; i < hackspaceFrames; i++) {
        model.camera.rotateYPos(180.0f / (float)hackspaceFrames);
        model.camera.lookAt(glm::vec3{ -250, 250, 0 });
        renderAndSaveFrame(window, model);
    }

//    // Task: Sphere Shading
//    std::cout << "Task:  Sphere Shading" << std::endl;
//    model = Model(Prefab::Sphere);
//    model.config.shadingMode = ShadingMode::None;
//    auto sphereFrames = 75;
//    for (int i = 0; i < sphereFrames; i++) {
//        if (i == round(sphereFrames / 3)) model.config.shadingMode = ShadingMode::Gouraud;
//        if (i == round(2.0 * sphereFrames / 3)) model.config.shadingMode = ShadingMode::Phong;
//        renderAndSaveFrame(window, model);
//        model.camera.rotateYPos(0.1);
//        model.camera.rotateXPos(0.1);
//        model.camera.lookAt(glm::vec3(0, 1.5, 0));
//    }

    // Task: Soft Shadow
    std::cout << "Task: Soft Shadow" << std::endl;
    model = Model(Prefab::CornellBoxSoftShadow);
    auto softShadowFrames = 75;
    for (int i = 0; i < softShadowFrames; i++) {
        model.camera.rotateYPos(-30.0f / (float)softShadowFrames);
        model.camera.lookAt(glm::vec3{ 0,0,0 });
        renderAndSaveFrame(window, model);
    }

    // Task: Reflective Materials
    std::cout << "Task: Reflective Materials" << std::endl;
    model = Model(Prefab::CornellBoxReflection);
    auto reflectFrames = 75;
    for (int i = 0; i < reflectFrames; i++) {
        model.camera.rotateYPos(30.0f / (float)reflectFrames);
        model.camera.lookAt(glm::vec3{ 0,0,0 });
        renderAndSaveFrame(window, model);
    }

    // Task: Refractive Materials
    std::cout << "Task: Refractive Materials" << std::endl;
    model = Model(Prefab::CornellBoxRefraction);
    auto refractFrames = 75;
    for (int i = 0; i < refractFrames; i++) {
        model.camera.rotateYPos(-45.0f / (float)refractFrames);
        model.camera.lookAt(glm::vec3{ 0,0,0 });
        renderAndSaveFrame(window, model);
    }
}

int main(int argc, char *argv[]) {
    DrawingWindow window = DrawingWindow(WIDTH, HEIGHT, false);
    if (argc == 2 && strcmp(argv[1], "-video") == 0) {
        recordVideo(window);
    } else {
        //auto p = Prefab::Sphere;
        //auto p = Prefab::CornellBox;
        //auto p = Prefab::CornellBoxCorrectTextured;
        //auto p = Prefab::CornellBoxReflection;
        //auto p = Prefab::CornellBoxSoftShadow;
        auto p = Prefab::CornellBoxRefraction;
        //auto p = Prefab::Hackspace;
        if (argc == 3 && strcmp(argv[1], "-model") == 0) {
            p = static_cast<Prefab>(std::stoi(argv[2]));
        }
        auto model = Model(p);
        while (true) {
            model.renderFrame(window, handleEvent);
        }
    }
    return 0;
}
