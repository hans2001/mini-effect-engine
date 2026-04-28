#pragma once

#include <glad/gl.h>

#include <string>

/**
 * @brief RAII wrapper for a linked OpenGL shader program.
 *
 * The object loads shader source from disk, compiles vertex/fragment shaders,
 * links them into a program, and owns the resulting program ID.
 */
class Shader {
public:
    /** Load, compile, and link a shader program from two GLSL source files. */
    Shader(const char* vertexShaderPath, const char* fragmentShaderPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    /** Report whether program creation succeeded. */
    bool isValid() const;
    /** Raw OpenGL program ID for low-level uniform queries. */
    GLuint id() const;
    /** Make this shader program the current program for subsequent draw calls. */
    void use() const;

private:
    GLuint programId_ = 0;
};
