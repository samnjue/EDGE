#include "Core.h"
#include "core/IPlatform.h"
#include "core/Log.h"
#include "math/Vec2.h"
#include "math/Vec3.h"
#include "math/Vec4.h"
#include "rhi/IRHIBuffer.h"
#include "rhi/IRHICommandBuffer.h"
#include "rhi/IRHIDescriptorSet.h"
#include "rhi/IRHIDevice.h"
#include "rhi/IRHIFence.h"
#include "rhi/IRHIPipeline.h"
#include "rhi/IRHISampler.h"
#include "rhi/IRHISwapchain.h"
#include "rhi/IRHITexture.h"

#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace edge {

static std::vector<uint32_t> LoadSPVFile(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        EDGE_LOG_ERROR(("Failed to open shader file: " + filepath).c_str());
        return {};
    }

    size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));

    file.seekg(0);
    file.read(reinterpret_cast<char*>(buffer.data()), fileSize);
    file.close();

    return buffer;
}

static std::vector<uint32_t> LoadTextShaderFile(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        EDGE_LOG_ERROR(("Failed to open text shader file: " + filepath).c_str());
        return {};
    }

    size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<uint32_t> buffer((fileSize + sizeof(uint32_t)) / sizeof(uint32_t), 0);

    file.seekg(0);
    file.read(reinterpret_cast<char*>(buffer.data()), fileSize);
    file.close();

    return buffer;
}

static IPlatform* s_Platform = nullptr;
static rhi::IRHIDevice* s_Device = nullptr;

bool InitializeEDGE() {
    Log::Init();

    s_Platform = IPlatform::Create().release();
    if (!s_Platform->Initialize()) {
        EDGE_LOG_ERROR("Failed to initialize platform.");
        return false;
    }

    return true;
}

