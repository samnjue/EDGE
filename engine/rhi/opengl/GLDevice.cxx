#include "GLDevice.h"
#include "GLBuffer.h"
#include "GLCommandBuffer.h"
#include "GLPipeline.h"
#include "GLShader.h"
#include "GLSwapchain.h"
#include "GLDescriptorSet.h"
#include "GLTexture.h"
#include "core/Log.h"
#include "rhi/IRHISampler.h"
#include <SDL3/SDL.h>
#include <cstring>
#include <string>
#include <glad/glad.h>

namespace edge::rhi::opengl {

class GLTexture;
class GLSampler;

GLDevice::GLDevice(void* nativeWindow, uint32_t width, uint32_t height)
    : m_NativeWindow(nativeWindow), m_Width(width), m_Height(height) {}

GLDevice::~GLDevice() {
    Shutdown();
}

bool GLDevice::Initialize() {
    SDL_Window* window = static_cast<SDL_Window*>(m_NativeWindow);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); 

    m_GLContext = SDL_GL_CreateContext(window);
    if (!m_GLContext) {
        EDGE_LOG_ERROR((std::string("Failed to create OpenGL context. SDL Error: ") + SDL_GetError()).c_str());
        return false;
    }

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        EDGE_LOG_ERROR("Failed to initialize GLAD function loader.");
        SDL_GL_DestroyContext(m_GLContext);
        m_GLContext = nullptr;
        return false;
    }

    EDGE_LOG_INFO("OpenGL device initialized successfully.");
    return true;
}

void GLDevice::Shutdown() {
    if (m_GLContext) {
        SDL_GL_DestroyContext(m_GLContext);
        m_GLContext = nullptr;
    }
    EDGE_LOG_INFO("OpenGL device shutdown.");
}

IRHISwapchain* GLDevice::CreateSwapchain(uint32_t width, uint32_t height) {
    return new GLSwapchain(this, width, height);
}
void GLDevice::DestroySwapchain(IRHISwapchain* swapchain) {
    delete static_cast<GLSwapchain*>(swapchain);
}

IRHICommandBuffer* GLDevice::CreateCommandBuffer() {
    return new GLCommandBuffer(this);
}
void GLDevice::DestroyCommandBuffer(IRHICommandBuffer* cmd) {
    delete static_cast<GLCommandBuffer*>(cmd);
}

IRHIBuffer* GLDevice::CreateBuffer(const RHIBufferDesc& desc) {
    auto buffer = new GLBuffer(this, desc);
    if (!buffer->Initialize()) {
        delete buffer;
        return nullptr;
    }
    return buffer;
}
void GLDevice::DestroyBuffer(IRHIBuffer* buffer) {
    if (buffer) {
        static_cast<GLBuffer*>(buffer)->Shutdown();
        delete buffer;
    }
}

IRHIShader* GLDevice::CreateShader(RHIShaderStage stage, const uint32_t* spirvCode, size_t codeSizeWords) {
    return new GLShader(this, stage, spirvCode, codeSizeWords);
}
void GLDevice::DestroyShader(IRHIShader* shader) {
    if (shader) {
        static_cast<GLShader*>(shader)->Shutdown();
        delete shader;
    }
}

IRHIRenderPass* GLDevice::CreateRenderPass(const RHIRenderPassDesc&) {
    return nullptr;
}
void GLDevice::DestroyRenderPass(IRHIRenderPass*) {}

IRHIPipeline* GLDevice::CreatePipeline(const RHIPipelineDesc& desc, IRHIRenderPass*) {
    auto pipeline = new GLPipeline(this, desc);
    if (!pipeline->Initialize()) {
        delete pipeline;
        return nullptr;
    }
    return pipeline;
}
void GLDevice::DestroyPipeline(IRHIPipeline* pipeline) {
    if (pipeline) {
        static_cast<GLPipeline*>(pipeline)->Shutdown();
        delete pipeline;
    }
}

IRHIDescriptorSetLayout* GLDevice::CreateDescriptorSetLayout(const RHIDescriptorSetLayoutDesc& desc) {
    return new GLDescriptorSetLayout(desc);
}
void GLDevice::DestroyDescriptorSetLayout(IRHIDescriptorSetLayout* layout) {
    delete static_cast<GLDescriptorSetLayout*>(layout);
}

IRHIDescriptorSet* GLDevice::CreateDescriptorSet(IRHIDescriptorSetLayout* layout) {
    return new GLDescriptorSet(static_cast<GLDescriptorSetLayout*>(layout));
}
void GLDevice::DestroyDescriptorSet(IRHIDescriptorSet* set) {
    delete static_cast<GLDescriptorSet*>(set);
}

IRHIFence* GLDevice::CreateFence(bool) {
    return nullptr; // Stub
}
void GLDevice::DestroyFence(IRHIFence*) {}

IRHISemaphore* GLDevice::CreateSemaphore() {
    return nullptr; // Stub
}
void GLDevice::DestroySemaphore(IRHISemaphore*) {}

IRHITexture* GLDevice::CreateTexture(const RHITextureDesc& desc) {
    auto texture = new GLTexture(desc);
    if (!texture->Initialize()) {
        delete texture;
        return nullptr;
    }
    return texture;
}
void GLDevice::DestroyTexture(IRHITexture* texture) {
    if (texture) {
        static_cast<GLTexture*>(texture)->Shutdown();
        delete texture;
    }
}

IRHISampler* GLDevice::CreateSampler(const RHISamplerDesc& desc) {
    auto sampler = new GLSampler(desc); 
    if (!sampler->Initialize()) {
        delete sampler;
        return nullptr;
    }
    return sampler;
}
void GLDevice::DestroySampler(IRHISampler* sampler) {
    if (sampler) {
        static_cast<GLSampler*>(sampler)->Shutdown();
        delete sampler;
    }
}

void GLDevice::Submit(IRHICommandBuffer* cmd, IRHISemaphore*, IRHISemaphore*, IRHIFence*) {
    // Commands execute as recorded, this would batch commands in prod
    static_cast<GLCommandBuffer*>(cmd)->Execute();
}

void GLDevice::Present(IRHISwapchain*, uint32_t, IRHISemaphore*) {
    SDL_Window* window = static_cast<SDL_Window*>(m_NativeWindow);
    SDL_GL_SwapWindow(window);
    m_FrameIndex++;
}

void GLDevice::WaitIdle() {
    glFinish();
}

uint32_t GLDevice::AcquireNextImage(IRHISwapchain*, IRHISemaphore*) {
    return m_FrameIndex % 2;
}

void GLDevice::CopyBuffer(IRHIBuffer* src, IRHIBuffer* dst, size_t size, size_t srcOffset, size_t dstOffset) {
    GLBuffer* glSrc = static_cast<GLBuffer*>(src);
    GLBuffer* glDst = static_cast<GLBuffer*>(dst);

    void* srcData = glSrc->Map();
    void* dstData = glDst->Map();

    memcpy(static_cast<uint8_t*>(dstData) + dstOffset, static_cast<uint8_t*>(srcData) + srcOffset, size);

    glSrc->Unmap();
    glDst->Unmap();
}

} // namespace edge::rhi::opengl

namespace edge::rhi {

std::unique_ptr<IRHIDevice> IRHIDevice::Create(void* nativeWindow, uint32_t width, uint32_t height) {
#ifdef EDGE_RHI_VULKAN
    return std::make_unique<vulkan::VulkanDevice>(nativeWindow, width, height);
#else
    return std::make_unique<opengl::GLDevice>(nativeWindow, width, height);
#endif
}

} // namespace edge::rhi