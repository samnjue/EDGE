#pragma once
#include "rhi/IRHIFence.h"
#include "VulkanDevice.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanSemaphore : public IRHISemaphore {
  public:
    VulkanSemaphore(VulkanDevice* device);
    ~VulkanSemaphore() override;

    VkSemaphore GetVkSemaphore() const { return m_Semaphore; }
    void Shutdown();

  private:
    VulkanDevice* m_Device;
    VkSemaphore m_Semaphore = VK_NULL_HANDLE;
};

} // namespace edge::rhi::vulkan