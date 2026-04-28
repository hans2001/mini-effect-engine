#pragma once

#include <glad/gl.h>

/**
 * @brief Minimal RAII wrapper for a 2D OpenGL texture loaded from disk.
 *
 * In this teaching project the texture is created from a simple image decoder,
 * then uploaded into GPU texture memory for shader sampling.
 */
class Texture {
public:
    /** Load an image file and upload it into a GPU texture object. */
    explicit Texture(const char* imagePath);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    /** Report whether texture creation and upload succeeded. */
    bool isValid() const;
    /** Bind this texture to a specific texture unit such as `GL_TEXTURE0`. */
    void bind(GLenum textureUnit) const;

private:
    GLuint textureId_ = 0;
};
