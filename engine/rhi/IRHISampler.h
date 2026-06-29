#pragma once

namespace edge::rhi {

enum class RHIFilter { Nearest, Linear };
enum class RHISamplerAddressMode { Repeat, MirroredRepeat, ClampToEdge, ClampToBorder };

struct RHISamplerDesc {
    RHIFilter minFilter = RHIFilter::Linear;
    RHIFilter magFilter = RHIFilter::Linear;
    RHISamplerAddressMode addressModeU = RHISamplerAddressMode::Repeat;
    RHISamplerAddressMode addressModeV = RHISamplerAddressMode::Repeat;
    RHISamplerAddressMode addressModeW = RHISamplerAddressMode::Repeat;
    bool anisotropyEnable = false;
    float maxAnisotropy = 1.0f;
};

class IRHISampler {
  public:
    virtual ~IRHISampler() = default;
};

} // namespace edge::rhi