#include "Shader.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

namespace {

std::string readTextFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Failed to open shader file: " + path);
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

const char* shaderTypeName(GLenum type) {
    switch (type) {
    case GL_VERTEX_SHADER:
        return "vertex";
    case GL_FRAGMENT_SHADER:
        return "fragment";
    default:
        return "unknown";
    }
}

std::vector<std::string> splitLines(const std::string& source) {
    std::vector<std::string> lines;
    std::istringstream stream(source);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

std::vector<int> extractLineNumbers(const std::string& log) {
    std::vector<int> lines;
    for (std::size_t i = 0; i < log.size(); ++i) {
        if (i > 0 && std::isdigit(static_cast<unsigned char>(log[i - 1]))) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(log[i]))) {
            continue;
        }

        std::size_t end = i;
        while (end < log.size() && std::isdigit(static_cast<unsigned char>(log[end]))) {
            ++end;
        }
        if (end >= log.size() || (log[end] != ':' && log[end] != '(')) {
            i = end;
            continue;
        }

        const std::size_t lineStart = end + 1;
        std::size_t lineEnd = lineStart;
        while (lineEnd < log.size() && std::isdigit(static_cast<unsigned char>(log[lineEnd]))) {
            ++lineEnd;
        }
        if (lineEnd == lineStart) {
            i = end;
            continue;
        }
        if (log[end] == '(' && (lineEnd >= log.size() || log[lineEnd] != ')')) {
            i = lineEnd;
            continue;
        }

        const int lineNumber = std::stoi(log.substr(lineStart, lineEnd - lineStart));
        bool seen = false;
        for (const int existing : lines) {
            if (existing == lineNumber) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            lines.push_back(lineNumber);
        }
        i = lineEnd;
    }
    return lines;
}

std::string sourceContext(const std::string& source, const std::vector<int>& lineNumbers) {
    if (lineNumbers.empty()) {
        return {};
    }

    const std::vector<std::string> lines = splitLines(source);
    std::ostringstream out;
    out << "\nSource context:";
    for (const int lineNumber : lineNumbers) {
        if (lineNumber < 1 || lineNumber > static_cast<int>(lines.size())) {
            continue;
        }

        const int firstLine = std::max(1, lineNumber - 1);
        const int lastLine = std::min(static_cast<int>(lines.size()), lineNumber + 1);
        out << "\n";
        for (int currentLine = firstLine; currentLine <= lastLine; ++currentLine) {
            out << (currentLine == lineNumber ? "> " : "  ");
            out << currentLine << ": " << lines[static_cast<std::size_t>(currentLine - 1)] << "\n";
        }
    }
    return out.str();
}

GLuint compileShader(GLenum type, const std::string& source, const std::string& path) {
    const GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error(
            std::string("Shader compile failed for ") + shaderTypeName(type) + " shader " + path + ":\n" +
            log + sourceContext(source, extractLineNumbers(log)));
    }

    return shader;
}

} // namespace

Shader::~Shader() {
    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

Shader::Shader(Shader&& other) noexcept : program_(std::exchange(other.program_, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (program_ != 0) {
            glDeleteProgram(program_);
        }
        program_ = std::exchange(other.program_, 0);
    }
    return *this;
}

void Shader::loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    const std::string vertexSource = readTextFile(vertexPath);
    const std::string fragmentSource = readTextFile(fragmentPath);

    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, vertexPath);
    std::optional<GLuint> fragmentShader;
    try {
        fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
    } catch (...) {
        glDeleteShader(vertexShader);
        throw;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, *fragmentShader);
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(*fragmentShader);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        glDeleteProgram(program);
        throw std::runtime_error("Shader link failed:\n" + log);
    }

    if (program_ != 0) {
        glDeleteProgram(program_);
    }
    program_ = program;
}

void Shader::reset() {
    if (program_ != 0) {
        glDeleteProgram(program_);
        program_ = 0;
    }
}

void Shader::use() const {
    glUseProgram(program_);
}

void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(glGetUniformLocation(program_, name.c_str()), value);
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    glUniformMatrix4fv(glGetUniformLocation(program_, name.c_str()), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(program_, name.c_str()), 1, glm::value_ptr(value));
}
