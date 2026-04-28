# Mini Effect Engine Roadmap

This roadmap is intentionally staged. The goal is not to rush toward a full engine, but to build enough graphics intuition that every new line of code has a reason.

## Progress Snapshot

Completed:
- Day 1: Infrastructure and OpenGL Window
- Day 2: Full-Screen Quad
- Day 3: Shader Files and Compile Errors
- Day 4: Texture Loading
- Day 5: Uniforms and Animated Parameters
- Day 6: Transform System with a teaching-focused local math helper
- Day 7: Framebuffer Object and a working two-pass render path
- Day 8: Multi-Pass Pipeline with ping-pong framebuffers
- Day 9: Basic Effects
- Day 10: Blur and Performance

Next:
- Review, polish, or replace the teaching helpers with production-ready dependencies if needed

## Day 1: Infrastructure and OpenGL Window

Build:
- CMake project
- GLFW window
- GLAD OpenGL loader
- Basic render loop
- Resize callback

Understand first:
- What a graphics context is
- Why OpenGL functions need to be loaded at runtime
- The difference between CPU code and GPU driver calls
- What a render loop does every frame

Read:
- LearnOpenGL: "Creating a window"
- GLFW docs: Window guide
- GLAD README: why loaders exist

Checkpoint:
- The app opens a window.
- `glGetString(GL_VERSION)` prints an OpenGL version.
- You can explain every line in `src/main.cpp`.

## Day 2: Full-Screen Quad

Build:
- Vertex array object
- Vertex buffer object
- Two-triangle full-screen quad
- Minimal vertex shader and fragment shader

Understand first:
- Vertex data layout
- Clip space coordinates
- VAO vs VBO
- Why a full-screen quad is enough for image effects

Read:
- LearnOpenGL: "Hello Triangle"
- LearnOpenGL: "Shaders"
- OpenGL Wiki: Vertex Specification

Checkpoint:
- The screen is drawn by a shader, not just `glClearColor`.
- You can draw UV coordinates as colors.

## Day 3: Shader Files and Compile Errors

Build:
- `Shader` class
- Load shader source from disk
- Compile vertex/fragment shaders
- Link shader program
- Print compile/link errors clearly

Understand first:
- GLSL program stages
- Shader compilation vs program linking
- Uniforms vs vertex attributes

Read:
- LearnOpenGL: "Shaders"
- Khronos OpenGL Wiki: Shader Compilation

Checkpoint:
- Breaking GLSL on purpose gives a useful error.
- Changing a fragment shader changes the output.

## Day 4: Texture Loading

Build:
- Add `stb_image`
- `Texture` class
- Load an image from `assets/`
- Upload pixels to GPU texture memory
- Sample texture in fragment shader

Understand first:
- CPU image memory vs GPU texture memory
- Texture coordinates
- Texture formats: RGB, RGBA
- Filtering and wrapping

Read:
- LearnOpenGL: "Textures"
- stb_image header usage notes
- OpenGL Wiki: Texture

Checkpoint:
- An image appears in the window.
- You can explain how bytes become a GPU texture.
- Current implementation note:
  A minimal PPM decoder is used right now so the CPU-to-GPU texture upload path stays readable even without `stb_image` available in the environment.

## Day 5: Uniforms and Animated Parameters

Build:
- `uTime`
- `uResolution`
- `uParameters`
- Animated color or brightness effect

Understand first:
- Uniform lifetime
- Per-frame state updates
- Why shaders are stateless across fragments

Read:
- LearnOpenGL: Uniform section in "Shaders"
- The Book of Shaders: Uniforms

Checkpoint:
- The effect changes over time.
- You can explain what data changes per frame.

## Day 6: Transform System with GLM

Build:
- Add GLM
- Model transform matrix
- Translate, rotate, scale
- Fake moving anchor using sine wave or mouse

Understand first:
- Coordinate spaces
- Matrix multiplication order
- Model transform vs screen-space image processing

