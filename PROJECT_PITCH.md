# Project Pitch

## Resume Version

Built a staged OpenGL graphics sandbox in C++ to understand the full CPU-to-GPU rendering path, including shader compilation, vertex buffers, texture upload, uniform-driven animation, model transforms, and offscreen framebuffer rendering with a two-pass pipeline.

## Short Interview Version

I built a small OpenGL learning project from scratch to understand how rendering data moves from CPU code into GPU resources and finally into a displayed image. The project covers shader loading and error reporting, quad rendering with VAO/VBO/EBO, texture sampling, animated uniforms, model transforms, and rendering through an offscreen framebuffer before presenting to screen.

## Longer Walkthrough Version

The project started as a minimal OpenGL window and gradually grew into a small effect pipeline. I first built the window and context setup, then added a full-screen quad with vertex and index buffers. After that I moved shader code into external files and added compile/link error reporting so the graphics path was debuggable. I then added texture upload and sampling, followed by animated uniforms like time and resolution to drive shader-based motion and brightness effects. Next, I added a model transform matrix so the quad could scale, rotate, and translate under CPU control. Finally, I introduced an offscreen framebuffer and split rendering into two passes: an effect pass that renders into an intermediate texture and a screen pass that displays that texture.

## What I Can Confidently Explain

- CPU vs GPU responsibilities in a render loop
- What a shader program is and how it is compiled and linked
- The difference between VBO, VAO, and EBO
- How UV interpolation works
- How a texture is uploaded and sampled
- What uniforms are and how they are updated per frame
- Why transform order matters
- Why framebuffer objects are needed for post-processing and multi-pass rendering

## Suggested Talking Points

### Why did you build it?

I wanted to understand graphics from the data-flow level instead of treating rendering APIs as black boxes.

### What was the most important thing you learned?

That rendering is mostly resource binding plus data movement: CPU code prepares buffers, textures, uniforms, and framebuffer targets, and the GPU executes predictable shader stages on top of that state.

### What part best shows system understanding?

The offscreen framebuffer pass. That was the clearest demonstration that rendering output can become the next pass's input, which is the basis of many real effect pipelines.

## Honest Scope Statement

This is an educational project, not a full production renderer. Its value is that every major concept is small enough to explain line by line, which makes it useful for interviews and for building correct intuition before working inside a larger engine or graphics stack.
