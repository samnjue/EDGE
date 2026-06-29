#pragma once
#include "rhi/IRHIPipeline.h"
#include "rhi/IRHIRenderPass.h"
#include "VulkanDevice.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanPipeline : public IRHIPipeline {
  public:
    VulkanPipeline(VulkanDevice* device, const RHIPipelineDesc& desc, IRHIRenderPass* renderPass);
    ~VulkanPipeline() override;

    bool Initialize();
    void Shutdown();

    VkPipeline GetVkPipeline() const { return m_Pipeline; }
    VkPipelineLayout GetVkLayout() const { return m_Layout; }

  private:
    VulkanDevice* m_Device;
    RHIPipelineDesc m_Desc;
    IRHIRenderPass* m_RenderPass;
    VkPipeline m_Pipeline = VK_NULL_HANDLE;
    VkPipelineLayout m_Layout = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan