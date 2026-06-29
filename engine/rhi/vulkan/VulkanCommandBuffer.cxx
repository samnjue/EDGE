#include "VulkanCommandBuffer.h"
#include "VulkanBuffer.h"
#include "VulkanDescriptorSet.h"
#include "VulkanPipeline.h"
#include "VulkanRenderPass.h"
#include "VulkanSwapchain.h"
#include "VulkanTexture.h"
#include "VulkanUtils.h"
#include "core/Log.h"

namespace edge::rhi::vulkan {

VulkanCommandBuffer::VulkanCommandBuffer(VulkanDevice* device) : m_Device(device) {}
VulkanCommandBuffer::~VulkanCommandBuffer() {
    Shutdown();
}

bool VulkanCommandBuffer::Initialize() {
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_Device->GetCommandPool();
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;

    return vkAllocateCommandBuffers(m_Device->GetVkDevice(), &allocInfo, &m_CommandBuffer) == VK_SUCCESS;
}

void VulkanCommandBuffer::Shutdown() {
    if (m_CommandBuffer != VK_NULL_HANDLE) {
        vkFreeCommandBuffers(m_Device->GetVkDevice(), m_Device->GetCommandPool(), 1, &m_CommandBuffer);
        m_CommandBuffer = VK_NULL_HANDLE;
    }
}

void VulkanCommandBuffer::Begin() {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(m_CommandBuffer, &beginInfo);
}

void VulkanCommandBuffer::End() {
    vkEndCommandBuffer(m_CommandBuffer);
}

void VulkanCommandBuffer::BeginRenderPass(IRHIRenderPass* renderPass, IRHISwapchain* swapchain, uint32_t imageIndex,
                                          const edge::math::Vec4& clearColor) {
    VkRenderPass vkRenderPass = renderPass
                                    ? static_cast<VulkanRenderPass*>(renderPass)->GetVkRenderPass()
                                    : static_cast<VulkanRenderPass*>(swapchain->GetRenderPass())->GetVkRenderPass();

    VkFramebuffer framebuffer = static_cast<VulkanSwapchain*>(swapchain)->GetFramebuffer(imageIndex);

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = vkRenderPass;
    renderPassInfo.framebuffer = framebuffer;
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = {static_cast<VulkanSwapchain*>(swapchain)->GetWidth(),
                                        static_cast<VulkanSwapchain*>(swapchain)->GetHeight()};

    VkClearValue clearValue{};
    clearValue.color = {{clearColor.x, clearColor.y, clearColor.z, clearColor.w}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearValue;

    vkCmdBeginRenderPass(m_CommandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
}

void VulkanCommandBuffer::EndRenderPass() {
    vkCmdEndRenderPass(m_CommandBuffer);
}

void VulkanCommandBuffer::BindPipeline(IRHIPipeline* pipeline) {
    vkCmdBindPipeline(m_CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      static_cast<VulkanPipeline*>(pipeline)->GetVkPipeline());
}

void VulkanCommandBuffer::BindVertexBuffers(uint32_t firstBinding, uint32_t count, IRHIBuffer* const* buffers,
                                            const size_t* offsets) {
    VkBuffer vkBuffers[8] = {};
    VkDeviceSize vkOffsets[8] = {};
    for (uint32_t i = 0; i < count; i++) {
        vkBuffers[i] = static_cast<VulkanBuffer*>(buffers[i])->GetVkBuffer();
        vkOffsets[i] = offsets[i];
    }
    vkCmdBindVertexBuffers(m_CommandBuffer, firstBinding, count, vkBuffers, vkOffsets);
}

void VulkanCommandBuffer::BindIndexBuffer(IRHIBuffer* buffer, RHIFormat format, size_t offset) {
    VkIndexType indexType = VK_INDEX_TYPE_UINT16;
    if (format == RHIFormat::R32_UINT) { indexType = VK_INDEX_TYPE_UINT32; }
    vkCmdBindIndexBuffer(m_CommandBuffer, static_cast<VulkanBuffer*>(buffer)->GetVkBuffer(), offset, indexType);
}

void VulkanCommandBuffer::BindDescriptorSet(IRHIPipeline* pipeline, uint32_t setIndex, IRHIDescriptorSet* set) {
    VkDescriptorSet vkSet = static_cast<VulkanDescriptorSet*>(set)->GetVkSet();
    VkPipelineLayout layout = static_cast<VulkanPipeline*>(pipeline)->GetVkLayout();
    vkCmdBindDescriptorSets(m_CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, setIndex, 1, &vkSet, 0, nullptr);
}

void VulkanCommandBuffer::SetViewport(float x, float y, float width, float height, float minDepth, float maxDepth) {
    VkViewport viewport{};
    viewport.x = x;
    viewport.y = y;
    viewport.width = width;
    viewport.height = height;
    viewport.minDepth = minDepth;
    viewport.maxDepth = maxDepth;
    vkCmdSetViewport(m_CommandBuffer, 0, 1, &viewport);
}

void VulkanCommandBuffer::SetScissor(int32_t x, int32_t y, uint32_t width, uint32_t height) {
    VkRect2D scissor{};
    scissor.offset = {x, y};
    scissor.extent = {width, height};
    vkCmdSetScissor(m_CommandBuffer, 0, 1, &scissor);
}

void VulkanCommandBuffer::Draw(uint32_t vertexCount, uint32_t firstVertex) {
    vkCmdDraw(m_CommandBuffer, vertexCount, 1, firstVertex, 0);
}

void VulkanCommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset) {
    vkCmdDrawIndexed(m_CommandBuffer, indexCount, 1, firstIndex, vertexOffset, 0);
}

void VulkanCommandBuffer::CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset,
                                     size_t dstOffset) {
    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = srcOffset;
    copyRegion.dstOffset = dstOffset;
    copyRegion.size = size;
    vkCmdCopyBuffer(m_CommandBuffer, static_cast<VulkanBuffer*>(src)->GetVkBuffer(),
                    static_cast<VulkanBuffer*>(dst)->GetVkBuffer(), 1, &copyRegion);
}

void VulkanCommandBuffer::CopyBufferToTexture(IRHIBuffer* srcBuffer, IRHITexture* dstTexture, uint32_t width,
                                              uint32_t height) {
    if (!srcBuffer || !dstTexture) return;

    VulkanTexture* vkTexture = static_cast<VulkanTexture*>(dstTexture);
    VkBuffer vkBuffer = static_cast<VulkanBuffer*>(srcBuffer)->GetVkBuffer();

    const auto& desc = vkTexture->GetDesc();

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = vkTexture->GetVkImage();
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = desc.mipLevels;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = desc.arrayLevels;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

    vkCmdPipelineBarrier(m_CommandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,
                         nullptr, 0, nullptr, 1, &barrier);

    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = desc.arrayLevels;
    region.imageOffset = {0, 0, 0};
    region.imageExtent = {width, height, 1};

    vkCmdCopyBufferToImage(m_CommandBuffer, vkBuffer, vkTexture->GetVkImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                           &region);

    if (desc.mipLevels > 1) {
        vkTexture->GenerateMips(m_CommandBuffer);
    } else {
        vkTexture->TransitionLayout(m_CommandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
}


} // namespace edge::rhi::vulkan