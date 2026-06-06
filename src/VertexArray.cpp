#include "VertexArray.h"

VertexArray::VertexArray() {
    glGenVertexArrays(1, &m_vaoID);
    glGenBuffers(1, &m_vboID);
}

VertexArray::~VertexArray() {
    if (m_eboID) glDeleteBuffers(1, &m_eboID);
    if (m_vboID) glDeleteBuffers(1, &m_vboID);
    if (m_vaoID) glDeleteVertexArrays(1, &m_vaoID);
}

VertexArray::VertexArray(VertexArray&& other) noexcept
    : m_vaoID(other.m_vaoID), m_vboID(other.m_vboID), m_eboID(other.m_eboID),
      m_indexCount(other.m_indexCount), m_vertexCount(other.m_vertexCount),
      m_hasEBO(other.m_hasEBO) {
    other.m_vaoID = 0;
    other.m_vboID = 0;
    other.m_eboID = 0;
}

VertexArray& VertexArray::operator=(VertexArray&& other) noexcept {
    if (this != &other) {
        if (m_eboID) glDeleteBuffers(1, &m_eboID);
        if (m_vboID) glDeleteBuffers(1, &m_vboID);
        if (m_vaoID) glDeleteVertexArrays(1, &m_vaoID);
        m_vaoID = other.m_vaoID; other.m_vaoID = 0;
        m_vboID = other.m_vboID; other.m_vboID = 0;
        m_eboID = other.m_eboID; other.m_eboID = 0;
        m_indexCount = other.m_indexCount;
        m_vertexCount = other.m_vertexCount;
        m_hasEBO = other.m_hasEBO;
    }
    return *this;
}

void VertexArray::bind() const {
    glBindVertexArray(m_vaoID);
}

void VertexArray::unbind() const {
    glBindVertexArray(0);
}

void VertexArray::setVertexData(const void* data, GLsizeiptr size,
                                 GLuint index, GLint components,
                                 GLsizei stride, GLenum usage) {
    bind();
    glBindBuffer(GL_ARRAY_BUFFER, m_vboID);
    glBufferData(GL_ARRAY_BUFFER, size, data, usage);

    if (stride == 0) stride = components * sizeof(float);

    glVertexAttribPointer(index, components, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(index);

    // Store vertex count
    m_vertexCount = static_cast<GLsizei>(size / stride);
    unbind();
}

void VertexArray::setIndexData(const void* data, GLsizeiptr size, GLenum usage) {
    bind();
    if (m_eboID == 0) {
        glGenBuffers(1, &m_eboID);
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, data, usage);

    m_indexCount = static_cast<GLsizei>(size / sizeof(GLuint));
    m_hasEBO = true;
    unbind();
}
