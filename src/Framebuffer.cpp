#include "Framebuffer.h"

#include <iostream>
#include <utility>

/**
 * @brief Allocate the GPU attachments needed for one offscreen render target.
 *
 * CPU-side intent:
 * - create an FBO object that later passes can bind
 * - attach a color texture so the rendered image can be sampled by another pass
 * - optionally attach depth storage when scene geometry needs depth testing
 *
 * GPU-side result:
 * - this framebuffer becomes a destination that can store color, and optionally depth
 */
Framebuffer::Framebuffer(int width, int height, bool attach_depth)
    : width_(width), height_(height) {
    glGenFramebuffers(1, &framebufferId_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebufferId_);

    glGenTextures(1, &colorTextureId_);
    glBindTexture(GL_TEXTURE_2D, colorTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width_, height_, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, nullptr);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           colorTextureId_, 0);

    if (attach_depth) {
        // Scene passes need a depth attachment so fragments can be compared
        // against the depth already written at each screen position.
        glGenRenderbuffers(1, &depthRenderbufferId_);
        glBindRenderbuffer(GL_RENDERBUFFER, depthRenderbufferId_);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width_, height_);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                                  depthRenderbufferId_);
    }

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is incomplete. Status: 0x" << std::hex << status
                  << std::dec << '\n';
        if (depthRenderbufferId_ != 0) {
            glDeleteRenderbuffers(1, &depthRenderbufferId_);
        }
        glDeleteTextures(1, &colorTextureId_);
        glDeleteFramebuffers(1, &framebufferId_);
        depthRenderbufferId_ = 0;
        colorTextureId_ = 0;
        framebufferId_ = 0;
    }

    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

/**
 * @brief Release all GPU objects owned by this framebuffer wrapper.
 */
Framebuffer::~Framebuffer() {
    if (depthRenderbufferId_ != 0) {
        glDeleteRenderbuffers(1, &depthRenderbufferId_);
    }
    if (colorTextureId_ != 0) {
        glDeleteTextures(1, &colorTextureId_);
    }
    if (framebufferId_ != 0) {
        glDeleteFramebuffers(1, &framebufferId_);
    }
}

/**
 * @brief Transfer ownership of GPU attachments without copying OpenGL objects.
 */
Framebuffer::Framebuffer(Framebuffer&& other) noexcept
    : framebufferId_(std::exchange(other.framebufferId_, 0)),
      colorTextureId_(std::exchange(other.colorTextureId_, 0)),
      depthRenderbufferId_(std::exchange(other.depthRenderbufferId_, 0)),
      width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)) {}

/**
 * @brief Replace this framebuffer's attachments by taking ownership from another instance.
 */
Framebuffer& Framebuffer::operator=(Framebuffer&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (depthRenderbufferId_ != 0) {
        glDeleteRenderbuffers(1, &depthRenderbufferId_);
    }
    if (colorTextureId_ != 0) {
        glDeleteTextures(1, &colorTextureId_);
    }
    if (framebufferId_ != 0) {
        glDeleteFramebuffers(1, &framebufferId_);
    }

    framebufferId_ = std::exchange(other.framebufferId_, 0);
    colorTextureId_ = std::exchange(other.colorTextureId_, 0);
    depthRenderbufferId_ = std::exchange(other.depthRenderbufferId_, 0);
    width_ = std::exchange(other.width_, 0);
    height_ = std::exchange(other.height_, 0);
    return *this;
}

/**
 * @brief Check that the framebuffer has at least a valid FBO id and color target.
 */
bool Framebuffer::isValid() const {
    return framebufferId_ != 0 && colorTextureId_ != 0;
}

/**
 * @brief Make this FBO the current render destination for subsequent draw calls.
 */
void Framebuffer::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, framebufferId_);
}

/**
 * @brief Return rendering to the window system's default framebuffer.
 */
void Framebuffer::bindDefault() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

GLuint Framebuffer::colorTextureId() const {
    return colorTextureId_;
}

int Framebuffer::width() const {
    return width_;
}

int Framebuffer::height() const {
    return height_;
}
