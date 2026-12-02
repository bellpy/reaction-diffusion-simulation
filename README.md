# Reaction–diffusion simulator (C++ / OpenGL)
A GPU Gray–Scott reaction–diffusion simulator. The whole simulation runs in
GLSL fragment shaders: state (U in `r`, V in `g`) lives in two 32-bit float
textures that are ping-ponged each step, so there is no CPU readback.

## Preview
<p align="center">
  <img src="https://github.com/user-attachments/assets/a2b65653-a604-4525-95a3-d53a0eefd3a7" width="24%" />
  <img src="https://github.com/user-attachments/assets/1edd8bbe-a5f2-46f9-a1c3-48955509ad18" width="24%" />
  <img src="https://github.com/user-attachments/assets/09a50581-4d81-49a8-b3c3-d6adc3c63576" width="24%" />
  <img src="https://github.com/user-attachments/assets/f5ec5313-3473-4679-b457-31da767877a4" width="24%" />
</p>

## Build and how to run

Requires a C++17 compiler, CMake ≥ 3.16, OpenGL 3.3, GLFW 3.3+ and GLEW.

    sudo apt install build-essential cmake libglfw3-dev libglew-dev # debian
    cmake -S . -B build
    cmake --build build
    ./build/rd # change grid size: ./build/rd 1024

## How to control

| Input | Action |
|---|---|
| Left mouse (drag) | Add chemical V |
| Scroll | Brush size |
| Space | Pause / resume (you can still paint while paused) |
| R | Reset |
| 1–5 | Presets: mitosis, coral, worms, maze, waves |
| Up / Down | Simulation steps per frame |
| Esc | Quit |

## Layout

- `src/shaders.hpp`: GLSL: fullscreen triangle, Gray–Scott step, colour ramp
- `src/Simulation.*`: GL resources, ping-pong framebuffers, stepping and drawing
- `src/main.cpp`: window, input, main loop
