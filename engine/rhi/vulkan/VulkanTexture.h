#pragma once
#include "VulkanDevice.h"
#include "rhi/IRHISampler.h"
#include "rhi/IRHITexture.h"
#include "rhi/RHITypes.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanTexture : public IRHITexture {
  public:
    VulkanTexture(VulkanDevice* device, const RHITextureDesc& desc);
    ~VulkanTexture() override;

    bool Initialize();
    void Shutdown();

    uint32_t GetWidth() const override { return m_Desc.width; }
    uint32_t GetHeight() const override { return m_Desc.height; }
    RHIFormat GetFormat() const override { return m_Desc.format; }
    const RHITextureDesc& GetDesc() const { return m_Desc; }

    VkImage GetVkImage() const { return m_Image; }
    VkImageView GetVkImageView() const { return m_ImageView; }
    VkDeviceMemory GetVkMemory() const { return m_Memory; }

    void TransitionLayout(VkCommandBuffer cmd, VkImageLayout oldLayout, VkImageLayout newLayout);
    void GenerateMips(VkCommandBuffer cmd);

  private:
    VulkanDevice* m_Device;
    RHITextureDesc m_Desc;
    VkImage m_Image = VK_NULL_HANDLE;
    VkImageView m_ImageView = VK_NULL_HANDLE;
    VkDeviceMemory m_Memory = VK_NULL_HANDLE;

    uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
};

class VulkanSampler : public IRHISampler {
  public:
    VulkanSampler(VulkanDevice* device, const RHISamplerDesc& desc);
    ~VulkanSampler() override;

    bool Initialize();
    void Shutdown();

    VkSampler GetVkSampler() const { return m_Sampler; }

  private:
    VulkanDevice* m_Device;
    RHISamplerDesc m_Desc;
    VkSampler m_Sampler = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan