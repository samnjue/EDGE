#pragma once
#include "math/Vec4.h"
#include "RHITypes.h"

namespace edge::rhi {

class IRHIPipeline;
class IRHIBuffer;
class IRHITexture;
class IRHIRenderPass;
class IRHISwapchain;
class IRHIDescriptorSet;

class IRHICommandBuffer {
  public:
    virtual ~IRHICommandBuffer() = default;

    virtual void Begin() = 0;
    virtual void End() = 0;

    virtual void BeginRenderPass(IRHIRenderPass* renderPass, IRHISwapchain* swapchain, uint32_t imageIndex,
                                 const edge::math::Vec4& clearColor) = 0;
    virtual void EndRenderPass() = 0;

    virtual void BindPipeline(IRHIPipeline* pipeline) = 0;
    virtual void BindVertexBuffers(uint32_t firstBinding, uint32_t count, IRHIBuffer* const* buffers,
                                   const size_t* offsets) = 0;
    virtual void BindIndexBuffer(IRHIBuffer* buffer, RHIFormat format, size_t offset) = 0;
    virtual void BindDescriptorSet(IRHIPipeline* pipeline, uint32_t setIndex, IRHIDescriptorSet* set) = 0;

    virtual void SetViewport(float x, float y, float width, float height, float minDepth, float maxDepth) = 0;
    virtual void SetScissor(int32_t x, int32_t y, uint32_t width, uint32_t height) = 0;

    virtual void Draw(uint32_t vertexCount, uint32_t firstVertex) = 0;
    virtual void DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset) = 0;

    virtual void CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset, size_t dstOffset) = 0;

    virtual void CopyBufferToTexture(IRHIBuffer* srcBuffer, IRHITexture* dstTexture, uint32_t width,
                                     uint32_t height) = 0;
};

} // namespace edge::rhi