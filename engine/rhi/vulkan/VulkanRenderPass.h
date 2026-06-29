#pragma once
#include "VulkanDevice.h"
#include "rhi/IRHIRenderPass.h"
#include "rhi/RHITypes.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanRenderPass : public IRHIRenderPass {
  public:
    VulkanRenderPass(VulkanDevice* device, const RHIRenderPassDesc& desc);
    VulkanRenderPass(VulkanDevice* device, VkRenderPass existingRenderPass);
    ~VulkanRenderPass() override;

    bool Initialize();
    void Shutdown();

    VkRenderPass GetVkRenderPass() const { return m_RenderPass; }

  private:
    VulkanDevice* m_Device;
    RHIRenderPassDesc m_Desc;
    VkRenderPass m_RenderPass = VK_NULL_HANDLE;
    bool m_OwnsRenderPass = true;
};

} // namespace edge::rhi::vulkan