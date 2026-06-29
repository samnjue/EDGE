#pragma once
#include "rhi/IRHIShader.h"
#include "VulkanDevice.h"
#include <vector>
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanShader : public IRHIShader {
  public:
    VulkanShader(VulkanDevice* device, RHIShaderStage stage, const uint32_t* code, size_t codeSizeWords);
    ~VulkanShader() override;

    bool Initialize();
    void Shutdown();

    VkShaderModule GetVkModule() const { return m_Module; }
    RHIShaderStage GetStage() const { return m_Stage; }

  private:
    VulkanDevice* m_Device;
    RHIShaderStage m_Stage;
    std::vector<uint32_t> m_Code;
    VkShaderModule m_Module = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan