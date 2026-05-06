# Mini Effect Engine

An intentionally staged OpenGL learning project for building a small real-time rendering runtime one concept at a time.

This repository is not trying to be a full game engine. Its current purpose is to make the CPU-to-GPU data flow, render-pass structure, and per-frame runtime responsibilities easy to see and explain.

## What This Project Is

The current codebase is a teaching-oriented mini renderer with:

- a GLFW window and frame loop
- explicit GPU resource ownership
- a scene pass rendered into an offscreen framebuffer
- ping-pong post-process passes
- a final screen pass back to the default framebuffer
- depth-test and alpha-blending demos
- small runtime-style data structures such as `FrameContext` and `SceneLayer`

In short, the project now behaves like a very small rendering runtime:

```text
main loop
-> build per-frame inputs
-> render scene into an offscreen framebuffer
-> run post-process passes on textures
-> present the final texture to the window
```

## Current Learning Goals

This repository currently teaches:

- how vertex data, textures, uniforms, and draw calls move from CPU setup to GPU execution
- how a frame can be split into `scene pass -> post-process pass -> screen pass`
- how `Framebuffer`, `Texture`, and `Shader` fit together in a render-to-texture workflow
- how `depth test` and `blending` solve different problems
- how to separate `data`, `resources`, `state`, and `orchestration`

## What The App Draws Right Now

The current scene is intentionally simple:

- two opaque overlapping quads to demonstrate depth-based visibility
- one semi-transparent green quad to demonstrate alpha blending
- a texture-driven animated scene shader
- optional post-process passes for grayscale, brightness, color shift, and blur

The geometry is still a shared quad on purpose. The point is not scene complexity, but understanding what each pass is doing and how textures move between framebuffers.

## Render Pipeline Overview

### 1. Scene Pass

The scene pass renders layered quad data into an offscreen framebuffer.

Inputs:

- `SceneLayer` data prepared on the CPU
- source texture
- scene shader
- shared quad geometry
- per-frame values such as time and framebuffer size

Outputs:

- `sceneFramebuffer_` color texture
- `sceneFramebuffer_` depth attachment

This is the pass where:

- depth testing matters
- overlapping scene layers are resolved
- alpha blending is demonstrated on the transparent layer

### 2. Post-Process Passes

The post-process pipeline treats the previous pass output as a texture and applies screen-space effects.

Current passes:

- grayscale
- brightness
- color shift
- blur

These passes alternate between two offscreen framebuffers so one texture can be read while another framebuffer is written.

This is the main idea behind the ping-pong setup:

```text
previous output texture
-> sample in fragment shader
-> write new full-screen result
-> use that result as the next pass input
```

### 3. Screen Pass

The final pass draws the last produced texture to the default window framebuffer.

After that, GLFW swaps the back buffer to the screen.

## Runtime Model

The project is now intentionally organized around a few runtime roles:

- `main.cpp`
  - owns application startup and the main loop
  - prepares a fresh `FrameContext` every frame
- `FrameContext`
  - per-frame CPU input such as time and framebuffer size
- `SceneLayer`
  - minimal scene-side data describing what to draw
- `RenderPipeline`
  - high-level render orchestration for the frame
- `Shader`, `Texture`, `Framebuffer`, `VAO/VBO/EBO`
  - long-lived GPU resources reused across frames

This lets the code demonstrate a small but useful distinction:

- `data`: `FrameContext`, `SceneLayer`
- `resources`: `Shader`, `Texture`, `Framebuffer`, `VAO/VBO/EBO`
- `state/config`: `depthTestEnabled_`, `GL_DEPTH_TEST`, `GL_BLEND`, current framebuffer bindings
- `orchestration`: `main.cpp` frame loop and `RenderPipeline`

## Key Concepts Demonstrated

### Depth Test

The opaque overlapping quads show that:

- with depth testing enabled, visibility is based on depth comparison
- with depth testing disabled, visibility falls back to draw order

### Alpha Blending

The transparent green quad shows that:

- blending is about color compositing
- transparency is not the same thing as depth-based visibility
- transparent layers depend on the color already in the framebuffer

### Pass-Oriented Rendering

The project explicitly separates:

- scene generation
- image-space post-processing
- final presentation

This is more useful for learning real-time rendering than leaving everything in one flat draw loop.

## Controls

- `Esc`: quit
- `T`: toggle depth testing on and off
- `Q / E`: decrease / increase distortion strength
- `A / D`: decrease / increase pulse strength
- `0 / 1 / 2 / 3 / 4`: choose how many post-process passes are active
- `Z / X`: decrease / increase grayscale strength
- `C / V`: decrease / increase brightness strength
- `B / N`: decrease / increase color-shift strength
- `J / K`: switch blur kernel between `3x3` and `5x5`

For the clearest depth/blending demo:

1. run the app
2. press `0` to disable post-process passes
3. inspect the three overlapping quads
4. press `T` to compare depth on vs depth off

## Build

On Ubuntu/WSL, install native build prerequisites first:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git python3 libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build
```

Run from the repository root so the app can find `shaders/` and `assets/`:

```bash
./build/mini_effect_engine
```

## Suggested Reading Order

If you want to understand the project from top to bottom, read it in this order:

1. [src/main.cpp](src/main.cpp)
   App startup, GLFW setup, and the high-level frame loop.
2. [include/RenderPipeline.h](include/RenderPipeline.h)
   The public runtime model and the main rendering responsibilities.
3. [src/RenderPipeline.cpp](src/RenderPipeline.cpp)
   Frame orchestration, scene pass, post-process passes, and screen pass.
4. [include/Framebuffer.h](include/Framebuffer.h) and [src/Framebuffer.cpp](src/Framebuffer.cpp)
   Offscreen render targets and optional depth attachment ownership.
5. [include/Shader.h](include/Shader.h) and [src/Shader.cpp](src/Shader.cpp)
   GLSL file loading, compile diagnostics, and linked program ownership.
6. [include/Texture.h](include/Texture.h) and [src/Texture.cpp](src/Texture.cpp)
   CPU image bytes to GPU texture upload.
7. [shaders/](shaders/)
   Scene, post-process, and screen shaders.

## Repo Guide

- [ROADMAP.md](ROADMAP.md)
  Day-by-day implementation plan and staged learning goals.
- [RENDER_PIPELINE_GUIDE.md](RENDER_PIPELINE_GUIDE.md)
  How to explain the final `RenderPipeline` implementation in interviews or project walkthroughs.
- [INTERVIEW_PREP.md](INTERVIEW_PREP.md)
  Short graphics and rendering concepts for internship preparation.
- [PROJECT_PITCH.md](PROJECT_PITCH.md)
  Resume and interview-ready project summary.

## Principle

Do not add an engine feature until we can explain why it exists, what runtime role it plays, and how data moves through it.
