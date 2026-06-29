#pragma once
#include "rhi/IRHIBuffer.h"
#include "VulkanDevice.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanBuffer : public IRHIBuffer {
  public:
    VulkanBuffer(VulkanDevice* device, const RHIBufferDesc& desc);
    ~VulkanBuffer() override;

    bool Initialize();
    void Shutdown();

    void* Map() override;
    void Unmap() override;
    size_t GetSize() const override { return m_Desc.size; }

    VkBuffer GetVkBuffer() const { return m_Buffer; }
    VkDeviceMemory GetVkMemory() const { return m_Memory; }

  private:
    VulkanDevice* m_Device;
    RHIBufferDesc m_Desc;
    VkBuffer m_Buffer = VK_NULL_HANDLE;
    VkDeviceMemory m_Memory = VK_NULL_HANDLE;
    void* m_MappedPtr = nullptr;

    uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
};

} // namespace edge::rhi::vulkan