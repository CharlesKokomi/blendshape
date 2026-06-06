#pragma once

#include <glad/glad.h>
#include <vector>
#include <cassert>

/// RAII wrapper for OpenGL Vertex Array Object + associated Vertex Buffer
class VertexArray {
public:
    VertexArray();
    ~VertexArray();

    VertexArray(const VertexArray&) = delete;
    VertexArray& operator=(const VertexArray&) = delete;
    VertexArray(VertexArray&& other) noexcept;
    VertexArray& operator=(VertexArray&& other) noexcept;

    void bind() const;
    void unbind() const;

    /// Upload vertex data and set up attribute pointer
    /// @param data      Pointer to vertex data
    /// @param size      Total size in bytes
    /// @param index     Attribute location in shader
    /// @param components Number of components per vertex (e.g., 3 for vec3)
    /// @param stride    Byte offset between consecutive vertices (0 = tightly packed)
    /// @param usage     GL usage hint (default: GL_STATIC_DRAW)
    void setVertexData(const void* data, GLsizeiptr size,
                       GLuint index, GLint components,
                       GLsizei stride = 0, GLenum usage = GL_STATIC_DRAW);

    /// Upload index data (optional — if not used, draw with glDrawArrays)
    void setIndexData(const void* data, GLsizeiptr size, GLenum usage = GL_STATIC_DRAW);

    GLuint vaoID() const { return m_vaoID; }
    GLuint vboID() const { return m_vboID; }
    GLuint eboID() const { return m_eboID; }
    GLsizei indexCount() const { return m_indexCount; }
    GLsizei vertexCount() const { return m_vertexCount; }
    bool hasIndexBuffer() const { return m_hasEBO; }

private:
    GLuint m_vaoID = 0;
    GLuint m_vboID = 0;
    GLuint m_eboID = 0;
    GLsizei m_indexCount = 0;
    GLsizei m_vertexCount = 0;
    bool m_hasEBO = false;
};