Read:
- LearnOpenGL: "Transformations"
- LearnOpenGL: "Coordinate Systems"
- GLM manual basics

Checkpoint:
- A quad or overlay moves with a fake tracked anchor.
- You can explain why transform order matters.
- Current implementation note:
  The environment could not fetch `GLM`, so a local `MiniMath` helper currently provides the minimal matrix operations needed for teaching the same transform concepts.

## Day 7: Framebuffer Object

Build:
- `Framebuffer` class
- Color texture attachment
- Render scene into texture
- Render that texture back to screen

Understand first:
- Default framebuffer vs custom FBO
- Render target
- Texture attachment
- Why post-processing needs render-to-texture

Read:
- LearnOpenGL: "Framebuffers"
- OpenGL Wiki: Framebuffer Object

Checkpoint:
- Pass 1 renders into an offscreen texture.
- Pass 2 displays the result.
- You can trace the texture ID from producer to consumer.
- Current status:
  Complete. The project now renders the animated effect pass into an offscreen color texture and then displays that texture in a second pass.

## Day 8: Multi-Pass Pipeline

Build:
- Pass abstraction
- Ping-pong framebuffers
- Pass 1 input image to texture A
- Pass 2 texture A to screen
- Toggle number of passes

Understand first:
- Data flow between passes
- Why reading from and writing to the same texture is wrong
- Ping-pong rendering

Read:
- LearnOpenGL: Post-processing section in "In Practice / Breakout"
- GPU Gems or articles on ping-pong rendering

Checkpoint:
- You can stack two effects.
- Turning off a pass changes both output and performance.
- Immediate implementation goal:
  Refine the current hard-coded two-pass path into a clearer pass abstraction and introduce ping-pong framebuffers so one pass output can safely feed the next pass.
- Current status:
  Complete. The render loop now has a scene pass, a configurable post-process pipeline, and a final screen pass. Post-process passes alternate between two framebuffer textures so no pass reads from and writes to the same texture.

## Day 9: Basic Effects

Build:
- Grayscale
- Brightness
- Color shift
- Parameterized effect strength

Understand first:
- RGB color math
- Luminance weighting
- Clamping
- Shader branch costs at a high level

Read:
- The Book of Shaders: Color
- Any short reference on Rec. 709 luminance coefficients

Checkpoint:
- Each effect is isolated in its own fragment shader.
- You can explain the color math without looking.
- Current status:
  Complete. Grayscale, brightness, and color-shift each live in their own fragment shader and can be enabled by increasing the active pass count.

## Day 10: Blur and Performance

Build:
- 3x3 or 5x5 convolution blur
- FPS counter
- Pass-count toggle
- Kernel size experiment

Understand first:
- Texture sampling cost
- Why blur usually needs multiple neighboring samples
- Why pass count changes cost even when geometry stays the same

Read:
- LearnOpenGL: Framebuffers and post-processing examples
- Any short reference on box blur vs Gaussian blur

Checkpoint:
- Blur can be turned on as the last post-process stage.
- The window title reports FPS.
- You can explain why more passes and larger kernels cost more work.
- Current status:
  Complete. The project now includes a blur pass with `3x3` and `5x5` kernel experiments, a pass-count toggle, and an FPS display in the window title.
- Kernel convolution
- Why blur gets expensive quickly
- GPU fill rate intuition

Read:
- LearnOpenGL: Kernel effects in post-processing
- OpenGL Insights or GPU Gems blur articles, only after the simple version works

Checkpoint:
- Blur works.
- FPS changes when blur or pass count changes.
- You can explain why extra texture samples cost time.

## Daily Working Rule

Before adding code each day:
1. Write the concept in plain English.
2. Point to the exact file that should change.
3. Implement the smallest visible result.
4. Build and run.
5. Write down what data moved from CPU to GPU or from one GPU resource to another.
