#include "Texture.h"

#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

struct PpmImage {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;
};

PpmImage loadPpmImage(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open image file: " << path << '\n';
        return {};
    }

    std::string magicNumber;
    file >> magicNumber;
    if (magicNumber != "P3") {
        std::cerr << "Unsupported PPM format in " << path << ". Expected ASCII P3.\n";
        return {};
    }

    PpmImage image;
    int maxValue = 0;
    file >> image.width >> image.height >> maxValue;
    if (!file || image.width <= 0 || image.height <= 0 || maxValue != 255) {
        std::cerr << "Invalid PPM header in " << path << '\n';
        return {};
    }

    image.pixels.resize(static_cast<std::size_t>(image.width * image.height * 3));
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        int value = 0;
        file >> value;
        if (!file || value < 0 || value > 255) {
            std::cerr << "Invalid pixel data in " << path << '\n';
            return {};
        }
        image.pixels[i] = static_cast<unsigned char>(value);
    }

    return image;
}

} // namespace

Texture::Texture(const char* imagePath) {
    const PpmImage image = loadPpmImage(imagePath);
    if (image.pixels.empty()) {
        return;
    }

    glGenTextures(1, &textureId_);
    glBindTexture(GL_TEXTURE_2D, textureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, image.width, image.height, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, image.pixels.data());
}

Texture::~Texture() {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
    }
}

Texture::Texture(Texture&& other) noexcept : textureId_(std::exchange(other.textureId_, 0)) {}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
    }

    textureId_ = std::exchange(other.textureId_, 0);
    return *this;
}

bool Texture::isValid() const {
    return textureId_ != 0;
}

void Texture::bind(GLenum textureUnit) const {
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_2D, textureId_);
}
