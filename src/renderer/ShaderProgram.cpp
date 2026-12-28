#include "renderer/ShaderProgram.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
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

bool hasIncludeExtension() {
    const GLubyte* extensions = glGetString(GL_EXTENSIONS);
    if (extensions == nullptr)
        return false;
    const std::string list(reinterpret_cast<const char*>(extensions));
    return list.find("GL_ARB_shading_language_include") != std::string::npos;
}

// GLSL has no #include of its own, so ShaderProgram expands
// `#include "relative/path"` lines itself, resolved against the including
// file's directory. Each expansion is wrapped in #line directives so
// compiler diagnostics point at the chunk file and line, not the
// assembled source. Naming the file in #line needs the
// ARB_shading_language_include extension; without it only the line
// number is reset. Cycles are rejected.
std::string expandIncludes(const std::filesystem::path& path,
                           std::vector<std::filesystem::path>& active,
                           bool nameFilesInLineDirectives) {
    if (std::find(active.begin(), active.end(), path) != active.end())
        throw std::runtime_error("Cyclic shader include involving: " + path.generic_string());
    active.push_back(path);

    std::istringstream input(readFile(path.string().c_str()));
    std::string result;
    std::string line;
    int lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        const size_t first = line.find_first_not_of(" \t");
        const bool isInclude = first != std::string::npos
            && line.compare(first, 8, "#include") == 0;
        const size_t quoteBegin = isInclude ? line.find('"', first) : std::string::npos;
        const size_t quoteEnd = quoteBegin == std::string::npos
            ? std::string::npos : line.find('"', quoteBegin + 1);
        if (!isInclude || quoteBegin == std::string::npos || quoteEnd == std::string::npos) {
            result += line + '\n';
            continue;
        }
        const std::filesystem::path included =
            path.parent_path() / line.substr(quoteBegin + 1, quoteEnd - quoteBegin - 1);
        result += "#line 1";
        if (nameFilesInLineDirectives)
            result += " \"" + included.generic_string() + "\"";
        result += '\n';
        const std::string expanded = expandIncludes(included, active, nameFilesInLineDirectives);
        result += expanded;
        if (!expanded.empty() && expanded.back() != '\n')
            result += '\n';
        result += "#line " + std::to_string(lineNumber + 1);
        if (nameFilesInLineDirectives)
            result += " \"" + path.generic_string() + "\"";
        result += '\n';
    }
    active.pop_back();
    return result;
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
    std::vector<std::filesystem::path> activeIncludes;
    const bool nameFiles = hasIncludeExtension();
    std::string source = expandIncludes(std::filesystem::path(path), activeIncludes, nameFiles);
    if (nameFiles && source.find("#line ") != std::string::npos) {
        // The extension directive must precede any non-preprocessor token:
        // insert it right after the #version line.
        const size_t firstLineEnd = source.find('\n');
        if (firstLineEnd != std::string::npos)
            source.insert(firstLineEnd + 1, "#extension GL_ARB_shading_language_include : enable\n");
    }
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
