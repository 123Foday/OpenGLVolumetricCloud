# Volumetric Clouds with SSAO

This project demonstrates a high-quality OpenGL 3.3 rendering engine featuring **Volumetric Clouds** and **Screen Space Ambient Occlusion (SSAO)**. It implements a Deferred-style rendering pipeline to combine solid geometry (with realistic ambient occlusion) and dynamic atmospheric effects.

## Features

### 1. Rendering Pipeline (New)
The project utilizes a **Multipass Rendering Pipeline**:
1.  **Geometry Pass (G-Buffer)**: Renders scene geometry (Position, Normal, Albedo) to offscreen float textures.
2.  **SSAO Pass**: Computes ambient occlusion using a hemisphere kernel sampled against the G-Buffer depth/normals.
3.  **SSAO Blur Pass**: Smooths the noisy SSAO result for a high-quality soft shadow look.
4.  **Cloud Pass**: Renders raymarched volumetric clouds to a separate framebuffer.
5.  **Composite Pass**: Combines the SSAO-lit geometry and the cloud layer into the final image.

### 2. Volumetric Clouds
*   **Raymarching**: High-performance raymarching through a procedural 3D noise volume.
*   **Dual-Phase Scattering**: Implements Henyey-Greenstein scattering for realistic "silver lining" effects.
*   **Dynamic Animation**: Clouds drift and evolve over time using time-varying noise offsets.
*   **Beer's Law & Powder Effect**: Physically plausible light absorption and edge brightening.

### 3. Screen Space Ambient Occlusion (SSAO)
*   **Real-time Occlusion**: Calculates shading in corners and crevasses where light is occluded.
*   **Kernel-based Sampling**: Uses 64 weighted samples distributed in a tangible hemisphere, rotated by a chaotic 4x4 noise texture.
*   **Depth-Aware**: Checks scene depth to prevent "halo" artifacts around objects.

### 4. Scene Geometry
*   Procedural simple scene (Floor + Cubes) created to demonstrate surface interaction and SSAO shadowing.
*   Dynamic Camera System (WASD + Mouse).

## Controls
- **WASD**: Move Camera.
- **Mouse**: Look Around.
- **TAB**: Toggle Cursor (to regain control of window).
- **ESC**: Exit Application.

## Technical Details

### Shaders
*   `gbuffer.vert/frag`: Outputs View-Space Position and Normals.
*   `ssao.frag`: Computes occlusion factor.
*   `ssao_blur.frag`: 4x4 box blur reducing noise.
*   `volumetric_cloud.frag`: The core raymarching engine.
*   `composite.frag`: Performs lighting (Diffuse + Ambient*SSAO) and mixes with Clouds.

### Architecture
The `main.cpp` manages the FBO (Framebuffer Object) chain and issues render commands for each pass. All resource management (Shaders, Meshes) is handled via RAII helper classes.

## Building Improvements
*   Supports Visual Studio 2022.
*   Requires standard OpenGL libraries (GLEW, GLFW, GLM).
*   No external assets required (Procedural Geometry & Noise).

## How to Run
1.  Open the Solution (`.sln`) in Visual Studio.
2.  Ensure NuGet packages or External Libs are linked (GLEW/GLFW).
3.  Build and Run in **Release** or **Debug** mode.
4.  Use WASD to fly through the scene!
