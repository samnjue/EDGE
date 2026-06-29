#pragma once
#include "rhi/IRHICommandBuffer.h"
#include "VulkanDevice.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanCommandBuffer : public IRHICommandBuffer {
  public:
    VulkanCommandBuffer(VulkanDevice* device);
    ~VulkanCommandBuffer() override;

    bool Initialize();
    void Shutdown();

    void Begin() override;
    void End() override;

    void BeginRenderPass(IRHIRenderPass* renderPass, IRHISwapchain* swapchain, uint32_t imageIndex,
                         const edge::math::Vec4& clearColor) override;
    void EndRenderPass() override;

    void BindPipeline(IRHIPipeline* pipeline) override;
    void BindVertexBuffers(uint32_t firstBinding, uint32_t count, IRHIBuffer* const* buffers,
                           const size_t* offsets) override;
    void BindIndexBuffer(IRHIBuffer* buffer, RHIFormat format, size_t offset) override;
    void BindDescriptorSet(IRHIPipeline* pipeline, uint32_t setIndex, IRHIDescriptorSet* set) override;

    void SetViewport(float x, float y, float width, float height, float minDepth, float maxDepth) override;
    void SetScissor(int32_t x, int32_t y, uint32_t width, uint32_t height) override;

    void Draw(uint32_t vertexCount, uint32_t firstVertex) override;
    void DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset) override;

    void CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset, size_t dstOffset) override;

    virtual void CopyBufferToTexture(IRHIBuffer* srcBuffer, IRHITexture* dstTexture, uint32_t width,
                                     uint32_t height) override;


    VkCommandBuffer GetVkCommandBuffer() const { return m_CommandBuffer; }

  private:
    VulkanDevice* m_Device;
    VkCommandBuffer m_CommandBuffer = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan