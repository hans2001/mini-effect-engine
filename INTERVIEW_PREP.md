# Graphics Intern Interview Prep

This note turns the current project into interview-ready talking points.

## What This Project Demonstrates

The project is a staged OpenGL learning build that now covers:

- Window and graphics context creation
- Shader compilation and program linking
- Vertex buffers, vertex arrays, and indexed drawing
- UV interpolation and texture sampling
- Uniform-driven animation
- Model transforms
- Offscreen rendering with a framebuffer object
- A working two-pass render path

That is enough to explain the core CPU-to-GPU rendering path clearly in an interview.

## Core Mental Model

Use this as the shortest correct explanation:

1. CPU prepares data and rendering commands.
2. GPU executes shader stages and writes pixels.
3. Vertex data is uploaded to GPU buffers.
4. A shader program defines how vertices and fragments are processed.
5. A texture provides sampled image data.
6. A framebuffer decides where rendered output is written.

Short version:

```text
CPU data + commands
-> GPU pipeline
-> framebuffer output
-> screen or intermediate texture
```

## High-Value Interview Topics

### 1. CPU vs GPU responsibilities

CPU side:

- Loads files
- Builds buffers and textures
- Sets uniforms
- Binds resources
- Issues draw calls

GPU side:

- Runs the vertex shader
- Rasterizes triangles into fragments
- Runs the fragment shader
- Writes output into a framebuffer

### 2. Shader stages

Vertex shader:

- Runs once per vertex
- Computes transformed vertex position
- Passes data forward, such as UVs

Fragment shader:

- Runs once per fragment
- Samples textures
- Applies color math and effect logic
- Produces final pixel color

### 3. Uniforms

Uniforms are CPU-controlled shader parameters.

Examples in this project:

- `uTexture`
- `uTime`
- `uResolution`
- `uParameters`
- `uModel`

Important distinction:

- Uniforms are the same for the whole draw call
- Interpolated inputs like `vUv` vary per fragment

### 4. Textures and samplers

Texture:

- The GPU image resource storing pixel data

`sampler2D`:

- The shader-side handle used to sample a bound texture

Important distinction:

- A texture object stores image data
- A sampler uniform points to a texture unit

### 5. Framebuffer objects

Default framebuffer:

- The window's display target

Custom framebuffer:

- An offscreen render target
- Often backed by a color attachment texture

Why it matters:

- Required for render-to-texture
- Required for post-processing
- Required for multi-pass pipelines

### 6. Multi-pass rendering

One pass:

- Draw directly to screen

Multi-pass:

- Render once into an intermediate texture
- Use that texture as input to a later pass

This project already demonstrates the minimum form:

```text
Pass 1: render effect into offscreen texture
Pass 2: sample offscreen texture and present to screen
```

### 7. Model transforms

This project uses a model matrix to:

- Scale the quad
- Rotate the quad
- Translate the quad

Key concept:

- Transform order matters

Useful interview line:

> The CPU builds a model matrix, uploads it as a uniform, and the vertex shader applies it to every vertex.

## Questions You Should Be Able To Answer

### What is a VAO?

A VAO stores how vertex attributes are read from GPU buffers.

### What is a VBO?

A VBO stores vertex data on the GPU.

### What is an EBO?

An EBO stores indices so vertices can be reused across triangles.

### Why use a full-screen quad?

Because many image effects are computed per pixel in a fragment shader, and a full-screen quad is the simplest geometry that covers the output target.

### Why use a framebuffer object?

Because many effects need to render into a texture first and then process that texture in a later pass.

### What does `glUniform...` do?

It sends CPU-side values into uniform variables in the currently bound shader program.

### Why do transforms happen in the vertex shader?

Because transforms modify vertex positions before rasterization.

### Why is `vec4(aPosition, 0.0, 1.0)` used?

Because the vertex position must be expanded into homogeneous coordinates so a 4x4 matrix can apply scale, rotation, and translation.

### What is the difference between a texture and a sampler?

A texture stores image data. A sampler is the shader-side mechanism used to sample a texture bound to a texture unit.

## Good Short Answers

### Explain how data gets from CPU memory to the screen

1. CPU loads image or vertex data.
2. CPU uploads that data into GPU buffers or textures.
3. CPU binds a shader program and resources.
4. CPU issues a draw call.
5. GPU transforms vertices, rasterizes fragments, samples textures, and writes output into a framebuffer.
6. The final framebuffer result is displayed.

### Explain what this project taught you

It taught me how a minimal graphics pipeline is assembled end to end: geometry submission, shader compilation, texture upload, uniform updates, model transforms, and offscreen rendering through a framebuffer object.

## Gaps To Say Honestly If Asked

You can say this directly:

> I am not claiming production OpenGL engine experience. I built a small educational pipeline myself so I could understand the CPU-to-GPU data flow, shader resource binding, render-to-texture, and effect passes from first principles.

That is a strong and honest answer.
