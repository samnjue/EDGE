#pragma once
#include "RHITypes.h"

namespace edge::rhi {

class IRHIBuffer;
class IRHITexture;
class IRHISampler;

class IRHIDescriptorSetLayout {
  public:
    virtual ~IRHIDescriptorSetLayout() = default;
};

class IRHIDescriptorSet {
  public:
    virtual ~IRHIDescriptorSet() = default;
    virtual void UpdateBuffer(uint32_t binding, IRHIBuffer* buffer, size_t offset, size_t range) = 0;
    virtual void UpdateTexture(uint32_t binding, IRHITexture* texture, IRHISampler* sampler) = 0;
};

} // namespace edge::rhi