# Mini Effect Engine

Day 1 infrastructure for learning real-time graphics and AR effect pipelines.

The project currently does one thing: opens an OpenGL 3.3 window through GLFW and loads OpenGL functions through GLAD. Everything else will be added step by step so each line stays understandable.

## Build

On Ubuntu/WSL, install native build prerequisites first:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git python3 libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

```bash
cmake -S . -B build
cmake --build build
```

Run from the repository root so the app can find `shaders/` and `assets/`:

```bash
./build/mini_effect_engine
```

Press `Esc` to quit.

## Current Scope

- CMake project
- GLFW dependency
- GLAD dependency
- OpenGL context creation
- Render loop
- Window resize callback
- Clean source/include/shader/asset folders for future work

## Roadmap

1. Day 1: project infrastructure and OpenGL window
2. Day 2: full-screen quad
3. Day 3: shader loading and compile errors
4. Day 4: texture loading with `stb_image`
5. Day 5: uniforms for time, resolution, and parameters
6. Day 6: GLM transforms
7. Day 7: framebuffer object and render-to-texture
8. Day 8: first two-pass effect pipeline
9. Day 9: grayscale, brightness, color shift
10. Day 10: blur kernel and performance measurements

## Principle

Do not add an engine feature until we can explain why it exists and trace how data moves through it.
