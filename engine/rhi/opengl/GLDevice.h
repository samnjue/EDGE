#pragma once

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef CreateSemaphore
#undef APIENTRY
#endif

#include <glad/glad.h>
#include "rhi/IRHIDevice.h"
#include <SDL3/SDL.h>

namespace edge::rhi::opengl {

class GLDescriptorSetLayout;
class GLDescriptorSet;

class GLDevice : public IRHIDevice {
  public:
    GLDevice(void* nativeWindow, uint32_t width, uint32_t height);
    ~GLDevice() override;

    bool Initialize() override;
    void Shutdown() override;

    IRHISwapchain* CreateSwapchain(uint32_t width, uint32_t height) override;
    void DestroySwapchain(IRHISwapchain* swapchain) override;

    IRHICommandBuffer* CreateCommandBuffer() override;
    void DestroyCommandBuffer(IRHICommandBuffer* cmd) override;

    IRHIBuffer* CreateBuffer(const RHIBufferDesc& desc) override;
    void DestroyBuffer(IRHIBuffer* buffer) override;

    IRHITexture* CreateTexture(const RHITextureDesc& desc) override;
    void DestroyTexture(IRHITexture* texture) override;

    IRHIShader* CreateShader(RHIShaderStage stage, const uint32_t* spirvCode, size_t codeSizeWords) override;
    void DestroyShader(IRHIShader* shader) override;

    IRHIRenderPass* CreateRenderPass(const RHIRenderPassDesc& desc) override;
    void DestroyRenderPass(IRHIRenderPass* renderPass) override;

    IRHIPipeline* CreatePipeline(const RHIPipelineDesc& desc, IRHIRenderPass* renderPass) override;
    void DestroyPipeline(IRHIPipeline* pipeline) override;

    IRHIDescriptorSetLayout* CreateDescriptorSetLayout(const RHIDescriptorSetLayoutDesc& desc) override;
    void DestroyDescriptorSetLayout(IRHIDescriptorSetLayout* layout) override;

    IRHIDescriptorSet* CreateDescriptorSet(IRHIDescriptorSetLayout* layout) override;
    void DestroyDescriptorSet(IRHIDescriptorSet* set) override;

    IRHIFence* CreateFence(bool signaled = false) override;
    void DestroyFence(IRHIFence* fence) override;

    IRHISemaphore* CreateSemaphore() override;
    void DestroySemaphore(IRHISemaphore* semaphore) override;

    IRHISampler* CreateSampler(const RHISamplerDesc& desc) override;
    void DestroySampler(IRHISampler* sampler) override;

    void Submit(IRHICommandBuffer* cmd, IRHISemaphore* waitSemaphore = nullptr,
                IRHISemaphore* signalSemaphore = nullptr, IRHIFence* fence = nullptr) override;

    void Present(IRHISwapchain* swapchain, uint32_t imageIndex, IRHISemaphore* waitSemaphore = nullptr) override;

    void WaitIdle() override;

    uint32_t AcquireNextImage(IRHISwapchain* swapchain, IRHISemaphore* signalSemaphore) override;

    void CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset = 0, size_t dstOffset = 0) override;

    // GL-specific
    void* GetNativeWindow() const { return m_NativeWindow; }
    uint32_t GetWidth() const { return m_Width; }
    uint32_t GetHeight() const { return m_Height; }

  private:
    void* m_NativeWindow;
    uint32_t m_Width, m_Height;
    SDL_GLContext m_GLContext = nullptr;
    uint32_t m_FrameIndex = 0;
};

} // namespace edge::rhi::opengl