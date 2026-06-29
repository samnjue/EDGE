#include <glad/glad.h>
#include "GLSwapchain.h"
#include "GLDevice.h"

namespace edge::rhi::opengl {

GLSwapchain::GLSwapchain(GLDevice* device, uint32_t width, uint32_t height)
    : m_Device(device), m_Width(width), m_Height(height) {}

GLSwapchain::~GLSwapchain() {}

void GLSwapchain::Resize(uint32_t width, uint32_t height) {
    m_Width = width;
    m_Height = height;
}

} // namespace edge::rhi::opengl