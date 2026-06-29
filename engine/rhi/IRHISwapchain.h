#pragma once
#include <cstdint>

namespace edge::rhi {

class IRHIRenderPass;

class IRHISwapchain {
  public:
    virtual ~IRHISwapchain() = default;
    virtual uint32_t GetImageCount() const = 0;
    virtual uint32_t GetWidth() const = 0;
    virtual uint32_t GetHeight() const = 0;
    virtual void Resize(uint32_t width, uint32_t height) = 0;
    virtual IRHIRenderPass* GetRenderPass() const = 0;
};

} // namespace edge::rhi