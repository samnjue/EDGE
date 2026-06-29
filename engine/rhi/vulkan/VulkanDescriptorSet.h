#pragma once
#include "rhi/IRHIDescriptorSet.h"
#include "VulkanDevice.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanDescriptorSetLayout : public IRHIDescriptorSetLayout {
  public:
    VulkanDescriptorSetLayout(VulkanDevice* device, const RHIDescriptorSetLayoutDesc& desc);
    ~VulkanDescriptorSetLayout() override;

    bool Initialize();
    void Shutdown();

    VkDescriptorSetLayout GetVkLayout() const { return m_Layout; }

  private:
    VulkanDevice* m_Device;
    RHIDescriptorSetLayoutDesc m_Desc;
    VkDescriptorSetLayout m_Layout = VK_NULL_HANDLE;
};

class VulkanDescriptorSet : public IRHIDescriptorSet {
  public:
    VulkanDescriptorSet(VulkanDevice* device, VulkanDescriptorSetLayout* layout);
    ~VulkanDescriptorSet() override;

    void UpdateBuffer(uint32_t binding, IRHIBuffer* buffer, size_t offset, size_t range) override;
    void UpdateTexture(uint32_t binding, IRHITexture* texture, IRHISampler* sampler) override;

    VkDescriptorSet GetVkSet() const { return m_Set; }

  private:
    VulkanDevice* m_Device;
    VulkanDescriptorSetLayout* m_Layout;
    VkDescriptorSet m_Set = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan