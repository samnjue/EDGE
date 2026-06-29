#include "GLCommandBuffer.h"
#include "GLBuffer.h"
#include "GLDescriptorSet.h"
#include "GLDevice.h"
#include "GLPipeline.h"
#include "GLSwapchain.h"
#include "GLTexture.h"
#include <glad/glad.h>

namespace edge::rhi::opengl {

GLCommandBuffer::GLCommandBuffer(GLDevice* device) : m_Device(device) {}

GLCommandBuffer::~GLCommandBuffer() {
    if (m_VAO != 0) glDeleteVertexArrays(1, &m_VAO);
}

void GLCommandBuffer::Begin() {
    m_Commands.clear();
    m_Recording = true;
}

void GLCommandBuffer::End() {
    m_Recording = false;
}

void GLCommandBuffer::BeginRenderPass(IRHIRenderPass*, IRHISwapchain* /*swapchain*/, uint32_t,
                                      const math::Vec4& clearColor) {
    m_Commands.push_back([=]() {
        glViewport(0, 0, 1280, 720);
        glClearColor(clearColor.x, clearColor.y, clearColor.z, clearColor.w);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    });
}

void GLCommandBuffer::EndRenderPass() {
    // End of render pass
}

void GLCommandBuffer::BindPipeline(IRHIPipeline* pipeline) {
    m_BoundPipeline = static_cast<GLPipeline*>(pipeline);
    m_Commands.push_back([=]() { m_BoundPipeline->Bind(); });
}

void GLCommandBuffer::BindVertexBuffers(uint32_t /*firstBinding*/, uint32_t bindingCount, IRHIBuffer* const* buffers,
                                        const size_t* /*offsets*/) {
    if (!buffers || bindingCount == 0) return;
    GLBuffer* glBuffer = static_cast<GLBuffer*>(buffers[0]);
    m_Commands.push_back([=]() { m_VBO = glBuffer->GetGLBuffer(); });
}

void GLCommandBuffer::BindIndexBuffer(IRHIBuffer* buffer, RHIFormat /*format*/, size_t /*offset*/) {
    if (!buffer) return;
    GLBuffer* glBuffer = static_cast<GLBuffer*>(buffer);
    m_Commands.push_back([=]() { m_IBO = glBuffer->GetGLBuffer(); });
}

void GLCommandBuffer::BindDescriptorSet(IRHIPipeline* /*pipeline*/, uint32_t /*setIndex*/, IRHIDescriptorSet* set) {
    if (!set) return;
    GLDescriptorSet* glSet = static_cast<GLDescriptorSet*>(set);
    m_Commands.push_back([=]() { glSet->ApplyBindings(); });
}

void GLCommandBuffer::SetViewport(float x, float y, float width, float height, float /*minDepth*/, float /*maxDepth*/) {
    m_Commands.push_back([=]() {
        glViewport(static_cast<GLint>(x), static_cast<GLint>(y), static_cast<GLsizei>(width),
                   static_cast<GLsizei>(height));
    });
}

void GLCommandBuffer::SetScissor(int32_t x, int32_t y, uint32_t width, uint32_t height) {
    m_Commands.push_back([=]() { glScissor(x, y, static_cast<GLsizei>(width), static_cast<GLsizei>(height)); });
}

void GLCommandBuffer::Draw(uint32_t vertexCount, uint32_t firstVertex) {
    m_Commands.push_back([=]() {
        if (m_VAO == 0) { glGenVertexArrays(1, &m_VAO); }
        glBindVertexArray(m_VAO);
        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);

        if (m_BoundPipeline) { m_BoundPipeline->SetupVertexAttributes(); }

        glDrawArrays(GL_TRIANGLES, firstVertex, vertexCount);
        glBindVertexArray(0);
    });
}

void GLCommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t /*vertexOffset*/) {
    m_Commands.push_back([=]() {
        if (m_VAO == 0) { glGenVertexArrays(1, &m_VAO); }
        glBindVertexArray(m_VAO);
        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_IBO);

        if (m_BoundPipeline) { m_BoundPipeline->SetupVertexAttributes(); }

        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT,
                       reinterpret_cast<const void*>(static_cast<uintptr_t>(firstIndex * sizeof(uint16_t))));
        glBindVertexArray(0);
    });
}

void GLCommandBuffer::CopyBuffer(IRHIBuffer*, IRHIBuffer*, size_t, size_t, size_t) {
    // Handled by GLDevice::CopyBuffer for now
}

void GLCommandBuffer::CopyBufferToTexture(IRHIBuffer* srcBuffer, IRHITexture* dstTexture, uint32_t /*width*/,
                                          uint32_t /*height*/) {
    if (!srcBuffer || !dstTexture) return;
    GLBuffer* glBuffer = static_cast<GLBuffer*>(srcBuffer);
    GLTexture* glTexture = static_cast<GLTexture*>(dstTexture);

    void* pixelData = glBuffer->Map();
    if (pixelData) {
        glTexture->UploadData(pixelData, 0);
        glBuffer->Unmap();
    }
}

void GLCommandBuffer::Execute() {
    for (auto& cmd : m_Commands) {
        cmd();
    }
    m_Commands.clear();
}

} // namespace edge::rhi::opengl