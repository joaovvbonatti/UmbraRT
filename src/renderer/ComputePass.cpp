#include "renderer/ComputePass.h"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::string readFile(const char* path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error(std::string("Failed to open compute shader: ") + path);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

std::string shaderLog(GLuint shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
        return {};
    std::vector<char> log(static_cast<size_t>(length));
    GLsizei written = 0;
    glGetShaderInfoLog(shader, length, &written, log.data());
    return {log.data(), static_cast<size_t>(written)};
}

std::string programLog(GLuint program) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1)
        return {};
    std::vector<char> log(static_cast<size_t>(length));
    GLsizei written = 0;
    glGetProgramInfoLog(program, length, &written, log.data());
    return {log.data(), static_cast<size_t>(written)};
}
}

ComputePass::ComputePass() {
    const std::string source = readFile("shaders/compute.comp");
    const GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    const char* sourceText = source.c_str();
    glShaderSource(shader, 1, &sourceText, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        const std::string log = shaderLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile 'shaders/compute.comp':\n" + log);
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
        throw std::runtime_error("Failed to link compute program:\n" + log);
    }
}

ComputePass::~ComputePass() {
    if (program != 0)
        glDeleteProgram(program);
    if (texture != 0)
        glDeleteTextures(1, &texture);
}

void ComputePass::resize(int newWidth, int newHeight) {
    if (width == newWidth && height == newHeight)
        return;

    if (texture != 0)
        glDeleteTextures(1, &texture);

    width = newWidth;
    height = newHeight;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

GLuint ComputePass::execute(int newWidth, int newHeight) {
    if (newWidth <= 0 || newHeight <= 0)
        return texture;

    resize(newWidth, newHeight);
    glUseProgram(program);
    glBindImageTexture(0, texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glDispatchCompute((static_cast<GLuint>(width) + 15) / 16,
                      (static_cast<GLuint>(height) + 15) / 16, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    return texture;
}
