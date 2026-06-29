add_library(Engine)

if(MSVC)
    target_compile_options(Engine PRIVATE /W4 /wd4201)
    target_compile_options(Engine PRIVATE /arch:AVX2) 
else()
    target_compile_options(Engine PRIVATE -Wall -Wextra)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "(x86_64|AMD64|amd64|i386|i686)")
        target_compile_options(Engine PRIVATE -msse4.1)
    endif()
endif()

target_include_directories(Engine PUBLIC .)

target_compile_features(Engine PUBLIC cxx_std_20)

set(ENGINE_COMMON_SOURCES
    Core.cxx
    core/Log.cxx
    core/SDLPlatform.cxx
    core/FileSystem.cxx
    memory/LinearAllocator.cxx
    memory/PoolAllocator.cxx
    memory/StackAllocator.cxx
    memory/MemoryManager.cxx
    math/Vec4.cxx
    math/Mat4.cxx
    math/Vec3.cxx
    math/Vec2.cxx
    math/Quaternion.cxx
    math/Geometry.cxx
    math/Frustum.cxx
    math/Spline.cxx
    job/WorkStealingQueue.cxx
    job/JobSystem.cxx
)

set(ENGINE_COMMON_HEADERS
    Core.h
    core/Log.h
    core/Event.h
    core/IPlatform.h
    core/SDLPlatform.h
    core/FileSystem.h
    memory/IAllocator.h
    memory/LinearAllocator.h
    memory/PoolAllocator.h
    memory/StackAllocator.h
    memory/MemoryManager.h
    math/MathBase.h
    math/Vec4.h
    math/Vec3.h
    math/Mat4.h
    math/Vec2.h
    math/Quaternion.h
    math/Geometry.h
    math/Frustum.h
    math/Spline.h
    job/Job.h
    job/WorkStealingQueue.h
    job/JobSystem.h
    rhi/RHITypes.h
    rhi/IRHITexture.h
    rhi/IRHIBuffer.h
    rhi/IRHISwapchain.h
    rhi/IRHICommandBuffer.h
    rhi/IRHIShader.h
    rhi/IRHIRenderPass.h
    rhi/IRHIPipeline.h
    rhi/IRHIDescriptorSet.h
    rhi/IRHIFence.h
    rhi/IRHIDevice.h
    rhi/IRHISampler.h
)

if(EDGE_RHI_BACKEND STREQUAL "VULKAN")
    list(APPEND ENGINE_COMMON_SOURCES
        rhi/vulkan/VulkanDevice.cxx
        rhi/vulkan/VulkanSwapchain.cxx
        rhi/vulkan/VulkanBuffer.cxx
        rhi/vulkan/VulkanCommandBuffer.cxx
        rhi/vulkan/VulkanPipeline.cxx
        rhi/vulkan/VulkanRenderPass.cxx
        rhi/vulkan/VulkanShader.cxx
        rhi/vulkan/VulkanDescriptorSet.cxx
        rhi/vulkan/VulkanFence.cxx
        rhi/vulkan/VulkanSemaphore.cxx
        rhi/vulkan/VulkanTexture.cxx
    )
    list(APPEND ENGINE_COMMON_HEADERS
        rhi/vulkan/VulkanUtils.h
        rhi/vulkan/VulkanDevice.h
        rhi/vulkan/VulkanSwapchain.h
        rhi/vulkan/VulkanBuffer.h
        rhi/vulkan/VulkanCommandBuffer.h
        rhi/vulkan/VulkanPipeline.h
        rhi/vulkan/VulkanRenderPass.h
        rhi/vulkan/VulkanShader.h
        rhi/vulkan/VulkanDescriptorSet.h
        rhi/vulkan/VulkanFence.h
        rhi/vulkan/VulkanSemaphore.h
        rhi/vulkan/VulkanTexture.h
    )
elseif(EDGE_RHI_BACKEND STREQUAL "OPENGL")
    list(APPEND ENGINE_COMMON_SOURCES
        rhi/opengl/GLDevice.cxx
        rhi/opengl/GLBuffer.cxx
        rhi/opengl/GLCommandBuffer.cxx
        rhi/opengl/GLPipeline.cxx
        rhi/opengl/GLShader.cxx
        rhi/opengl/GLSwapchain.cxx
        rhi/opengl/GLDescriptorSet.cxx
        rhi/opengl/GLTexture.cxx
    )
    list(APPEND ENGINE_COMMON_HEADERS
        rhi/opengl/GLDevice.h
        rhi/opengl/GLBuffer.h
        rhi/opengl/GLCommandBuffer.h
        rhi/opengl/GLPipeline.h
        rhi/opengl/GLShader.h
        rhi/opengl/GLSwapchain.h
        rhi/opengl/GLDescriptorSet.h
        rhi/opengl/GLTexture.h
    )
endif()

target_sources(Engine
    PRIVATE
        ${ENGINE_COMMON_SOURCES}
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS .
        FILES
            ${ENGINE_COMMON_HEADERS}
)

set(ENGINE_LINK_LIBS SDL3::SDL3)
if(EDGE_RHI_BACKEND STREQUAL "VULKAN")
    list(APPEND ENGINE_LINK_LIBS Vulkan::Vulkan)
elseif(EDGE_RHI_BACKEND STREQUAL "OPENGL")
    list(APPEND ENGINE_LINK_LIBS OpenGL::GL Glad)
endif()

target_link_libraries(Engine PUBLIC ${ENGINE_LINK_LIBS})