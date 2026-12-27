#include "renderer/ShaderProgram.h"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::string readFile(const char* path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error(std::string("Failed to open shader: ") + path);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

template<typename GetStatus, typename GetLog>
std::string diagnostic(GLuint object, GetStatus getStatus, GetLog getLog) {
    GLint length = 0;
    getStatus(object, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
        return {};
    std::vector<char> log(static_cast<size_t>(length));
    GLsizei written = 0;
    getLog(object, length, &written, log.data());
    return {log.data(), static_cast<size_t>(written)};
}

std::string shaderLog(GLuint shader) {
    return diagnostic(shader, glGetShaderiv, glGetShaderInfoLog);
}

std::string programLog(GLuint program) {
    return diagnostic(program, glGetProgramiv, glGetProgramInfoLog);
}
}

ShaderProgram::ShaderProgram(const char* path) {
    const std::string source = readFile(path);
    const GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    const char* sourceText = source.c_str();
    glShaderSource(shader, 1, &sourceText, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        const std::string log = shaderLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile '" + std::string(path) + "':\n" + log);
    }

    program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);
    glDeleteShader(shader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        const std::string log = programLog(program);
        glDeleteProgram(program);
        program = 0;
        throw std::runtime_error("Failed to link '" + std::string(path) + "':\n" + log);
    }
}

ShaderProgram::~ShaderProgram() {
    if (program != 0)
        glDeleteProgram(program);
}

GLint ShaderProgram::uniformLocation(const char* name) const {
    return glGetUniformLocation(program, name);
}
