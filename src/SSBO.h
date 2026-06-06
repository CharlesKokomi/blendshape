#pragma once

#include <glad/glad.h>
#include <cassert>
#include <vector>

/// RAII wrapper for OpenGL Shader Storage Buffer Object
/// Supports binding to a specific SSBO binding point for use in shaders
class SSBO {
public:
    SSBO() { glGenBuffers(1, &m_ssboID); }

    ~SSBO() {
        if (m_ssboID) glDeleteBuffers(1, &m_ssboID);
    }

    SSBO(const SSBO&) = delete;
    SSBO& operator=(const SSBO&) = delete;

    SSBO(SSBO&& other) noexcept : m_ssboID(other.m_ssboID), m_size(other.m_size) {
        other.m_ssboID = 0;
        other.m_size = 0;
    }

    SSBO& operator=(SSBO&& other) noexcept {
        if (this != &other) {
            if (m_ssboID) glDeleteBuffers(1, &m_ssboID);
            m_ssboID = other.m_ssboID;
            m_size = other.m_size;
            other.m_ssboID = 0;
            other.m_size = 0;
        }
        return *this;
    }

    /// Upload data to the SSBO
    /// @param data       Pointer to data
    /// @param size       Size in bytes
    /// @param usage      GL usage hint (default: GL_DYNAMIC_DRAW for frequently updated SSBOs)
    void upload(const void* data, GLsizeiptr size, GLenum usage = GL_DYNAMIC_DRAW) {
        bind();
        glBufferData(GL_SHADER_STORAGE_BUFFER, size, data, usage);
        m_size = size;
        unbind();
    }

    /// Upload data from a vector
    template<typename T>
    void upload(const std::vector<T>& vec, GLenum usage = GL_DYNAMIC_DRAW) {
        upload(vec.data(), vec.size() * sizeof(T), usage);
    }

    /// Update a sub-range of the SSBO (more efficient than full upload)
    void subUpload(GLintptr offset, GLsizeiptr size, const void* data) {
        bind();
        glBufferSubData(GL_SHADER_STORAGE_BUFFER, offset, size, data);
        unbind();
    }

    /// Bind to a specific SSBO binding point
    void bindBase(GLuint bindingPoint) const {
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bindingPoint, m_ssboID);
    }

    /// Bind as GL_SHADER_STORAGE_BUFFER (for data upload)
    void bind() const {
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_ssboID);
    }

    void unbind() const {
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }

    GLuint id() const { return m_ssboID; }
    GLsizeiptr size() const { return m_size; }

private:
    GLuint m_ssboID = 0;
    GLsizeiptr m_size = 0;
};
