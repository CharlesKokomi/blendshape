#include "Shader.h"
#include <cstdio>

Shader::Shader(const fs::path& vertPath, const fs::path& fragPath) {
    load(vertPath, fragPath);
}

Shader::~Shader() {
    if (m_programID) {
        glDeleteProgram(m_programID);
    }
}

Shader::Shader(Shader&& other) noexcept : m_programID(other.m_programID) {
    other.m_programID = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (m_programID) glDeleteProgram(m_programID);
        m_programID = other.m_programID;
        other.m_programID = 0;
    }
    return *this;
}

std::string Shader::readFile(const fs::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开着色器文件: " + path.string());
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void Shader::checkCompileErrors(GLuint shader, GLenum type) {
    GLint success;
    if (type != GL_LINK_STATUS) {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            GLint len;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
            std::vector<GLchar> log(len);
            glGetShaderInfoLog(shader, len, nullptr, log.data());
            fprintf(stderr, "着色器编译错误:\n%s\n", log.data());
            throw std::runtime_error("着色器编译失败");
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            GLint len;
            glGetProgramiv(shader, GL_INFO_LOG_LENGTH, &len);
            std::vector<GLchar> log(len);
            glGetProgramInfoLog(shader, len, nullptr, log.data());
            fprintf(stderr, "着色器链接错误:\n%s\n", log.data());
            throw std::runtime_error("着色器程序链接失败");
        }
    }
}

GLuint Shader::compileShader(GLenum type, const fs::path& path) {
    std::string source = readFile(path);
    const GLchar* src = source.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    checkCompileErrors(shader, type);
    return shader;
}

void Shader::load(const fs::path& vertPath, const fs::path& fragPath) {
    if (m_programID) {
        glDeleteProgram(m_programID);
    }

    GLuint vertShader = compileShader(GL_VERTEX_SHADER, vertPath);
    GLuint fragShader = compileShader(GL_FRAGMENT_SHADER, fragPath);

    m_programID = glCreateProgram();
    glAttachShader(m_programID, vertShader);
    glAttachShader(m_programID, fragShader);
    glLinkProgram(m_programID);
    checkCompileErrors(m_programID, GL_LINK_STATUS);

    // Shaders are linked, we can delete them
    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    printf("着色器加载成功: %s + %s (ID=%u)\n",
           vertPath.filename().string().c_str(),
           fragPath.filename().string().c_str(),
           m_programID);
}

void Shader::use() const {
    glUseProgram(m_programID);
}

void Shader::unbind() const {
    glUseProgram(0);
}

GLint Shader::getUniformLocation(const std::string& name) const {
    GLint loc = glGetUniformLocation(m_programID, name.c_str());
    if (loc == -1) {
        fprintf(stderr, "警告: 着色器变量 '%s' 未找到\n", name.c_str());
    }
    return loc;
}

void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(getUniformLocation(name), value);
}

void Shader::setFloat(const std::string& name, float value) const {
    glUniform1f(getUniformLocation(name), value);
}

void Shader::setVec2(const std::string& name, float x, float y) const {
    glUniform2f(getUniformLocation(name), x, y);
}

void Shader::setVec3(const std::string& name, float x, float y, float z) const {
    glUniform3f(getUniformLocation(name), x, y, z);
}

void Shader::setVec3(const std::string& name, const float* ptr) const {
    glUniform3fv(getUniformLocation(name), 1, ptr);
}

void Shader::setVec4(const std::string& name, float x, float y, float z, float w) const {
    glUniform4f(getUniformLocation(name), x, y, z, w);
}

void Shader::setMat3(const std::string& name, const float* ptr) const {
    glUniformMatrix3fv(getUniformLocation(name), 1, GL_FALSE, ptr);
}

void Shader::setMat4(const std::string& name, const float* ptr) const {
    glUniformMatrix4fv(getUniformLocation(name), 1, GL_FALSE, ptr);
}

void Shader::setFloatArray(const std::string& name, const float* data, int count) const {
    glUniform1fv(getUniformLocation(name), count, data);
}
