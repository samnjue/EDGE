#pragma once
#include "rhi/IRHISwapchain.h"
#include "VulkanDevice.h"
#include "VulkanRenderPass.h"
#include <vector>
#include <vulkan/vulkan.h>

namespace edge::rhi::vulkan {

class VulkanRenderPass;

class VulkanSwapchain : public IRHISwapchain {
  public:
    VulkanSwapchain(VulkanDevice* device, uint32_t width, uint32_t height);
    ~VulkanSwapchain() override;

    bool Initialize();
    void Shutdown();

    uint32_t GetImageCount() const override { return static_cast<uint32_t>(m_ImageViews.size()); }
    uint32_t GetWidth() const override { return m_Extent.width; }
    uint32_t GetHeight() const override { return m_Extent.height; }
    void Resize(uint32_t width, uint32_t height) override;

    VkSwapchainKHR GetVkSwapchain() const { return m_Swapchain; }
    VkFramebuffer GetFramebuffer(uint32_t index) const { return m_Framebuffers[index]; }
    edge::rhi::IRHIRenderPass* GetRenderPass() const override { return m_RHI_RenderPass; }
    VkRenderPass GetRawVkRenderPass() const { return m_RenderPass; }

  private:
    VulkanDevice* m_Device;
    VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
    VkSurfaceKHR m_Surface;
    VkRenderPass m_RenderPass = VK_NULL_HANDLE;
    VulkanRenderPass* m_RHI_RenderPass = nullptr;
    std::vector<VkImage> m_Images;
    std::vector<VkImageView> m_ImageViews;
    std::vector<VkFramebuffer> m_Framebuffers;
    VkExtent2D m_Extent{};
    VkSurfaceFormatKHR m_SurfaceFormat{};
    VkPresentModeKHR m_PresentMode = VK_PRESENT_MODE_FIFO_KHR;
    VkImage m_DepthImage = VK_NULL_HANDLE;
    VkDeviceMemory m_DepthMemory = VK_NULL_HANDLE;
    VkImageView m_DepthView = VK_NULL_HANDLE;

    bool CreateSwapchain(uint32_t width, uint32_t height);
    bool CreateImageViews();
    bool CreateRenderPass();
    bool CreateFramebuffers();
    void Cleanup();
    void CreateDepthResources();
    void DestroyDepthResources();
    uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
};

} // namespace edge::rhi::vulkan