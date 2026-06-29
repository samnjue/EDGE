#pragma once
#include "rhi/IRHIFence.h"
#include "VulkanDevice.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanFence : public IRHIFence {
  public:
    VulkanFence(VulkanDevice* device, bool signaled);
    ~VulkanFence() override;

    void Wait(uint64_t timeoutNs = UINT64_MAX) override;
    void Reset() override;

    VkFence GetVkFence() const { return m_Fence; }
    void Shutdown();

  private:
    VulkanDevice* m_Device;
    VkFence m_Fence = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan