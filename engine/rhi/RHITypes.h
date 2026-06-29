#pragma once
#include "math/Vec4.h"
#include <cstdint>
#include <type_traits>

namespace edge::rhi {

class IRHIShader;
class IRHIDescriptorSetLayout;

enum class RHIFormat {
    Unknown = 0,
    R8G8B8A8_UNORM,
    B8G8R8A8_UNORM,
    R32G32B32A32_FLOAT,
    R32G32B32_FLOAT,
    R32G32_FLOAT,
    R32_FLOAT,
    R8_UNORM,
    R16_UINT,
    R32_UINT,
    D32_FLOAT,
    D24_UNORM_S8_UINT,
};

enum class RHIBufferUsage : uint32_t {
    None = 0,
    Vertex = 1 << 0,
    Index = 1 << 1,
    Uniform = 1 << 2,
    TransferSrc = 1 << 3,
    TransferDst = 1 << 4,
    Storage = 1 << 5,
};
inline constexpr RHIBufferUsage operator|(RHIBufferUsage a, RHIBufferUsage b) {
    return static_cast<RHIBufferUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}
inline constexpr RHIBufferUsage operator&(RHIBufferUsage a, RHIBufferUsage b) {
    return static_cast<RHIBufferUsage>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

enum class RHITextureUsage : uint32_t {
    None = 0,
    Sampled = 1 << 0,
    ColorAttachment = 1 << 1,
    DepthStencilAttachment = 1 << 2,
    TransferSrc = 1 << 3,
    TransferDst = 1 << 4,
    Storage = 1 << 5,
};
inline constexpr RHITextureUsage operator|(RHITextureUsage a, RHITextureUsage b) {
    return static_cast<RHITextureUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}
inline bool operator&(RHITextureUsage lhs, RHITextureUsage rhs) {
    return (static_cast<std::underlying_type_t<RHITextureUsage>>(lhs) &
            static_cast<std::underlying_type_t<RHITextureUsage>>(rhs)) != 0;
}

enum class RHIShaderStage : uint32_t {
    Vertex = 1 << 0,
    Fragment = 1 << 1,
    Compute = 1 << 2,
};
inline constexpr RHIShaderStage operator|(RHIShaderStage a, RHIShaderStage b) {
    return static_cast<RHIShaderStage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

enum class RHICullMode { None, Front, Back };
enum class RHIFillMode { Fill, Line, Point };
enum class RHIPrimitiveTopology { TriangleList, TriangleStrip, LineList, PointList };

enum class RHIDescriptorType {
    UniformBuffer,
    StorageBuffer,
    CombinedImageSampler,
    StorageImage,
    InputAttachment,
};

struct RHIBufferDesc {
    size_t size = 0;
    RHIBufferUsage usage = RHIBufferUsage::None;
    bool hostVisible = false; // Enables the buffer to be CPU mappable
};

struct RHITextureDesc {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 1;
    uint32_t mipLevels = 1;
    uint32_t arrayLevels = 1;
    RHIFormat format = RHIFormat::Unknown;
    RHITextureUsage usage = RHITextureUsage::None;
};

struct RHIVertexAttribute {
    uint32_t location = 0;
    RHIFormat format = RHIFormat::Unknown;
    uint32_t offset = 0;
};

struct RHIVertexBinding {
    uint32_t binding = 0;
    uint32_t stride = 0;
    bool perInstance = false;
};

struct RHIBlendAttachment {
    bool enabled = false;
};

struct RHIBlendState {
    RHIBlendAttachment attachments[8];
    uint32_t attachmentCount = 1;
};

struct RHIDepthStencilState {
    bool depthTest = false;
    bool depthWrite = false;
};

struct RHIRasterState {
    RHICullMode cullMode = RHICullMode::Back;
    RHIFillMode fillMode = RHIFillMode::Fill;
    RHIPrimitiveTopology topology = RHIPrimitiveTopology::TriangleList;
};

struct RHIVertexInputLayout {
    static constexpr uint32_t MAX_BINDINGS = 8;
    static constexpr uint32_t MAX_ATTRIBUTES = 16;
    RHIVertexBinding bindings[MAX_BINDINGS];
    uint32_t bindingCount = 0;
    RHIVertexAttribute attributes[MAX_ATTRIBUTES];
    uint32_t attributeCount = 0;
};

struct RHIRenderPassColorAttachment {
    RHIFormat format;
};

struct RHIRenderPassDepthAttachment {
    RHIFormat format;
};

struct RHIRenderPassDesc {
    RHIRenderPassColorAttachment colorAttachments[8];
    uint32_t colorAttachmentCount = 0;
    RHIRenderPassDepthAttachment* depthAttachment = nullptr;
};

struct RHIDescriptorBinding {
    uint32_t binding = 0;
    RHIDescriptorType type;
    uint32_t count = 1;
    RHIShaderStage stages;
};

struct RHIDescriptorSetLayoutDesc {
    static constexpr uint32_t MAX_BINDINGS = 16;
    RHIDescriptorBinding bindings[MAX_BINDINGS];
    uint32_t bindingCount = 0;
};

struct RHIPipelineDesc {
    IRHIShader* vertexShader = nullptr;
    IRHIShader* fragmentShader = nullptr;
    IRHIDescriptorSetLayout* descriptorSetLayouts[4] = {};
    uint32_t descriptorSetLayoutCount = 0;
    RHIVertexInputLayout vertexLayout;
    RHIBlendState blend;
    RHIDepthStencilState depthStencil;
    RHIRasterState raster;
    RHIFormat colorFormats[8];
    uint32_t colorAttachmentCount = 1;
    RHIFormat depthFormat = RHIFormat::Unknown;
};

} // namespace edge::rhi