#include "VulkanDevice.h"
#include "VulkanBuffer.h"
#include "VulkanCommandBuffer.h"
#include "VulkanDescriptorSet.h"
#include "VulkanFence.h"
#include "VulkanPipeline.h"
#include "VulkanRenderPass.h"
#include "VulkanSemaphore.h"
#include "VulkanShader.h"
#include "VulkanSwapchain.h"
#include "VulkanTexture.h"
#include "core/Log.h"
#include "rhi/IRHIDevice.h"
#include <SDL3/SDL_vulkan.h>
#include <algorithm>

namespace edge::rhi::vulkan {

namespace {

const char* s_ValidationLayers[] = {"VK_LAYER_KHRONOS_validation"};
const char* s_DeviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

bool CheckValidationLayerSupport() {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    for (const char* layerName : s_ValidationLayers) {
        bool found = false;
        for (const auto& layer : availableLayers) {
            if (strcmp(layerName, layer.layerName) == 0) {
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return true;
}

VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                                             VkDebugUtilsMessageTypeFlagsEXT,
                                             const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void*) {
    if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        EDGE_LOG_ERROR(pCallbackData->pMessage);
    } else {
        EDGE_LOG_DEBUG(pCallbackData->pMessage);
    }
    return VK_FALSE;
}

} // namespace

VulkanDevice::VulkanDevice(void* nativeWindow, uint32_t width, uint32_t height)
    : m_NativeWindow(nativeWindow), m_Width(width), m_Height(height) {}

VulkanDevice::~VulkanDevice() {
    Shutdown();
}

bool VulkanDevice::Initialize() {
    if (!CreateInstance()) return false;
    if (!SetupDebugMessenger()) return false;
    if (!CreateSurface()) return false;
    if (!PickPhysicalDevice()) return false;
    if (!CreateLogicalDevice()) return false;
    if (!CreateCommandPool()) return false;
    if (!CreateDescriptorPool()) return false;
    EDGE_LOG_INFO("Vulkan device initialized successfully.");
    return true;
}

void VulkanDevice::Shutdown() {
    if (m_Device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_Device);
        vkDestroyDescriptorPool(m_Device, m_DescriptorPool, nullptr);
        vkDestroyCommandPool(m_Device, m_CommandPool, nullptr);
        vkDestroyDevice(m_Device, nullptr);
    }
    if (m_DebugMessenger != VK_NULL_HANDLE) {
        auto func =
            (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_Instance, "vkDestroyDebugUtilsMessengerEXT");
        if (func) func(m_Instance, m_DebugMessenger, nullptr);
    }
    if (m_Surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);
    if (m_Instance != VK_NULL_HANDLE) vkDestroyInstance(m_Instance, nullptr);
    EDGE_LOG_INFO("Vulkan device shutdown.");
}

bool VulkanDevice::CreateInstance() {
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "EDGE";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "Extreme Digital Game Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_2;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    std::vector<const char*> extensions;
    uint32_t sdlCount = 0;
    const char* const* sdlExts = SDL_Vulkan_GetInstanceExtensions(&sdlCount);
    for (size_t i = 0; i < static_cast<size_t>(sdlCount); i++)
        extensions.push_back(sdlExts[i]);
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();

    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
    if (CheckValidationLayerSupport()) {
        createInfo.enabledLayerCount = 1;
        createInfo.ppEnabledLayerNames = s_ValidationLayers;
        debugCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        debugCreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                                          VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                          VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        debugCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                      VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                      VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        debugCreateInfo.pfnUserCallback = DebugCallback;
        createInfo.pNext = &debugCreateInfo;
    } else {
        EDGE_LOG_WARN("Vulkan validation layers not available.");
        createInfo.enabledLayerCount = 0;
    }

    if (vkCreateInstance(&createInfo, nullptr, &m_Instance) != VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to create Vulkan instance.");
        return false;
    }
    return true;
}

bool VulkanDevice::SetupDebugMessenger() {
    VkDebugUtilsMessengerCreateInfoEXT createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = DebugCallback;

    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_Instance, "vkCreateDebugUtilsMessengerEXT");
    if (func) return func(m_Instance, &createInfo, nullptr, &m_DebugMessenger) == VK_SUCCESS;
    return false;
}

