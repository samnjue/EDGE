#include "VulkanShader.h"
#include "core/Log.h"

namespace edge::rhi::vulkan {

VulkanShader::VulkanShader(VulkanDevice* device, RHIShaderStage stage, const uint32_t* code, size_t codeSizeWords)
    : m_Device(device), m_Stage(stage), m_Code(code, code + codeSizeWords) {}

VulkanShader::~VulkanShader() {
    Shutdown();
}

bool VulkanShader::Initialize() {
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = m_Code.size() * sizeof(uint32_t);
    createInfo.pCode = m_Code.data();

    if (vkCreateShaderModule(m_Device->GetVkDevice(), &createInfo, nullptr, &m_Module) != VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to create shader module.");
        return false;
    }
    return true;
}

void VulkanShader::Shutdown() {
    if (m_Module != VK_NULL_HANDLE) {
        vkDestroyShaderModule(m_Device->GetVkDevice(), m_Module, nullptr);
        m_Module = VK_NULL_HANDLE;
    }
}

} // namespace edge::rhi::vulkan