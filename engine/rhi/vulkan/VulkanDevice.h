#pragma once
#include "rhi/IRHIDevice.h"
#include <set>
#include <vector>
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanTexture;
class VulkanSampler;

class VulkanDevice : public IRHIDevice {
  public:
    VulkanDevice(void* nativeWindow, uint32_t width, uint32_t height);
    ~VulkanDevice() override;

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

    IRHISampler* CreateSampler(const RHISamplerDesc& desc) override;
    void DestroySampler(IRHISampler* sampler) override;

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

    void Submit(IRHICommandBuffer* cmd, IRHISemaphore* waitSemaphore = nullptr,
                IRHISemaphore* signalSemaphore = nullptr, IRHIFence* fence = nullptr) override;
    void Present(IRHISwapchain* swapchain, uint32_t imageIndex, IRHISemaphore* waitSemaphore = nullptr) override;
    void WaitIdle() override;
    uint32_t AcquireNextImage(IRHISwapchain* swapchain, IRHISemaphore* signalSemaphore) override;
    void CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset = 0, size_t dstOffset = 0) override;

    VkDevice GetVkDevice() const { return m_Device; }
    VkPhysicalDevice GetPhysicalDevice() const { return m_PhysicalDevice; }
    VkQueue GetGraphicsQueue() const { return m_GraphicsQueue; }
    VkQueue GetPresentQueue() const { return m_PresentQueue; }
    uint32_t GetGraphicsQueueFamily() const { return m_GraphicsQueueFamily; }
    uint32_t GetPresentQueueFamily() const { return m_PresentQueueFamily; }
    VkCommandPool GetCommandPool() const { return m_CommandPool; }
    VkDescriptorPool GetDescriptorPool() const { return m_DescriptorPool; }

    uint32_t GetWidth() const { return m_Width; }
    uint32_t GetHeight() const { return m_Height; }
    VkSurfaceKHR GetVkSurface() const { return m_Surface; }

  private:
    void* m_NativeWindow;
    uint32_t m_Width, m_Height;

    VkInstance m_Instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
    VkDevice m_Device = VK_NULL_HANDLE;
    VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
    VkQueue m_PresentQueue = VK_NULL_HANDLE;
    uint32_t m_GraphicsQueueFamily = 0;
    uint32_t m_PresentQueueFamily = 0;
    VkCommandPool m_CommandPool = VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;

    bool CreateInstance();
    bool SetupDebugMessenger();
    bool CreateSurface();
    bool PickPhysicalDevice();
    bool CreateLogicalDevice();
    bool CreateCommandPool();
    bool CreateDescriptorPool();
};

} // namespace edge::rhi::vulkan