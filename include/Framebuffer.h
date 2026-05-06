#pragma once

#include <glad/gl.h>

/**
 * @brief Minimal RAII wrapper around an OpenGL framebuffer with one color texture attachment.
 *
 * This class exists to keep Day 7-10 render-to-texture code readable:
 * - `bind()` selects it as the current render target
 * - `colorTextureId()` exposes the produced texture for the next pass
 * - an optional depth renderbuffer can be attached when a pass needs depth testing
 */
class Framebuffer {
public:
    /**
     * @brief Create an offscreen framebuffer and allocate its attachments.
     *
     * @param width         Width of the render target in pixels.
     * @param height        Height of the render target in pixels.
     * @param attach_depth  When true, also allocate a depth renderbuffer so this
     *                      framebuffer can run depth testing during a scene pass.
     */
    Framebuffer(int width, int height, bool attach_depth = false);
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    Framebuffer(Framebuffer&& other) noexcept;
    Framebuffer& operator=(Framebuffer&& other) noexcept;

    /** Report whether both the FBO and its color texture were created successfully. */
    bool isValid() const;
    /** Bind this framebuffer so subsequent draw calls write into its color attachment. */
    void bind() const;
    /** Bind the default window framebuffer again. */
    static void bindDefault();

    /** Texture produced by rendering into this framebuffer. */
    GLuint colorTextureId() const;
    /** Width of the offscreen render target in pixels. */
    int width() const;
    /** Height of the offscreen render target in pixels. */
    int height() const;

private:
    GLuint framebufferId_ = 0;
    GLuint colorTextureId_ = 0;
    // Depth is stored separately from color because only some passes need it.
    GLuint depthRenderbufferId_ = 0;
    int width_ = 0;
    int height_ = 0;
};
