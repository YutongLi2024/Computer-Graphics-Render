# Computer Graphics Renderer

## Overview

This project is a custom real-time computer graphics renderer written in **C++17** with **SDL2**, implementing both rasterization and ray tracing techniques from scratch.
It supports loading `.obj` and `.mtl` geometry and material files, interactive camera control, multiple shading techniques, shadow rendering, and reflective materials.

The renderer is designed for experimentation with rendering algorithms and can be run interactively or in batch mode to generate rendered animations.

## Features

### Geometry & Materials

- OBJ geometry file loading.
- MTL material file loading with texture support.

### Rasterization

- Wireframe rendering.
- Triangle rasterization with **perspective-correct texture mapping**.
- **Gouraud** and **Phong shading**.
- Diffuse and specular lighting models.

### Shadows & Reflections

- Hard shadows with ambient lighting.
- Soft shadows for realistic light scattering.
- Reflective materials (mirror surfaces).

### Camera

- Keyboard control of position and orientation.
- `LookAt` functionality for targeting specific points in the scene.

## Running Program

### **Interactive Mode**

Launch the renderer in a controllable window:

```bash
./renderer <model_id>
```
