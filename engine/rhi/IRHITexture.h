#pragma once
#include "RHITypes.h"
#include <cstdint>

namespace edge::rhi {

class IRHISampler;

class IRHITexture {
  public:
    virtual ~IRHITexture() = default;
    virtual uint32_t GetWidth() const = 0;
    virtual uint32_t GetHeight() const = 0;
    virtual RHIFormat GetFormat() const = 0;
};

} // namespace edge::rhi