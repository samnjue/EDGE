#include "VulkanFence.h"

namespace edge::rhi::vulkan {

VulkanFence::VulkanFence(VulkanDevice* device, bool signaled) : m_Device(device) {
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (signaled) fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    vkCreateFence(device->GetVkDevice(), &fenceInfo, nullptr, &m_Fence);
}

VulkanFence::~VulkanFence() {
    Shutdown();
}

void VulkanFence::Shutdown() {
    if (m_Fence != VK_NULL_HANDLE) {
        vkDestroyFence(m_Device->GetVkDevice(), m_Fence, nullptr);
        m_Fence = VK_NULL_HANDLE;
    }
}

void VulkanFence::Wait(uint64_t timeoutNs) {
    vkWaitForFences(m_Device->GetVkDevice(), 1, &m_Fence, VK_TRUE, timeoutNs);
}

void VulkanFence::Reset() {
    vkResetFences(m_Device->GetVkDevice(), 1, &m_Fence);
}

} // namespace edge::rhi::vulkan