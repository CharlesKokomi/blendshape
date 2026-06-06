#pragma once

#include <glad/glad.h>
#include <string>
#include <string_view>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

class Shader {
public:
    Shader() = default;
    Shader(const fs::path& vertPath, const fs::path& fragPath);
    ~Shader();

    // Non-copyable, movable
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void load(const fs::path& vertPath, const fs::path& fragPath);
    void use() const;
    void unbind() const;

    GLuint id() const { return m_programID; }

    // Uniform setters
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, float x, float y) const;
    void setVec3(const std::string& name, float x, float y, float z) const;
    void setVec3(const std::string& name, const float* ptr) const;
    void setVec4(const std::string& name, float x, float y, float z, float w) const;
    void setMat3(const std::string& name, const float* ptr) const;
    void setMat4(const std::string& name, const float* ptr) const;
    void setFloatArray(const std::string& name, const float* data, int count) const;

    GLint getUniformLocation(const std::string& name) const;

private:
    GLuint compileShader(GLenum type, const fs::path& path);
    std::string readFile(const fs::path& path);
    void checkCompileErrors(GLuint shader, GLenum type);

    GLuint m_programID = 0;
};
