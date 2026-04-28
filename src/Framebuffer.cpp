#include "Framebuffer.h"

#include <iostream>
#include <utility>

Framebuffer::Framebuffer(int width, int height) : width_(width), height_(height) {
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

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is incomplete. Status: 0x" << std::hex << status
                  << std::dec << '\n';
        glDeleteTextures(1, &colorTextureId_);
        glDeleteFramebuffers(1, &framebufferId_);
        colorTextureId_ = 0;
        framebufferId_ = 0;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

Framebuffer::~Framebuffer() {
    if (colorTextureId_ != 0) {
        glDeleteTextures(1, &colorTextureId_);
    }
    if (framebufferId_ != 0) {
        glDeleteFramebuffers(1, &framebufferId_);
    }
}

Framebuffer::Framebuffer(Framebuffer&& other) noexcept
    : framebufferId_(std::exchange(other.framebufferId_, 0)),
      colorTextureId_(std::exchange(other.colorTextureId_, 0)),
      width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)) {}

Framebuffer& Framebuffer::operator=(Framebuffer&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (colorTextureId_ != 0) {
        glDeleteTextures(1, &colorTextureId_);
    }
    if (framebufferId_ != 0) {
        glDeleteFramebuffers(1, &framebufferId_);
    }

    framebufferId_ = std::exchange(other.framebufferId_, 0);
    colorTextureId_ = std::exchange(other.colorTextureId_, 0);
    width_ = std::exchange(other.width_, 0);
    height_ = std::exchange(other.height_, 0);
    return *this;
}

bool Framebuffer::isValid() const {
    return framebufferId_ != 0 && colorTextureId_ != 0;
}

void Framebuffer::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, framebufferId_);
}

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
