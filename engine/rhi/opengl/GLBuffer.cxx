#include <glad/glad.h>
#include "GLBuffer.h"
#include "GLDevice.h"

namespace edge::rhi::opengl {

GLBuffer::GLBuffer(GLDevice* device, const RHIBufferDesc& desc) : m_Device(device), m_Desc(desc) {}

GLBuffer::~GLBuffer() {
    Shutdown();
}

bool GLBuffer::Initialize() {
    glGenBuffers(1, &m_Buffer);
    glBindBuffer(GL_ARRAY_BUFFER, m_Buffer);

    GLenum usage = m_Desc.hostVisible ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;
    glBufferData(GL_ARRAY_BUFFER, m_Desc.size, nullptr, usage);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    return true;
}

void GLBuffer::Shutdown() {
    if (m_Buffer != 0) {
        glDeleteBuffers(1, &m_Buffer);
        m_Buffer = 0;
    }
}

void* GLBuffer::Map() {
    glBindBuffer(GL_ARRAY_BUFFER, m_Buffer);
    m_MappedPtr = glMapBuffer(GL_ARRAY_BUFFER, GL_WRITE_ONLY);
    return m_MappedPtr;
}

void GLBuffer::Unmap() {
    if (m_MappedPtr) {
        glBindBuffer(GL_ARRAY_BUFFER, m_Buffer);
        glUnmapBuffer(GL_ARRAY_BUFFER);
        m_MappedPtr = nullptr;
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

} // namespace edge::rhi::opengl