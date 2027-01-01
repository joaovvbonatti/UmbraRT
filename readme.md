<div align="center">
  <img src="assets/umbrart-icon.png" alt="UmbraRT icon" width="120">
  <h1>UmbraRT</h1>
</div>

UmbraRT is a C++20/OpenGL path tracer that traces rays directly on the GPU with compute shaders, progressively accumulating samples across frames to produce physically-inspired lighting.

![Dragon in Sponza](screenshots/dragon-sponza.png)
![Material showcase](screenshots/materials.png)
![Primitive showcase](screenshots/primitives.png)
![BVH debug overlay](screenshots/bvh-debug.png)

## Features

- **GPU compute-shader path tracing** (`#version 430` compute shaders) — one sample per pixel per frame, progressively accumulated into HDR buffers, with Sobol-sequence sampling, firefly (sample luminance) clamping, and a configurable max ray depth.
- **BVH acceleration** over bounded primitives and model triangles (toggleable), with an optional on-screen debug overlay that draws the BVH bounds filtered by tree depth.
- **20 built-in primitives**: sphere, box, rounded box, cylinder, cone, cone frustum, capsule, torus, ellipsoid, paraboloid, elliptic paraboloid, hyperbolic paraboloid, hyperboloid (one sheet), hyperboloid (two sheets), prism, truncated prism, pyramid, plane, disk, and rectangle — all addable/editable/removable from the scene editor.
- **Materials**: diffuse, metal (Cook–Torrance GGX with Fresnel), dielectric (refraction with IOR), and glossy (layered diffuse + GGX), each with albedo, roughness, emission, and IOR controls. Emissive surfaces act as area-light emitters sampled with multiple importance sampling. Planes optionally support a two-material checker pattern.
- **OBJ model loading** via `tinyobjloader`, including `.mtl` diffuse colors; models can be transformed (position/rotation/scale) or have their mesh materials overridden with a single material.
- **Built-in scenes**: Material Showcase, Primitive Showcase, Metal Spheres, Cornell Box, Dragon, Sponza, Sponza + Dragon, Random (seeded), Floating Grid (seeded), and Empty (the startup scene).
- **Camera** with WASD + mouse look, Space/Shift for up/down, and a thin-lens depth-of-field model (aperture radius + focus distance) alongside FoV.
- **Sky and fog**: gradient sky (color, horizon color, intensity) and optional non-volumetric distance fog.
- **Post-processing pipeline**: HDR radiance → bilateral denoiser (uses a primary-hit G-buffer of position/normal/albedo plus per-pixel variance) → multi-resolution bloom → chromatic aberration → Reinhard tonemapping + sRGB. Debug view modes: Final, Radiance, Depth, and Normal.
- **PNG export** of the current view (at the current render scale) via the Export panel.
- **Realtime debug UI** built with Dear ImGui: scene selector, scene editor, camera, renderer (FPS, render scale, ray depth, firefly clamp, BVH toggle/display), post-processing, and export panels. ImGui docking is enabled.

## Technologies used

| Component                                                       | Purpose                                  |
| --------------------------------------------------------------- | ---------------------------------------- |
| C++20                                                           | Main language                            |
| CMake ≥ 4.2                                                     | Build system                             |
| OpenGL 4.6 Core                                                 | Graphics API (compute shaders are GLSL 430) |
| [GLFW](https://www.glfw.org/)                                   | Window and OpenGL context creation       |
| [GLAD](https://glad.dav1d.de/)                                  | OpenGL function loading                  |
| [GLM](https://github.com/g-truc/glm)                            | Vector/matrix math                       |
| [Dear ImGui](https://github.com/ocornut/imgui)                  | Debug UI                                 |
| [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader) | `.obj` model importing                   |
| [stb](https://github.com/nothings/stb)                          | Window icon loading (`stb_image`) and PNG export (`stb_image_write`) |

All third-party dependencies are vendored under `external/` — no downloads are needed at build time.

## Building

### Prerequisites

- A compiler with **C++20** support
- **CMake 4.2** or newer
- Graphics drivers with **OpenGL 4.6** support (compute shaders require at least OpenGL 4.3 / GLSL 430)

### Steps

```bash
git clone https://github.com/joaovvbonatti/UmbraRT.git
cd UmbraRT

# Configure and generate build files
cmake -B build -S .

# Build
cmake --build build

# Run
./build/UmbraRT
```

> During the build, CMake automatically copies the `shaders/` and `assets/` folders next to the executable, so there's no need to move them manually.

On Linux you can also install the executable, desktop entry, and icon with `cmake --install build`.

### Loading 3D models

Open **Scene Editor → Models**, enter an OBJ path, and click **Load OBJ**. OBJ files are triangulated on import; referenced MTL files are resolved relative to the OBJ and their diffuse colors and basic material hints are applied. Model position, rotation, and scale can be edited there. Enable **Override mesh materials** to assign one of the renderer's materials to every mesh in the model.

> **Disclaimer:** Model files are not included with UmbraRT. To use a 3D model, you must export or otherwise provide your own OBJ file and load it through the Scene Editor. Make sure you have the rights to use any model you provide.

## Controls

- **WASD** + mouse: move/look around (mouse is captured by default)
- **Space** / **Shift**: move up / down
- **TAB**: toggle between camera controls and the GUI cursor
- **ESC**: quit

## Project layout

```
src/
  app/        entry point and main loop
  platform/   window and input
  renderer/   path-tracing compute pass, denoiser, bloom, post-processing, GPU scene upload
  scene/      camera, scene + built-in scenes, primitives, materials, models, BVH
  ui/         Dear ImGui panels (scene selector/editor, post-processing, export, ...)
shaders/      compute shaders (tracing in shaders/trace/, post-processing passes)
assets/       application icon
external/     vendored GLFW, GLAD, GLM, Dear ImGui, tinyobjloader, stb
packaging/    Linux .desktop entry
```

## Roadmap

- Texture/image-map support for materials
- Scene save/load to disk
- Additional model formats (e.g. glTF)
- Volumetric fog / participating media
