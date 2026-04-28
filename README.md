# Mini Effect Engine

An intentionally staged OpenGL learning project for real-time graphics and effect pipelines.

The project has now progressed through the core foundations:

- OpenGL window and render loop
- Full-screen quad with VBO / VAO / EBO
- Shader files and compile / link error reporting
- Texture loading and sampling
- Uniform-driven animation
- Model transform matrix with scale / rotate / translate
- Offscreen framebuffer rendering and a two-pass render path
- Multi-pass post-processing with ping-pong framebuffers
- Isolated grayscale / brightness / color shift / blur shaders
- On-screen FPS feedback through the window title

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

Current interactive controls:

- `Q / E`: decrease / increase distortion strength
- `A / D`: decrease / increase pulse strength
- `0 / 1 / 2 / 3 / 4`: choose how many post-process passes are active
- `Z / X`: decrease / increase grayscale strength
- `C / V`: decrease / increase brightness strength
- `B / N`: decrease / increase color-shift strength
- `J / K`: switch blur kernel between `3x3` and `5x5`

## Current Scope

- CMake project
- GLFW dependency
- GLAD dependency
- OpenGL context creation and render loop
- Shader loading and compile / link diagnostics
- Texture loading into GPU texture memory
- Full-screen quad rendering
- Uniform-driven animation parameters
- Model transform matrix on the vertex path
- Offscreen framebuffer with a scene pass
- Ping-pong post-processing passes
- Final screen presentation pass
- Modular post-process shaders for Day 9 and Day 10 effects

## Current Architecture

- `Shader`: loads GLSL files, compiles shaders, links programs
- `Texture`: loads an image file and uploads it to a GPU texture
- `Framebuffer`: owns an offscreen color attachment texture for render-to-texture
- `MiniMath`: small teaching-focused matrix helper used until GLM is available

The render loop is currently split into three stages:

1. Scene pass: render the animated textured quad into an offscreen framebuffer
2. Post-process pipeline: run `0..4` passes by alternating between two framebuffer textures
3. Screen pass: sample the last produced texture and present it to the default framebuffer

## Suggested Reading Order

If you want to review the finished codebase later, read it in this order:

1. [src/main.cpp](src/main.cpp): window creation and the minimal frame loop
2. [include/RenderPipeline.h](include/RenderPipeline.h): the high-level rendering API
3. [src/RenderPipeline.cpp](src/RenderPipeline.cpp): scene pass, ping-pong passes, and screen pass
4. [include/Framebuffer.h](include/Framebuffer.h) and [src/Framebuffer.cpp](src/Framebuffer.cpp): offscreen render target ownership
5. [include/Shader.h](include/Shader.h) and [src/Shader.cpp](src/Shader.cpp): shader loading and program management
6. [include/Texture.h](include/Texture.h) and [src/Texture.cpp](src/Texture.cpp): CPU image bytes to GPU texture
7. `shaders/`: each effect is isolated in its own fragment shader

## Roadmap

See [ROADMAP.md](ROADMAP.md) for the day-by-day implementation plan, current progress, remaining milestones, and references to read.

## Interview Docs

- [INTERVIEW_PREP.md](INTERVIEW_PREP.md): graphics intern interview concepts and short answers
- [PROJECT_PITCH.md](PROJECT_PITCH.md): resume and interview-ready project summary
- [RENDER_PIPELINE_GUIDE.md](RENDER_PIPELINE_GUIDE.md): how to read and explain the final `RenderPipeline` implementation

## Principle

Do not add an engine feature until we can explain why it exists and trace how data moves through it.
