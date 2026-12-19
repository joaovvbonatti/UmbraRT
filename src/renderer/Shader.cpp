#include "renderer/Shader.h"

#include <fstream>
#include <stdexcept>
#include <sstream>
#include <vector>
#include <glad/gl.h>

namespace {
std::string shaderInfoLog(GLuint shader) {
    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return {};

    std::vector<char> log(static_cast<size_t>(logLength));
    GLsizei written = 0;
    glGetShaderInfoLog(shader, logLength, &written, log.data());
    return std::string(log.data(), static_cast<size_t>(written));
}

std::string programInfoLog(GLuint program) {
    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return {};

    std::vector<char> log(static_cast<size_t>(logLength));
    GLsizei written = 0;
    glGetProgramInfoLog(program, logLength, &written, log.data());
    return std::string(log.data(), static_cast<size_t>(written));
}

GLuint compileShader(GLenum type, const std::string& path, const std::string& source) {
    const GLuint shader = glCreateShader(type);
    if (shader == 0)
        throw std::runtime_error("Failed to create shader: " + path);

    const char* sourceText = source.c_str();
    glShaderSource(shader, 1, &sourceText, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_TRUE)
        return shader;

    const std::string log = shaderInfoLog(shader);
    glDeleteShader(shader);
    throw std::runtime_error("Failed to compile shader '" + path + "':\n" + log);
}

void bindUniformBlockIfPresent(GLuint program, const char* name, GLuint binding) {
    const GLuint block = glGetUniformBlockIndex(program, name);
    if (block != GL_INVALID_INDEX)
        glUniformBlockBinding(program, block, binding);
}
}

std::string Shader::readFile(const std::string& path) {
    std::ifstream file(path);

    if (!file.is_open()) {
        throw std::runtime_error("Error when opening: " + path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

Shader::Shader(const std::string& vertex_path, const std::string& fragment_path) {
    std::string vertexCode = readFile(vertex_path);
    std::string fragmentCode = readFile(fragment_path);

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertex_path, vertexCode);
    GLuint fragmentShader = 0;
    GLuint program = 0;

    try {
        fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragment_path, fragmentCode);
        program = glCreateProgram();
        if (program == 0)
            throw std::runtime_error("Failed to create shader program for '" + vertex_path +
                "' and '" + fragment_path + "'");

        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);

        GLint success = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (success != GL_TRUE) {
            throw std::runtime_error("Failed to link shaders '" + vertex_path + "' and '" +
                fragment_path + "':\n" + programInfoLog(program));
        }

        bindUniformBlockIfPresent(program, "SphereBuffer", 0);
        bindUniformBlockIfPresent(program, "BoxBuffer", 1);
        bindUniformBlockIfPresent(program, "PlaneBuffer", 2);
        bindUniformBlockIfPresent(program, "TriangleBuffer", 3);

        id = program;
        program = 0;
    } catch (...) {
        if (program != 0)
            glDeleteProgram(program);
        glDeleteShader(vertexShader);
        if (fragmentShader != 0)
            glDeleteShader(fragmentShader);
        throw;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void Shader::use() const {
    glUseProgram(id);
}

void Shader::setVec3(const std::string &name, const glm::vec3 &value) const {
    glUniform3f(glGetUniformLocation(id, name.c_str()), value.x, value.y, value.z);
}

void Shader::setVec2(const std::string &name, const glm::vec2 &value) const {
    glUniform2f(glGetUniformLocation(id, name.c_str()), value.x, value.y);
}

void Shader::setFloat(const std::string &name, const float value) const {
    glUniform1f(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::setInt(const std::string &name, const int value) const {
    glUniform1i(glGetUniformLocation(id, name.c_str()), value);
}
