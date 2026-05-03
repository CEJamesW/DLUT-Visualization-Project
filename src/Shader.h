#pragma once

#include <string>

#include <glm/glm.hpp>

#include "GLLoader.h"

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);
    void reset();
    void use() const;
    void setInt(const std::string& name, int value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    GLuint id() const { return program_; }

private:
    GLuint program_ = 0;
};
