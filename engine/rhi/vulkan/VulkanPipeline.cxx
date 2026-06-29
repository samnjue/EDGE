#include "VulkanPipeline.h"
#include "VulkanDescriptorSet.h"
#include "VulkanRenderPass.h"
#include "VulkanShader.h"
#include "VulkanUtils.h"
#include "core/Log.h"

namespace edge::rhi::vulkan {

VulkanPipeline::VulkanPipeline(VulkanDevice* device, const RHIPipelineDesc& desc, IRHIRenderPass* renderPass)
    : m_Device(device), m_Desc(desc), m_RenderPass(renderPass) {}

VulkanPipeline::~VulkanPipeline() {
    Shutdown();
}

bool VulkanPipeline::Initialize() {
    VkPipelineShaderStageCreateInfo stages[2] = {};
    uint32_t stageCount = 0;

    if (!m_Desc.vertexShader) {
        EDGE_LOG_ERROR("Cannot initialize Vulkan Graphics Pipeline: Vertex shader is missing (nullptr).");
        return false;
    }

    if (m_Desc.vertexShader) {
        stages[stageCount].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[stageCount].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[stageCount].module = static_cast<VulkanShader*>(m_Desc.vertexShader)->GetVkModule();
        stages[stageCount].pName = "main";
        stageCount++;
    }
    if (m_Desc.fragmentShader) {
        stages[stageCount].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[stageCount].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[stageCount].module = static_cast<VulkanShader*>(m_Desc.fragmentShader)->GetVkModule();
        stages[stageCount].pName = "main";
        stageCount++;
    }

    VkVertexInputBindingDescription bindings[RHIVertexInputLayout::MAX_BINDINGS] = {};
    VkVertexInputAttributeDescription attributes[RHIVertexInputLayout::MAX_ATTRIBUTES] = {};

    for (uint32_t i = 0; i < m_Desc.vertexLayout.bindingCount; i++) {
        bindings[i].binding = m_Desc.vertexLayout.bindings[i].binding;
        bindings[i].stride = m_Desc.vertexLayout.bindings[i].stride;
        bindings[i].inputRate =
            m_Desc.vertexLayout.bindings[i].perInstance ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
    }
    for (uint32_t i = 0; i < m_Desc.vertexLayout.attributeCount; i++) {
        attributes[i].location = m_Desc.vertexLayout.attributes[i].location;
        attributes[i].binding = 0; // Simplified: assume binding 0 for now
        attributes[i].format = ToVkFormat(m_Desc.vertexLayout.attributes[i].format);
        attributes[i].offset = m_Desc.vertexLayout.attributes[i].offset;
    }

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = m_Desc.vertexLayout.bindingCount;
    vertexInputInfo.pVertexBindingDescriptions = bindings;
    vertexInputInfo.vertexAttributeDescriptionCount = m_Desc.vertexLayout.attributeCount;
    vertexInputInfo.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = ToVkTopology(m_Desc.raster.topology);
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = ToVkPolygonMode(m_Desc.raster.fillMode);
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = ToVkCullMode(m_Desc.raster.cullMode);
    rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachments[8] = {};
    for (uint32_t i = 0; i < m_Desc.blend.attachmentCount; i++) {
        colorBlendAttachments[i].colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colorBlendAttachments[i].blendEnable = m_Desc.blend.attachments[i].enabled ? VK_TRUE : VK_FALSE;
    }

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = m_Desc.blend.attachmentCount;
    colorBlending.pAttachments = colorBlendAttachments;

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    if (m_Desc.depthFormat != RHIFormat::Unknown) {
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = m_Desc.depthStencil.depthTest ? VK_TRUE : VK_FALSE;
        depthStencil.depthWriteEnable = m_Desc.depthStencil.depthWrite ? VK_TRUE : VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.stencilTestEnable = VK_FALSE;
    }

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

    VkDescriptorSetLayout setLayouts[4] = {};
    for (uint32_t i = 0; i < m_Desc.descriptorSetLayoutCount; i++) {
        setLayouts[i] = static_cast<VulkanDescriptorSetLayout*>(m_Desc.descriptorSetLayouts[i])->GetVkLayout();
    }
    pipelineLayoutInfo.setLayoutCount = m_Desc.descriptorSetLayoutCount;
    pipelineLayoutInfo.pSetLayouts = setLayouts;

    if (vkCreatePipelineLayout(m_Device->GetVkDevice(), &pipelineLayoutInfo, nullptr, &m_Layout) != VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to create pipeline layout.");
        return false;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    VkPipelineRenderingCreateInfo renderingCreateInfo{};
    VkFormat colorAttachmentFormat = VK_FORMAT_B8G8R8A8_UNORM;
    if (!m_RenderPass) {
        renderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        renderingCreateInfo.colorAttachmentCount = 1;
        renderingCreateInfo.pColorAttachmentFormats = &colorAttachmentFormat;
        if (m_Desc.depthFormat != RHIFormat::Unknown) {
            renderingCreateInfo.depthAttachmentFormat = VK_FORMAT_D24_UNORM_S8_UINT;
        }
        pipelineInfo.pNext = &renderingCreateInfo;
    }

    pipelineInfo.stageCount = stageCount;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = (m_Desc.depthFormat != RHIFormat::Unknown) ? &depthStencil : nullptr;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = m_Layout;
    pipelineInfo.renderPass =
        m_RenderPass ? static_cast<VulkanRenderPass*>(m_RenderPass)->GetVkRenderPass() : VK_NULL_HANDLE;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;

    if (vkCreateGraphicsPipelines(m_Device->GetVkDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_Pipeline) !=
        VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to create graphics pipeline.");
        return false;
    }

    return true;
}

void VulkanPipeline::Shutdown() {
    VkDevice device = m_Device->GetVkDevice();
    if (m_Pipeline != VK_NULL_HANDLE) vkDestroyPipeline(device, m_Pipeline, nullptr);
    if (m_Layout != VK_NULL_HANDLE) vkDestroyPipelineLayout(device, m_Layout, nullptr);
    m_Pipeline = VK_NULL_HANDLE;
    m_Layout = VK_NULL_HANDLE;
}

} // namespace edge::rhi::vulkan