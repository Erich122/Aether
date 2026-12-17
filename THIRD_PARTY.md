# Third-party components

Component | Version and upstream | License location
--- | --- | ---
GLFW | [3.4 Win64, MinGW archive](https://github.com/glfw/glfw/releases/tag/3.4) | vendor/GLFW/LICENSE.md
GLAD | [OpenGL 3.3 header from GLFW 3.4](https://github.com/glfw/glfw/blob/3.4/deps/glad/gl.h) | vendor/gl.h
Dear ImGui | [1.91.9b](https://github.com/ocornut/imgui/tree/v1.91.9b) | vendor/imgui/LICENSE.txt
GLM | [0.9.9.8](https://github.com/g-truc/glm/tree/0.9.9.8) | vendor/glm/copying.txt
tinyobjloader | [2.0.0rc13](https://github.com/tinyobjloader/tinyobjloader/tree/v2.0.0rc13) | vendor/tiny_obj_loader.h
stb_image_write | [stb](https://github.com/nothings/stb) | vendor/stb_image_write.h

Loaders added in version 2

- [cgltf 1.15](https://github.com/jkuhlmann/cgltf/tree/v1.15), MIT license inside vendor/cgltf.h.
- [stb_image](https://github.com/nothings/stb), license inside vendor/stb_image.h.

The demo geometry is generated in src/render.hpp. Segoe UI and Consolas load from the Windows installation. No font files are distributed.

