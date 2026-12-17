# Aether · Scene Studio

A real-time Windows scene and shader editor built with C++17 and OpenGL. The default scene is a procedural kinetic sculpture with a layered metal pedestal and three gimbal rings. Everything in the viewport is rendered in real time.

![Aether rendering Orbital Study](docs/editor.png)

## Quick start

From the repository root in PowerShell, with a 64-bit MinGW-w64 compiler on PATH, run

```powershell
./build.ps1 -Compiler g++.exe -Check
./Aether.exe
```


Keep the shaders and assets folders next to the executable. Requires 64-bit Windows 10/11 and OpenGL 3.3 or newer. No installer, server or administrator access is required.

Try **Play**, pick a different material swatch, then move the light with **Azimuth**. Click **Effects** to change the bloom, exposure, vignette and particle field. Toggle the pedestal, floor and reactor there. Click the circle beside a model to hide it. Click **Reset demo** to discard edits and return to the original scene. Save first to keep your changes.

| Control | Action |
| --- | --- |
| Left drag in viewport / Wheel | Orbit / zoom |
| F / W | Reset camera / toggle wireframe |
| Space / Tab / Escape | Rotate model / toggle focus view / return to editor |
| Ctrl+I | Import .obj, .glb or .gltf |
| Ctrl+S / Ctrl+O | Save / open an .aether scene |
| F12 | Write the viewport without UI to captures/ |

## Edit multiple objects

Choose **Open Twins demo** to see two instances of the original Beacon asset. Select either row and change position, scale, tilt, rotation, roughness or material. Duplicate shares the geometry and texture while keeping transform and material values independent. Save before opening another scene or resetting the demo.

![Two independently tinted instances of a GLB](docs/models.png)

## Bring in a Blender model

Export static meshes as glTF 2.0 Binary (.glb) with normals, UVs and PNG or JPEG base colors. Drop a file on the editor or use **Import 3D**. The first imported model hides the demo rig. Subsequent imports join the scene. The importer bakes node transforms, recenters each asset and normalizes its size. Up to six user objects fit the scene list. An imported file is treated as one object, even if it contains several meshes.

- **assets/Beacon.glb** embeds its texture. **assets/Beacon.gltf** uses the adjacent .bin and .png files. Generate both with tools/beacon.py using Python and Pillow.
- **Add sphere** creates a UV sphere. Select **Load texture** in the Inspector to map a PNG or JPEG onto a sphere or model. Clear the override to restore its original image. OBJ uses UVs if supplied. OBJ MTL files are ignored.
- Only static triangles and the first UV set are supported. The first primitive supplies the editable metallic and roughness values. No skeletal animation, morphs, Draco, alpha blending or normal maps. Use trusted local assets.
- Scenes store model and texture paths, so keep referenced files in place. The file dialogs use Windows ANSI paths. Short ASCII names work best. Earlier AETHER1 files can be opened and migrated by saving again.

## Write a shader

Click **Shader editor**, choose **Duotone**, then **Compile & apply**. The function receives display RGB, UV coordinates and time in seconds. Compilation errors appear below the editor and leave the last valid program active. Select **Default** and compile to restore normal colors. Escape closes the panel.

**Save GLSL** writes the current text to studio.glsl beside Aether.exe, replacing that file. **Load GLSL** fills the editor without automatically running the code. Only compile trusted GLSL. Shader text is kept separate from scene files.

## Build from source

Use a Windows x64 MinGW-compatible compiler. The first build runs a dependency script that checks SHA-256 hashes before using downloaded files. The tested compiler is [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) UCRT x86_64. Close the running editor before linking.

```powershell
.\build.ps1 -Compiler 'C:\path\to\llvm-mingw\bin\clang++.exe' -Check
```

With a MinGW-w64 GCC toolchain on PATH use `./build.ps1 -Compiler g++.exe`. To refresh the local dependency cache, run `./dependencies.ps1`. See [Third-party components](THIRD_PARTY.md).

## Verification

Run the following on a machine with a working OpenGL driver.

```powershell
$p = Start-Process .\Aether.exe -ArgumentList '--check' -WindowStyle Hidden -Wait -PassThru
$p.ExitCode
```

The check launches a hidden OpenGL context. Exit code 0 indicates success. It writes docs/editor.png and temporary images in build/, checks OBJ, glTF and GLB loading, image overrides, duplication, scene round-trips, wireframe, visibility, shader failure recovery and rendering. Inspect error.log if startup fails. The optional workflow template in ci/ compiles and packages the app. Graphics checks run locally on a machine with OpenGL support.

## Inside the renderer

- **src/geometry.hpp** generates meshes and validates OBJ indices. Each vertex has a position and normal. Smooth shading uses supplied normals when available.
- **src/render.hpp** builds one draw list per frame. A directional light renders a 2048² depth map. A mirrored camera renders a 1024² texture for the horizontal floor. The main view reuses both textures.
- **shaders/mesh.frag** combines a GGX specular distribution, Schlick Fresnel, procedural environment lighting and a warm local light. A 3×3 depth comparison softens shadow edges. The floor samples a blurred mip level of the reflection.
- **src/main.cpp** handles the immediate-mode UI, mouse and keyboard input, PNG output and scene serialization.

- **src/assets.hpp** walks the active glTF scene, bakes transforms and loads embedded or external textures. Shared mesh buffers survive until the last instance releases them.
- **src/effects.hpp** draws procedural GPU point sprites, resolves the multisampled scene, extracts bright pixels and blends blurred mip levels into a final image. The user-supplied shader runs at the end of this pass.
- **src/studio.hpp** manages scene instances, effect sliders and GLSL editing.

### Tradeoffs

Bloom is a screen-space approximation on display colors. The planar reflection captures geometry above the floor. Metal highlights on curved surfaces approximate a studio environment. The triangle counter counts scene geometry once, excluding repeated passes. The FPS readout includes event waiting. Idle redraws are intentionally limited to reduce GPU use. It is not a GPU benchmark.

## Development notes

This is an AI-assisted portfolio project. OpenAI Codex generated substantial portions of the implementation, tests and documentation. The renderer uses GLFW, GLM and Dear ImGui. The rendering passes and scene editor are implemented in this repository.
