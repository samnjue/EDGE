#pragma once

#ifdef _WIN32
#undef CreateSemaphore
#endif

#include "RHITypes.h"
#include "IRHISampler.h"
#include <memory>

namespace edge::rhi {

class IRHISwapchain;
class IRHICommandBuffer;
class IRHIBuffer;
class IRHITexture;
class IRHIPipeline;
class IRHIRenderPass;
class IRHIShader;
class IRHIDescriptorSetLayout;
class IRHIDescriptorSet;
class IRHIFence;
class IRHISemaphore;
class IRHISampler;

class IRHIDevice {
  public:
    virtual ~IRHIDevice() = default;

    // Creates the Vulkan backend
    static std::unique_ptr<IRHIDevice> Create(void* nativeWindow, uint32_t width, uint32_t height);

    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;

    virtual IRHISwapchain* CreateSwapchain(uint32_t width, uint32_t height) = 0;
    virtual void DestroySwapchain(IRHISwapchain* swapchain) = 0;

    virtual IRHICommandBuffer* CreateCommandBuffer() = 0;
    virtual void DestroyCommandBuffer(IRHICommandBuffer* cmd) = 0;

    virtual IRHIBuffer* CreateBuffer(const RHIBufferDesc& desc) = 0;
    virtual void DestroyBuffer(IRHIBuffer* buffer) = 0;

    virtual IRHITexture* CreateTexture(const RHITextureDesc& desc) = 0;
    virtual void DestroyTexture(IRHITexture* texture) = 0;

    virtual IRHIShader* CreateShader(RHIShaderStage stage, const uint32_t* spirvCode, size_t codeSizeWords) = 0;
    virtual void DestroyShader(IRHIShader* shader) = 0;

    virtual IRHIRenderPass* CreateRenderPass(const RHIRenderPassDesc& desc) = 0;
    virtual void DestroyRenderPass(IRHIRenderPass* renderPass) = 0;

    virtual IRHIPipeline* CreatePipeline(const RHIPipelineDesc& desc, IRHIRenderPass* renderPass) = 0;
    virtual void DestroyPipeline(IRHIPipeline* pipeline) = 0;

    virtual IRHIDescriptorSetLayout* CreateDescriptorSetLayout(const RHIDescriptorSetLayoutDesc& desc) = 0;
    virtual void DestroyDescriptorSetLayout(IRHIDescriptorSetLayout* layout) = 0;
    virtual IRHIDescriptorSet* CreateDescriptorSet(IRHIDescriptorSetLayout* layout) = 0;
    virtual void DestroyDescriptorSet(IRHIDescriptorSet* set) = 0;

    virtual IRHIFence* CreateFence(bool signaled = false) = 0;
    virtual void DestroyFence(IRHIFence* fence) = 0;
    virtual IRHISemaphore* CreateSemaphore() = 0;
    virtual void DestroySemaphore(IRHISemaphore* semaphore) = 0;

    virtual void Submit(IRHICommandBuffer* cmd, IRHISemaphore* waitSemaphore = nullptr,
                        IRHISemaphore* signalSemaphore = nullptr, IRHIFence* fence = nullptr) = 0;
    virtual void Present(IRHISwapchain* swapchain, uint32_t imageIndex, IRHISemaphore* waitSemaphore = nullptr) = 0;
    virtual void WaitIdle() = 0;

    virtual uint32_t AcquireNextImage(IRHISwapchain* swapchain, IRHISemaphore* signalSemaphore) = 0;
    virtual void CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset = 0,
                            size_t dstOffset = 0) = 0;

    virtual IRHISampler* CreateSampler(const RHISamplerDesc& desc) = 0;
    virtual void DestroySampler(IRHISampler* sampler) = 0;
};

} // namespace edge::rhi