bool VulkanDevice::CreateSurface() {
    SDL_Window* window = static_cast<SDL_Window*>(m_NativeWindow);
    if (!SDL_Vulkan_CreateSurface(window, m_Instance, nullptr, &m_Surface)) {
        EDGE_LOG_ERROR("Failed to create Vulkan surface.");
        return false;
    }
    return true;
}

bool VulkanDevice::PickPhysicalDevice() {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(m_Instance, &deviceCount, nullptr);
    if (deviceCount == 0) {
        EDGE_LOG_ERROR("No Vulkan GPUs found.");
        return false;
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(m_Instance, &deviceCount, devices.data());

    for (const auto& device : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);

        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

        int graphicsFamily = -1, presentFamily = -1;
        for (uint32_t i = 0; i < queueFamilyCount; i++) {
            if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) graphicsFamily = i;
            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_Surface, &presentSupport);
            if (presentSupport) presentFamily = i;
        }

        if (graphicsFamily >= 0 && presentFamily >= 0) {
            m_PhysicalDevice = device;
            m_GraphicsQueueFamily = graphicsFamily;
            m_PresentQueueFamily = presentFamily;
            if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) break;
        }
    }

    if (m_PhysicalDevice == VK_NULL_HANDLE) {
        EDGE_LOG_ERROR("No suitable GPU found.");
        return false;
    }
    return true;
}

bool VulkanDevice::CreateLogicalDevice() {
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    std::set<uint32_t> uniqueQueueFamilies = {m_GraphicsQueueFamily, m_PresentQueueFamily};

    float queuePriority = 1.0f;
    for (uint32_t queueFamily : uniqueQueueFamilies) {
        VkDeviceQueueCreateInfo queueCreateInfo{};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = queueFamily;
        queueCreateInfo.queueCount = 1;
        queueCreateInfo.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(queueCreateInfo);
    }

    VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeatures{};
    dynamicRenderingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
    dynamicRenderingFeatures.dynamicRendering = VK_TRUE;

    VkPhysicalDeviceFeatures deviceFeatures{};
    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pNext = &dynamicRenderingFeatures;
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.pEnabledFeatures = &deviceFeatures;

    std::vector<const char*> enabledExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME,
                                                  VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME};
    createInfo.enabledExtensionCount = static_cast<uint32_t>(enabledExtensions.size());
    createInfo.ppEnabledExtensionNames = enabledExtensions.data();

    if (vkCreateDevice(m_PhysicalDevice, &createInfo, nullptr, &m_Device) != VK_SUCCESS) {
        EDGE_LOG_ERROR("Failed to create logical device.");
        return false;
    }

    vkGetDeviceQueue(m_Device, m_GraphicsQueueFamily, 0, &m_GraphicsQueue);
    m_PresentQueue = (m_PresentQueueFamily == m_GraphicsQueueFamily) ? m_GraphicsQueue : VK_NULL_HANDLE;
    if (m_PresentQueue == VK_NULL_HANDLE) vkGetDeviceQueue(m_Device, m_PresentQueueFamily, 0, &m_PresentQueue);
    return true;
}

bool VulkanDevice::CreateCommandPool() {
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = m_GraphicsQueueFamily;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    return vkCreateCommandPool(m_Device, &poolInfo, nullptr, &m_CommandPool) == VK_SUCCESS;
}

bool VulkanDevice::CreateDescriptorPool() {
    VkDescriptorPoolSize poolSizes[] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 100},
                                        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 100}};
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 2;
    poolInfo.pPoolSizes = poolSizes;
    poolInfo.maxSets = 100;
    return vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &m_DescriptorPool) == VK_SUCCESS;
}

// Resource creation stubs
IRHISwapchain* VulkanDevice::CreateSwapchain(uint32_t width, uint32_t height) {
    auto swapchain = new VulkanSwapchain(this, width, height);
    if (!swapchain->Initialize()) {
        delete swapchain;
        return nullptr;
    }
    return swapchain;
}
void VulkanDevice::DestroySwapchain(IRHISwapchain* swapchain) {
    if (swapchain) {
        static_cast<VulkanSwapchain*>(swapchain)->Shutdown();
        delete swapchain;
    }
}

