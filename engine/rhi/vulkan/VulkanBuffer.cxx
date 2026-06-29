#include "VulkanBuffer.h"
#include "VulkanUtils.h"
#include "core/Log.h"

namespace edge::rhi::vulkan {

VulkanBuffer::VulkanBuffer(VulkanDevice* device, const RHIBufferDesc& desc) : m_Device(device), m_Desc(desc) {}
VulkanBuffer::~VulkanBuffer() {
    Shutdown();
}

bool VulkanBuffer::Initialize() {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = m_Desc.size;
    bufferInfo.usage = ToVkBufferUsage(m_Desc.usage);
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(m_Device->GetVkDevice(), &bufferInfo, nullptr, &m_Buffer) != VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to create buffer.");
        return false;
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(m_Device->GetVkDevice(), m_Buffer, &memRequirements);

    VkMemoryPropertyFlags properties =
        m_Desc.hostVisible ? (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
                           : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    uint32_t memoryType = FindMemoryType(memRequirements.memoryTypeBits, properties);
    if (memoryType == UINT32_MAX) {
        EDGE_LOG_ERROR("Failed to find suitable memory type for buffer.");
        return false;
    }

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = memoryType;

    if (vkAllocateMemory(m_Device->GetVkDevice(), &allocInfo, nullptr, &m_Memory) != VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to allocate buffer memory.");
        return false;
    }

    vkBindBufferMemory(m_Device->GetVkDevice(), m_Buffer, m_Memory, 0);
    return true;
}

void VulkanBuffer::Shutdown() {
    VkDevice device = m_Device->GetVkDevice();
    if (m_MappedPtr) Unmap();
    if (m_Memory != VK_NULL_HANDLE) vkFreeMemory(device, m_Memory, nullptr);
    if (m_Buffer != VK_NULL_HANDLE) vkDestroyBuffer(device, m_Buffer, nullptr);
    m_Memory = VK_NULL_HANDLE;
    m_Buffer = VK_NULL_HANDLE;
}

void* VulkanBuffer::Map() {
    if (!m_MappedPtr) { vkMapMemory(m_Device->GetVkDevice(), m_Memory, 0, m_Desc.size, 0, &m_MappedPtr); }
    return m_MappedPtr;
}

void VulkanBuffer::Unmap() {
    if (m_MappedPtr) {
        vkUnmapMemory(m_Device->GetVkDevice(), m_Memory);
        m_MappedPtr = nullptr;
    }
}

uint32_t VulkanBuffer::FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(m_Device->GetPhysicalDevice(), &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    return UINT32_MAX;
}

} // namespace edge::rhi::vulkan