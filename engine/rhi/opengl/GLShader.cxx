#include "GLShader.h"

namespace edge::rhi::opengl {

GLShader::GLShader(GLDevice* device, RHIShaderStage stage, const uint32_t* spirvCode, size_t codeSizeWords)
    : m_Device(device), m_Stage(stage) {
    if (spirvCode && codeSizeWords > 0) {
        m_Code.assign(spirvCode, spirvCode + codeSizeWords);
    }
}

GLShader::~GLShader() {
    Shutdown();
}

void GLShader::Shutdown() {
    // GLPipeline manages shaders for now
}

} // namespace edge::rhi::opengl