IRHICommandBuffer* VulkanDevice::CreateCommandBuffer() {
    auto cmd = new VulkanCommandBuffer(this);
    if (!cmd->Initialize()) {
        delete cmd;
        return nullptr;
    }
    return cmd;
}
void VulkanDevice::DestroyCommandBuffer(IRHICommandBuffer* cmd) {
    if (cmd) {
        static_cast<VulkanCommandBuffer*>(cmd)->Shutdown();
        delete cmd;
    }
}

IRHIBuffer* VulkanDevice::CreateBuffer(const RHIBufferDesc& desc) {
    auto buffer = new VulkanBuffer(this, desc);
    if (!buffer->Initialize()) {
        delete buffer;
        return nullptr;
    }
    return buffer;
}
void VulkanDevice::DestroyBuffer(IRHIBuffer* buffer) {
    if (buffer) {
        static_cast<VulkanBuffer*>(buffer)->Shutdown();
        delete buffer;
    }
}

IRHITexture* VulkanDevice::CreateTexture(const RHITextureDesc& desc) {
    auto texture = new VulkanTexture(this, desc);
    if (!texture->Initialize()) {
        delete texture;
        return nullptr;
    }
    return texture;
}
void VulkanDevice::DestroyTexture(IRHITexture* texture) {
    if (texture) {
        static_cast<VulkanTexture*>(texture)->Shutdown();
        delete texture;
    }
}

IRHISampler* VulkanDevice::CreateSampler(const RHISamplerDesc& desc) {
    auto sampler = new VulkanSampler(this, desc);
    if (!sampler->Initialize()) {
        delete sampler;
        return nullptr;
    }
    return sampler;
}
void VulkanDevice::DestroySampler(IRHISampler* sampler) {
    if (sampler) {
        static_cast<VulkanSampler*>(sampler)->Shutdown();
        delete sampler;
    }
}

IRHIShader* VulkanDevice::CreateShader(RHIShaderStage stage, const uint32_t* code, size_t codeSizeWords) {
    auto shader = new VulkanShader(this, stage, code, codeSizeWords);
    if (!shader->Initialize()) {
        delete shader;
        return nullptr;
    }
    return shader;
}
void VulkanDevice::DestroyShader(IRHIShader* shader) {
    if (shader) {
        static_cast<VulkanShader*>(shader)->Shutdown();
        delete shader;
    }
}

IRHIRenderPass* VulkanDevice::CreateRenderPass(const RHIRenderPassDesc& desc) {
    auto rp = new VulkanRenderPass(this, desc);
    if (!rp->Initialize()) {
        delete rp;
        return nullptr;
    }
    return rp;
}
void VulkanDevice::DestroyRenderPass(IRHIRenderPass* rp) {
    if (rp) {
        static_cast<VulkanRenderPass*>(rp)->Shutdown();
        delete rp;
    }
}

IRHIPipeline* VulkanDevice::CreatePipeline(const RHIPipelineDesc& desc, IRHIRenderPass* renderPass) {
    auto pipeline = new VulkanPipeline(this, desc, renderPass);
    if (!pipeline->Initialize()) {
        delete pipeline;
        return nullptr;
    }
    return pipeline;
}
void VulkanDevice::DestroyPipeline(IRHIPipeline* pipeline) {
    if (pipeline) {
        static_cast<VulkanPipeline*>(pipeline)->Shutdown();
        delete pipeline;
    }
}

IRHIDescriptorSetLayout* VulkanDevice::CreateDescriptorSetLayout(const RHIDescriptorSetLayoutDesc& desc) {
    auto layout = new VulkanDescriptorSetLayout(this, desc);
    if (!layout->Initialize()) {
        delete layout;
        return nullptr;
    }
    return layout;
}
void VulkanDevice::DestroyDescriptorSetLayout(IRHIDescriptorSetLayout* layout) {
    if (layout) {
        static_cast<VulkanDescriptorSetLayout*>(layout)->Shutdown();
        delete layout;
    }
}

IRHIDescriptorSet* VulkanDevice::CreateDescriptorSet(IRHIDescriptorSetLayout* layout) {
    return new VulkanDescriptorSet(this, static_cast<VulkanDescriptorSetLayout*>(layout));
}
void VulkanDevice::DestroyDescriptorSet(IRHIDescriptorSet* set) {
    delete static_cast<VulkanDescriptorSet*>(set);
}

