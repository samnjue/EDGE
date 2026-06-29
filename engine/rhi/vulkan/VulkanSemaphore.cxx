#include "VulkanSemaphore.h"

namespace edge::rhi::vulkan {

VulkanSemaphore::VulkanSemaphore(VulkanDevice* device) : m_Device(device) {
    VkSemaphoreCreateInfo semInfo{};
    semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    vkCreateSemaphore(device->GetVkDevice(), &semInfo, nullptr, &m_Semaphore);
}

VulkanSemaphore::~VulkanSemaphore() {
    Shutdown();
}

void VulkanSemaphore::Shutdown() {
    if (m_Semaphore != VK_NULL_HANDLE) {
        vkDestroySemaphore(m_Device->GetVkDevice(), m_Semaphore, nullptr);
        m_Semaphore = VK_NULL_HANDLE;
    }
}

} // namespace edge::rhi::vulkan