#include "VulkanRenderPass.h"
#include "VulkanUtils.h"
#include "core/Log.h"

namespace edge::rhi::vulkan {

VulkanRenderPass::VulkanRenderPass(VulkanDevice* device, const RHIRenderPassDesc& desc)
    : m_Device(device), m_Desc(desc), m_OwnsRenderPass(true) {}

VulkanRenderPass::VulkanRenderPass(VulkanDevice* device, VkRenderPass existingRenderPass)
    : m_Device(device), m_RenderPass(existingRenderPass), m_OwnsRenderPass(false) {}

VulkanRenderPass::~VulkanRenderPass() {
    Shutdown();
}

bool VulkanRenderPass::Initialize() {
    VkAttachmentDescription attachments[9] = {};
    VkAttachmentReference colorRefs[8] = {};
    uint32_t attachmentCount = m_Desc.colorAttachmentCount;

    for (uint32_t i = 0; i < m_Desc.colorAttachmentCount; i++) {
        attachments[i].format = ToVkFormat(m_Desc.colorAttachments[i].format);
        attachments[i].samples = VK_SAMPLE_COUNT_1_BIT;
        attachments[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        attachments[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachments[i].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[i].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[i].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        attachments[i].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorRefs[i] = {i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    }

    VkAttachmentReference depthRef{};
    if (m_Desc.depthAttachment) {
        uint32_t depthIdx = m_Desc.colorAttachmentCount;
        attachments[depthIdx].format = ToVkFormat(m_Desc.depthAttachment->format);
        attachments[depthIdx].samples = VK_SAMPLE_COUNT_1_BIT;
        attachments[depthIdx].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        attachments[depthIdx].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[depthIdx].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[depthIdx].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[depthIdx].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        attachments[depthIdx].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depthRef = {depthIdx, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        attachmentCount++;
    }

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = m_Desc.colorAttachmentCount;
    subpass.pColorAttachments = colorRefs;
    if (m_Desc.depthAttachment) subpass.pDepthStencilAttachment = &depthRef;

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = attachmentCount;
    renderPassInfo.pAttachments = attachments;
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    return vkCreateRenderPass(m_Device->GetVkDevice(), &renderPassInfo, nullptr, &m_RenderPass) == VK_SUCCESS;
}

void VulkanRenderPass::Shutdown() {
    if (m_OwnsRenderPass && m_RenderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(m_Device->GetVkDevice(), m_RenderPass, nullptr);
        m_RenderPass = VK_NULL_HANDLE;
    }
}

} // namespace edge::rhi::vulkan