void Run() {
    if (!s_Platform->CreateWindow("EDGE", 1280, 720)) {
        EDGE_LOG_ERROR("Failed to create window.");
        return;
    }

    s_Device = rhi::IRHIDevice::Create(s_Platform->GetNativeWindowHandle(), 1280, 720).release();
    if (!s_Device->Initialize()) {
        EDGE_LOG_ERROR("Failed to initialize RHI device.");
        return;
    }

    auto swapchain = s_Device->CreateSwapchain(1280, 720);
    auto cmd = s_Device->CreateCommandBuffer();

    struct Vertex {
        edge::math::Vec3 pos;
        edge::math::Vec2 uv;
    };

    static const Vertex vertices[] = {{{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f}},
                                      {{0.5f, -0.5f, 0.0f}, {1.0f, 0.0f}},
                                      {{0.5f, 0.5f, 0.0f}, {1.0f, 1.0f}},
                                      {{-0.5f, 0.5f, 0.0f}, {0.0f, 1.0f}}};

    static const uint16_t indices[] = {0, 1, 2, 0, 2, 3};

    // Vertex Buffer Configuration
    size_t vbSize = sizeof(vertices);
    auto stagingVB = s_Device->CreateBuffer({vbSize, rhi::RHIBufferUsage::TransferSrc, true});
    auto vertexBuffer =
        s_Device->CreateBuffer({vbSize, rhi::RHIBufferUsage::Vertex | rhi::RHIBufferUsage::TransferDst, false});

    void* vbMapped = stagingVB->Map();
    std::memcpy(vbMapped, vertices, vbSize);
    stagingVB->Unmap();
    s_Device->CopyBuffer(stagingVB, vertexBuffer, vbSize);

    // Index Buffer Configuration
    size_t ibSize = sizeof(indices);
    auto stagingIB = s_Device->CreateBuffer({ibSize, rhi::RHIBufferUsage::TransferSrc, true});
    auto indexBuffer =
        s_Device->CreateBuffer({ibSize, rhi::RHIBufferUsage::Index | rhi::RHIBufferUsage::TransferDst, false});

    void* ibMapped = stagingIB->Map();
    std::memcpy(ibMapped, indices, ibSize);
    stagingIB->Unmap();
    s_Device->CopyBuffer(stagingIB, indexBuffer, ibSize);

    // Texture Setup
    uint32_t pixels[] = {0xFFFFFFFF, 0xFF000000, 0xFF000000, 0xFFFFFFFF};

    rhi::RHITextureDesc texDesc{};
    texDesc.width = 2;
    texDesc.height = 2;
    texDesc.depth = 1;
    texDesc.mipLevels = 1;
    texDesc.format = rhi::RHIFormat::R8G8B8A8_UNORM;
    texDesc.usage = rhi::RHITextureUsage::Sampled | rhi::RHITextureUsage::TransferDst;
    auto texture = s_Device->CreateTexture(texDesc);

    auto stagingTex = s_Device->CreateBuffer({sizeof(pixels), rhi::RHIBufferUsage::TransferSrc, true});
    void* texMapped = stagingTex->Map();
    std::memcpy(texMapped, pixels, sizeof(pixels));
    stagingTex->Unmap();

    cmd->Begin();
    cmd->CopyBufferToTexture(stagingTex, texture, 2, 2);
    cmd->End();
    s_Device->Submit(cmd, nullptr, nullptr, nullptr);
    s_Device->WaitIdle();

    rhi::RHISamplerDesc samplerDesc{};
    samplerDesc.minFilter = rhi::RHIFilter::Linear;
    samplerDesc.magFilter = rhi::RHIFilter::Linear;
    auto sampler = s_Device->CreateSampler(samplerDesc);

    // Descriptor Resource Binding layout
    auto layoutDesc = rhi::RHIDescriptorSetLayoutDesc{};
    layoutDesc.bindingCount = 1;
    layoutDesc.bindings[0].binding = 0;
    layoutDesc.bindings[0].type = rhi::RHIDescriptorType::CombinedImageSampler;
    layoutDesc.bindings[0].count = 1;
    layoutDesc.bindings[0].stages = rhi::RHIShaderStage::Fragment;
    auto descLayout = s_Device->CreateDescriptorSetLayout(layoutDesc);
    auto descSet = s_Device->CreateDescriptorSet(descLayout);
    descSet->UpdateTexture(0, texture, sampler);

    // Loading Shaders
    std::vector<uint32_t> vertCode;
    std::vector<uint32_t> fragCode;

#ifdef EDGE_RHI_VULKAN
    vertCode = LoadSPVFile("C:\\Users\\njue\\Documents\\extreme digital\\game\\shaders\\textured.vert.spv");
    fragCode = LoadSPVFile("C:\\Users\\njue\\Documents\\extreme digital\\game\\shaders\\textured.frag.spv");
#else
    vertCode = LoadTextShaderFile("C:\\Users\\njue\\Documents\\extreme digital\\game\\shaders\\textured.vert");
    fragCode = LoadTextShaderFile("C:\\Users\\njue\\Documents\\extreme digital\\game\\shaders\\textured.frag");
#endif

    if (vertCode.empty() || fragCode.empty()) {
        EDGE_LOG_ERROR("Failed to build graphics pipeline: Shader source buffers are empty.");
        return;
    }

    auto vertShader = s_Device->CreateShader(rhi::RHIShaderStage::Vertex, vertCode.data(), vertCode.size());
    auto fragShader = s_Device->CreateShader(rhi::RHIShaderStage::Fragment, fragCode.data(), fragCode.size());

    // Pipeline State Configuration
    rhi::RHIPipelineDesc pipelineDesc{};
    pipelineDesc.vertexShader = vertShader;
    pipelineDesc.fragmentShader = fragShader;

    pipelineDesc.vertexLayout.bindingCount = 1;
    pipelineDesc.vertexLayout.bindings[0] = {0, sizeof(Vertex), false};
    pipelineDesc.vertexLayout.attributeCount = 2;
    pipelineDesc.vertexLayout.attributes[0] = {0, rhi::RHIFormat::R32G32B32_FLOAT, offsetof(Vertex, pos)};
    pipelineDesc.vertexLayout.attributes[1] = {1, rhi::RHIFormat::R32G32_FLOAT, offsetof(Vertex, uv)};
    pipelineDesc.blend.attachmentCount = 1;
    pipelineDesc.raster.cullMode = rhi::RHICullMode::Back;

    // Direct configuration matching layout
    pipelineDesc.colorFormats[0] = rhi::RHIFormat::B8G8R8A8_UNORM;
    pipelineDesc.colorAttachmentCount = 1;

    pipelineDesc.descriptorSetLayoutCount = 1;
    pipelineDesc.descriptorSetLayouts[0] = descLayout;

    pipelineDesc.depthStencil.depthTest = true;
    pipelineDesc.depthStencil.depthWrite = true;
    pipelineDesc.depthFormat = rhi::RHIFormat::D24_UNORM_S8_UINT;

    auto pipeline = s_Device->CreatePipeline(pipelineDesc, swapchain->GetRenderPass());

    // Core Sync primitives
    auto imageAvailableSem = s_Device->CreateSemaphore();
    auto renderFinishedSem = s_Device->CreateSemaphore();
    auto inFlightFence = s_Device->CreateFence(true);

    bool running = true;
    Event event;

    // High-resolution performance metrics counters
    double lastTime = s_Platform->GetTime();
    uint32_t frameCount = 0;
    double fpsTimer = 0.0;

    while (running) {
        double currentTime = s_Platform->GetTime();
        double deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        s_Platform->PumpEvents();
        while (s_Platform->PollEvent(event)) {
            if (event.type == EventType::WindowClose) { running = false; }
        }

        // Framework profiling metrics
        frameCount++;
        fpsTimer += deltaTime;
        if (fpsTimer >= 1.0) {
            EDGE_LOG_INFO(
                ("FPS: " + std::to_string(frameCount) + " | Frame time: " + std::to_string(deltaTime * 1000.0) + "ms")
                    .c_str());
            frameCount = 0;
            fpsTimer = 0.0;
        }

        if (inFlightFence) inFlightFence->Wait();
        if (inFlightFence) inFlightFence->Reset();

        uint32_t imageIndex = s_Device->AcquireNextImage(swapchain, imageAvailableSem);

        // Graphics pass encoding stage
        cmd->Begin();
        cmd->BeginRenderPass(nullptr, swapchain, imageIndex, math::Vec4(0.0f, 0.0f, 0.0f, 1.0f));
        cmd->BindPipeline(pipeline);
        cmd->SetViewport(0, 0, 1280, 720, 0.0f, 1.0f);
        cmd->SetScissor(0, 0, 1280, 720);

        rhi::IRHIBuffer* buffers[] = {vertexBuffer};
        size_t offsets[] = {0};
        cmd->BindVertexBuffers(0, 1, buffers, offsets);
        cmd->BindIndexBuffer(indexBuffer, rhi::RHIFormat::R16_UINT, 0);
        cmd->BindDescriptorSet(pipeline, 0, descSet);

        cmd->DrawIndexed(6, 0, 0);

        cmd->EndRenderPass();
        cmd->End();

        s_Device->Submit(cmd, imageAvailableSem, renderFinishedSem, inFlightFence);
        s_Device->Present(swapchain, imageIndex, renderFinishedSem);
    }

    s_Device->WaitIdle();

    // Resource tear down logic
    if (inFlightFence) s_Device->DestroyFence(inFlightFence);
    if (renderFinishedSem) s_Device->DestroySemaphore(renderFinishedSem);
    if (imageAvailableSem) s_Device->DestroySemaphore(imageAvailableSem);

    s_Device->DestroyDescriptorSet(descSet);
    s_Device->DestroyDescriptorSetLayout(descLayout);
    s_Device->DestroySampler(sampler);
    s_Device->DestroyTexture(texture);
    s_Device->DestroyBuffer(stagingTex);

    s_Device->DestroyPipeline(pipeline);
    s_Device->DestroyBuffer(indexBuffer);
    s_Device->DestroyBuffer(vertexBuffer);
    s_Device->DestroyBuffer(stagingIB);
    s_Device->DestroyBuffer(stagingVB);
    s_Device->DestroyCommandBuffer(cmd);
    s_Device->DestroySwapchain(swapchain);

    s_Device->Shutdown();
    delete s_Device;
    s_Device = nullptr;

    s_Platform->Shutdown();
}

void ShutdownEDGE() {
    delete s_Platform;
    s_Platform = nullptr;
    Log::Shutdown();
}

} // namespace edge