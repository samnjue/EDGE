#pragma once
#include "rhi/RHITypes.h"
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

inline VkFormat ToVkFormat(RHIFormat format) {
    switch (format) {
    case RHIFormat::R8G8B8A8_UNORM:
        return VK_FORMAT_R8G8B8A8_UNORM;
    case RHIFormat::B8G8R8A8_UNORM:
        return VK_FORMAT_B8G8R8A8_UNORM;
    case RHIFormat::R32G32B32A32_FLOAT:
        return VK_FORMAT_R32G32B32A32_SFLOAT;
    case RHIFormat::R32G32B32_FLOAT:
        return VK_FORMAT_R32G32B32_SFLOAT;
    case RHIFormat::R32G32_FLOAT:
        return VK_FORMAT_R32G32_SFLOAT;
    case RHIFormat::R32_FLOAT:
        return VK_FORMAT_R32_SFLOAT;
    case RHIFormat::R8_UNORM:
        return VK_FORMAT_R8_UNORM;
    case RHIFormat::R16_UINT:
        return VK_FORMAT_R16_UINT;
    case RHIFormat::R32_UINT:
        return VK_FORMAT_R32_UINT;
    case RHIFormat::D32_FLOAT:
        return VK_FORMAT_D32_SFLOAT;
    case RHIFormat::D24_UNORM_S8_UINT:
        return VK_FORMAT_D24_UNORM_S8_UINT;
    default:
        return VK_FORMAT_UNDEFINED;
    }
}

inline VkShaderStageFlagBits ToVkShaderStage(RHIShaderStage stage) {
    switch (stage) {
    case RHIShaderStage::Vertex:
        return VK_SHADER_STAGE_VERTEX_BIT;
    case RHIShaderStage::Fragment:
        return VK_SHADER_STAGE_FRAGMENT_BIT;
    case RHIShaderStage::Compute:
        return VK_SHADER_STAGE_COMPUTE_BIT;
    }
    return VK_SHADER_STAGE_ALL;
}

inline VkBufferUsageFlags ToVkBufferUsage(RHIBufferUsage usage) {
    VkBufferUsageFlags flags = 0;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHIBufferUsage::Vertex))
        flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHIBufferUsage::Index))
        flags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHIBufferUsage::Uniform))
        flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHIBufferUsage::TransferSrc))
        flags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHIBufferUsage::TransferDst))
        flags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHIBufferUsage::Storage))
        flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    return flags;
}

inline VkImageUsageFlags ToVkImageUsage(RHITextureUsage usage) {
    VkImageUsageFlags flags = 0;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHITextureUsage::Sampled))
        flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHITextureUsage::ColorAttachment))
        flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHITextureUsage::DepthStencilAttachment))
        flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHITextureUsage::TransferSrc))
        flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHITextureUsage::TransferDst))
        flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (static_cast<uint32_t>(usage) & static_cast<uint32_t>(RHITextureUsage::Storage))
        flags |= VK_IMAGE_USAGE_STORAGE_BIT;
    return flags;
}

inline VkPrimitiveTopology ToVkTopology(RHIPrimitiveTopology topo) {
    switch (topo) {
    case RHIPrimitiveTopology::TriangleList:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    case RHIPrimitiveTopology::TriangleStrip:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    case RHIPrimitiveTopology::LineList:
        return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    case RHIPrimitiveTopology::PointList:
        return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    }
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
}

inline VkCullModeFlags ToVkCullMode(RHICullMode mode) {
    switch (mode) {
    case RHICullMode::None:
        return VK_CULL_MODE_NONE;
    case RHICullMode::Front:
        return VK_CULL_MODE_FRONT_BIT;
    case RHICullMode::Back:
        return VK_CULL_MODE_BACK_BIT;
    }
    return VK_CULL_MODE_NONE;
}

inline VkPolygonMode ToVkPolygonMode(RHIFillMode mode) {
    switch (mode) {
    case RHIFillMode::Fill:
        return VK_POLYGON_MODE_FILL;
    case RHIFillMode::Line:
        return VK_POLYGON_MODE_LINE;
    case RHIFillMode::Point:
        return VK_POLYGON_MODE_POINT;
    }
    return VK_POLYGON_MODE_FILL;
}

inline VkSamplerAddressMode ToVkAddressMode(RHISamplerAddressMode mode) {
    switch (mode) {
    case RHISamplerAddressMode::Repeat:
        return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    case RHISamplerAddressMode::MirroredRepeat:
        return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case RHISamplerAddressMode::ClampToEdge:
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case RHISamplerAddressMode::ClampToBorder:
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    }
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}

} // namespace edge::rhi::vulkan