IRHIFence* VulkanDevice::CreateFence(bool signaled) {
    return new VulkanFence(this, signaled);
}
void VulkanDevice::DestroyFence(IRHIFence* fence) {
    if (fence) {
        static_cast<VulkanFence*>(fence)->Shutdown();
        delete fence;
    }
}

IRHISemaphore* VulkanDevice::CreateSemaphore() {
    return new VulkanSemaphore(this);
}
void VulkanDevice::DestroySemaphore(IRHISemaphore* sem) {
    if (sem) {
        static_cast<VulkanSemaphore*>(sem)->Shutdown();
        delete sem;
    }
}

void VulkanDevice::Submit(IRHICommandBuffer* cmd, IRHISemaphore* waitSemaphore, IRHISemaphore* signalSemaphore,
                          IRHIFence* fence) {
    VkCommandBuffer vkCmd = static_cast<VulkanCommandBuffer*>(cmd)->GetVkCommandBuffer();
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSemaphore waitSem =
        waitSemaphore ? static_cast<VulkanSemaphore*>(waitSemaphore)->GetVkSemaphore() : VK_NULL_HANDLE;
    VkSemaphore signalSem =
        signalSemaphore ? static_cast<VulkanSemaphore*>(signalSemaphore)->GetVkSemaphore() : VK_NULL_HANDLE;
    VkFence vkFence = fence ? static_cast<VulkanFence*>(fence)->GetVkFence() : VK_NULL_HANDLE;

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    if (waitSem != VK_NULL_HANDLE) {
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &waitSem;
        submitInfo.pWaitDstStageMask = &waitStage;
    }
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &vkCmd;
    if (signalSem != VK_NULL_HANDLE) {
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &signalSem;
    }
    vkQueueSubmit(m_GraphicsQueue, 1, &submitInfo, vkFence);
}

void VulkanDevice::Present(IRHISwapchain* swapchain, uint32_t imageIndex, IRHISemaphore* waitSemaphore) {
    VkSwapchainKHR vkSwap = static_cast<VulkanSwapchain*>(swapchain)->GetVkSwapchain();
    VkSemaphore waitSem =
        waitSemaphore ? static_cast<VulkanSemaphore*>(waitSemaphore)->GetVkSemaphore() : VK_NULL_HANDLE;

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    if (waitSem != VK_NULL_HANDLE) {
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &waitSem;
    }
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &vkSwap;
    presentInfo.pImageIndices = &imageIndex;
    vkQueuePresentKHR(m_PresentQueue, &presentInfo);
}

void VulkanDevice::WaitIdle() {
    vkDeviceWaitIdle(m_Device);
}

uint32_t VulkanDevice::AcquireNextImage(IRHISwapchain* swapchain, IRHISemaphore* signalSemaphore) {
    VkSwapchainKHR vkSwap = static_cast<VulkanSwapchain*>(swapchain)->GetVkSwapchain();
    VkSemaphore sem =
        signalSemaphore ? static_cast<VulkanSemaphore*>(signalSemaphore)->GetVkSemaphore() : VK_NULL_HANDLE;
    uint32_t imageIndex;
    vkAcquireNextImageKHR(m_Device, vkSwap, UINT64_MAX, sem, VK_NULL_HANDLE, &imageIndex);
    return imageIndex;
}

void VulkanDevice::CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset, size_t dstOffset) {
    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = srcOffset;
    copyRegion.dstOffset = dstOffset;
    copyRegion.size = size;

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = m_CommandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(m_Device, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    vkCmdCopyBuffer(commandBuffer, static_cast<VulkanBuffer*>(src)->GetVkBuffer(),
                    static_cast<VulkanBuffer*>(dst)->GetVkBuffer(), 1, &copyRegion);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    vkQueueSubmit(m_GraphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_GraphicsQueue);
    vkFreeCommandBuffers(m_Device, m_CommandPool, 1, &commandBuffer);
}

} // namespace edge::rhi::vulkan

namespace edge::rhi {

// Factory
std::unique_ptr<IRHIDevice> IRHIDevice::Create(void* nativeWindow, uint32_t width, uint32_t height) {
    return std::make_unique<vulkan::VulkanDevice>(nativeWindow, width, height);
}

} // namespace edge::rhi