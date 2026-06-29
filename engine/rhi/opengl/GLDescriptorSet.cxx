#include <glad/glad.h>
#include "GLDescriptorSet.h"
#include "GLBuffer.h"
#include "GLTexture.h"

namespace edge::rhi::opengl {

GLDescriptorSetLayout::GLDescriptorSetLayout(const RHIDescriptorSetLayoutDesc& desc) : m_Desc(desc) {}
GLDescriptorSetLayout::~GLDescriptorSetLayout() = default;

GLDescriptorSet::GLDescriptorSet(GLDescriptorSetLayout* layout) : m_Layout(layout) {}
GLDescriptorSet::~GLDescriptorSet() = default;

void GLDescriptorSet::UpdateBuffer(uint32_t binding, IRHIBuffer* buffer, size_t offset, size_t range) {
    if (binding < 16) { m_BufferBindings[binding] = {buffer, offset, range}; }
}

void GLDescriptorSet::UpdateTexture(uint32_t binding, IRHITexture* texture, IRHISampler* sampler) {
    if (binding < 16) { m_TextureBindings[binding] = {texture, sampler}; }
}

void GLDescriptorSet::ApplyBindings() {
    for (uint32_t i = 0; i < m_Layout->GetDesc().bindingCount; i++) {
        const auto& binding = m_Layout->GetDesc().bindings[i];
        if (binding.type == RHIDescriptorType::UniformBuffer && m_BufferBindings[binding.binding].buffer) {
            GLuint buf = static_cast<GLBuffer*>(m_BufferBindings[binding.binding].buffer)->GetGLBuffer();
        } else if (binding.type == RHIDescriptorType::CombinedImageSampler &&
                   m_TextureBindings[binding.binding].texture) {
            GLuint tex = static_cast<GLTexture*>(m_TextureBindings[binding.binding].texture)->GetGLTexture();
            GLuint sampler = m_TextureBindings[binding.binding].sampler
                                 ? static_cast<GLSampler*>(m_TextureBindings[binding.binding].sampler)->GetGLSampler()
                                 : 0;

            glActiveTexture(GL_TEXTURE0 + binding.binding);
            glBindTexture(GL_TEXTURE_2D, tex);
            if (sampler != 0) { glBindSampler(binding.binding, sampler); }
        }
    }
}

} // namespace edge::rhi::opengl