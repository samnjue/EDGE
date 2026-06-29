#pragma once
#include <glad/glad.h>
#include "math/Vec4.h"
#include "rhi/IRHICommandBuffer.h"
#include "rhi/RHITypes.h"
#include <SDL3/SDL_opengl.h>
#include <functional>
#include <vector>

namespace edge::rhi::opengl {

class GLDevice;
class GLPipeline;

class GLCommandBuffer : public IRHICommandBuffer {
  public:
    GLCommandBuffer(GLDevice* device);
    ~GLCommandBuffer() override;

    void Begin() override;
    void End() override;
    void BeginRenderPass(IRHIRenderPass*, IRHISwapchain*, uint32_t, const edge::math::Vec4& clearColor) override;
    void EndRenderPass() override;
    void BindPipeline(IRHIPipeline* pipeline) override;
    void BindVertexBuffers(uint32_t firstBinding, uint32_t count, IRHIBuffer* const* buffers,
                           const size_t* offsets) override;
    void BindIndexBuffer(IRHIBuffer* buffer, RHIFormat format, size_t offset) override;
    void BindDescriptorSet(IRHIPipeline*, uint32_t, IRHIDescriptorSet*) override;
    void SetViewport(float x, float y, float width, float height, float minDepth, float maxDepth) override;
    void SetScissor(int32_t x, int32_t y, uint32_t width, uint32_t height) override;
    void Draw(uint32_t vertexCount, uint32_t firstVertex) override;
    void DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset) override;
    void CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset, size_t dstOffset) override;
    void CopyBufferToTexture(IRHIBuffer* srcBuffer, IRHITexture* dstTexture, uint32_t width, uint32_t height) override;

    // GL-specific: Execute recorded commands
    void Execute();

  private:
    GLDevice* m_Device;
    bool m_Recording = false;

    std::vector<std::function<void()>> m_Commands;

    // State tracking
    GLPipeline* m_BoundPipeline = nullptr;
    GLuint m_VAO = 0;
    GLuint m_VBO = 0;
    GLuint m_IBO = 0;
};

} // namespace edge::rhi::opengl