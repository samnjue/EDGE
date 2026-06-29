#include "VulkanDescriptorSet.h"
#include "VulkanTexture.h"
#include "VulkanBuffer.h"
#include "core/Log.h"

namespace edge::rhi::vulkan {

VulkanDescriptorSetLayout::VulkanDescriptorSetLayout(VulkanDevice* device, const RHIDescriptorSetLayoutDesc& desc)
    : m_Device(device), m_Desc(desc) {}

VulkanDescriptorSetLayout::~VulkanDescriptorSetLayout() {
    Shutdown();
}

bool VulkanDescriptorSetLayout::Initialize() {
    VkDescriptorSetLayoutBinding bindings[RHIDescriptorSetLayoutDesc::MAX_BINDINGS];
    for (uint32_t i = 0; i < m_Desc.bindingCount; i++) {
        bindings[i].binding = m_Desc.bindings[i].binding;
        bindings[i].descriptorType = [&]() {
            switch (m_Desc.bindings[i].type) {
            case RHIDescriptorType::UniformBuffer:
                return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            case RHIDescriptorType::StorageBuffer:
                return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            case RHIDescriptorType::CombinedImageSampler:
                return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            case RHIDescriptorType::StorageImage:
                return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
            case RHIDescriptorType::InputAttachment:
                return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            }
            return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        }();
        bindings[i].descriptorCount = m_Desc.bindings[i].count;
        bindings[i].stageFlags = static_cast<VkShaderStageFlags>(m_Desc.bindings[i].stages);
        bindings[i].pImmutableSamplers = nullptr;
    }

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = m_Desc.bindingCount;
    layoutInfo.pBindings = bindings;

    return vkCreateDescriptorSetLayout(m_Device->GetVkDevice(), &layoutInfo, nullptr, &m_Layout) == VK_SUCCESS;
}

void VulkanDescriptorSetLayout::Shutdown() {
    if (m_Layout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(m_Device->GetVkDevice(), m_Layout, nullptr);
        m_Layout = VK_NULL_HANDLE;
    }
}

VulkanDescriptorSet::VulkanDescriptorSet(VulkanDevice* device, VulkanDescriptorSetLayout* layout)
    : m_Device(device), m_Layout(layout) {
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = device->GetDescriptorPool();
    allocInfo.descriptorSetCount = 1;
    VkDescriptorSetLayout layouts[] = {layout->GetVkLayout()};
    allocInfo.pSetLayouts = layouts;
    vkAllocateDescriptorSets(device->GetVkDevice(), &allocInfo, &m_Set);
}

VulkanDescriptorSet::~VulkanDescriptorSet() {
    // Descriptor sets freed when pool is destroyed
}

void VulkanDescriptorSet::UpdateBuffer(uint32_t binding, IRHIBuffer* buffer, size_t offset, size_t range) {
    VkDescriptorBufferInfo bufferInfo{};
    bufferInfo.buffer = static_cast<VulkanBuffer*>(buffer)->GetVkBuffer();
    bufferInfo.offset = offset;
    bufferInfo.range = range;

    VkWriteDescriptorSet descriptorWrite{};
    descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptorWrite.dstSet = m_Set;
    descriptorWrite.dstBinding = binding;
    descriptorWrite.dstArrayElement = 0;
    descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptorWrite.descriptorCount = 1;
    descriptorWrite.pBufferInfo = &bufferInfo;

    vkUpdateDescriptorSets(m_Device->GetVkDevice(), 1, &descriptorWrite, 0, nullptr);
}

void VulkanDescriptorSet::UpdateTexture(uint32_t binding, IRHITexture* texture, IRHISampler* sampler) {
    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView = static_cast<VulkanTexture*>(texture)->GetVkImageView();
    imageInfo.sampler = static_cast<VulkanSampler*>(sampler)->GetVkSampler();

    VkWriteDescriptorSet descriptorWrite{};
    descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptorWrite.dstSet = m_Set;
    descriptorWrite.dstBinding = binding;
    descriptorWrite.dstArrayElement = 0;
    descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    descriptorWrite.descriptorCount = 1;
    descriptorWrite.pImageInfo = &imageInfo;

    vkUpdateDescriptorSets(m_Device->GetVkDevice(), 1, &descriptorWrite, 0, nullptr);
}

} // namespace edge::rhi::vulkan