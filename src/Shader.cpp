#include "Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string_view>
#include <utility>

namespace {

std::string readTextFile(const char* path) {
    std::ifstream file(path, std::ios::in);
    if (!file.is_open()) {
        std::cerr << "Failed to open shader file: " << path << '\n';
        return {};
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

GLuint compileShaderFromFile(GLenum shaderType, const char* path) {
    const std::string source = readTextFile(path);
    if (source.empty()) {
        return 0;
    }

    const GLuint shader = glCreateShader(shaderType);
    const char* sourcePtr = source.c_str();
    const GLint sourceLength = static_cast<GLint>(source.size());
    glShaderSource(shader, 1, &sourcePtr, &sourceLength);
    glCompileShader(shader);

    GLint compileSucceeded = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compileSucceeded);
    if (compileSucceeded == GL_TRUE) {
        return shader;
    }

    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    std::string log(static_cast<std::size_t>(logLength), '\0');
    glGetShaderInfoLog(shader, logLength, nullptr, log.data());

    const std::string_view shaderTypeName =
        shaderType == GL_VERTEX_SHADER ? "vertex" : "fragment";
    std::cerr << "Failed to compile " << shaderTypeName << " shader: " << path << '\n'
              << log << '\n';

    glDeleteShader(shader);
    return 0;
}

GLuint linkShaderProgram(GLuint vertexShader, const char* vertexShaderPath,
                         GLuint fragmentShader, const char* fragmentShaderPath) {
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint linkSucceeded = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linkSucceeded);
    if (linkSucceeded == GL_TRUE) {
        return program;
    }

    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
    std::string log(static_cast<std::size_t>(logLength), '\0');
    glGetProgramInfoLog(program, logLength, nullptr, log.data());

    std::cerr << "Failed to link shader program:\n"
              << "  vertex: " << vertexShaderPath << '\n'
              << "  fragment: " << fragmentShaderPath << '\n'
              << log << '\n';

    glDeleteProgram(program);
    return 0;
}

} // namespace

Shader::Shader(const char* vertexShaderPath, const char* fragmentShaderPath) {
    const GLuint vertexShader = compileShaderFromFile(GL_VERTEX_SHADER, vertexShaderPath);
    const GLuint fragmentShader = compileShaderFromFile(GL_FRAGMENT_SHADER, fragmentShaderPath);
    if (vertexShader == 0 || fragmentShader == 0) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return;
    }

    programId_ = linkShaderProgram(vertexShader, vertexShaderPath, fragmentShader,
                                   fragmentShaderPath);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

Shader::~Shader() {
    if (programId_ != 0) {
        glDeleteProgram(programId_);
    }
}

Shader::Shader(Shader&& other) noexcept : programId_(std::exchange(other.programId_, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (programId_ != 0) {
        glDeleteProgram(programId_);
    }

    programId_ = std::exchange(other.programId_, 0);
    return *this;
}

bool Shader::isValid() const {
    return programId_ != 0;
}

GLuint Shader::id() const {
    return programId_;
}

void Shader::use() const {
    glUseProgram(programId_);
}
