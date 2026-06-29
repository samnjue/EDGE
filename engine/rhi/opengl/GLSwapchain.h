#pragma once
#include "rhi/IRHISwapchain.h"

namespace edge::rhi::opengl {

class GLDevice;

class GLSwapchain : public IRHISwapchain {
  public:
    GLSwapchain(GLDevice* device, uint32_t width, uint32_t height);
    ~GLSwapchain() override;

    uint32_t GetImageCount() const override { return 2; }
    uint32_t GetWidth() const override { return m_Width; }
    uint32_t GetHeight() const override { return m_Height; }
    void Resize(uint32_t width, uint32_t height) override;

    edge::rhi::IRHIRenderPass* GetRenderPass() const override { return nullptr; }

  private:
    GLDevice* m_Device;
    uint32_t m_Width, m_Height;
};

} // namespace edge::rhi::opengl