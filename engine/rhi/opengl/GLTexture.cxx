#include "GLTexture.h"
#include "core/Log.h"
#include <algorithm>
#include <glad/glad.h>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif

namespace edge::rhi::opengl {

GLTexture::GLTexture(const RHITextureDesc& desc) : m_Desc(desc) {
    if (desc.depth > 1)
        m_Target = GL_TEXTURE_3D;
    else if (desc.arrayLevels > 1)
        m_Target = GL_TEXTURE_2D_ARRAY;
}

GLTexture::~GLTexture() {
    Shutdown();
}

bool GLTexture::Initialize() {
    DeduceGLFormats();

    glGenTextures(1, &m_Texture);
    glBindTexture(m_Target, m_Texture);
    glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, m_Desc.mipLevels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_REPEAT);

    if (m_Target == GL_TEXTURE_2D) {
        glTexImage2D(GL_TEXTURE_2D, 0, m_GLInternalFormat, m_Desc.width, m_Desc.height, 0, m_GLFormat, m_GLType,
                     nullptr);
    }

    glBindTexture(m_Target, 0);
    return true;
}

void GLTexture::Shutdown() {
    if (m_Texture != 0) {
        glDeleteTextures(1, &m_Texture);
        m_Texture = 0;
    }
}

void GLTexture::UploadData(const void* data, uint32_t mipLevel) {
    if (!data) return;

    glBindTexture(m_Target, m_Texture);
    glTexImage2D(m_Target, static_cast<GLint>(mipLevel), m_GLInternalFormat, static_cast<GLsizei>(m_Desc.width),
                 static_cast<GLsizei>(m_Desc.height), 0, m_GLFormat, m_GLType, data);

    glTexParameteri(m_Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(m_Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(m_Target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(m_Target, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(m_Target, 0);
}

void GLTexture::GenerateMips() {
    if (m_Desc.mipLevels <= 1) return;
    glBindTexture(m_Target, m_Texture);
    glGenerateMipmap(m_Target);
    glBindTexture(m_Target, 0);
}

void GLTexture::DeduceGLFormats() {
    switch (m_Desc.format) {
    case RHIFormat::R8G8B8A8_UNORM:
        m_GLInternalFormat = GL_RGBA8;
        m_GLFormat = GL_RGBA;
        m_GLType = GL_UNSIGNED_BYTE;
        break;
    case RHIFormat::B8G8R8A8_UNORM:
        m_GLInternalFormat = GL_RGBA8;
        m_GLFormat = GL_BGRA;
        m_GLType = GL_UNSIGNED_BYTE;
        break;
    case RHIFormat::R32G32B32A32_FLOAT:
        m_GLInternalFormat = GL_RGBA32F;
        m_GLFormat = GL_RGBA;
        m_GLType = GL_FLOAT;
        break;
    case RHIFormat::R32G32B32_FLOAT:
        m_GLInternalFormat = GL_RGB32F;
        m_GLFormat = GL_RGB;
        m_GLType = GL_FLOAT;
        break;
    case RHIFormat::R32_FLOAT:
        m_GLInternalFormat = GL_R32F;
        m_GLFormat = GL_RED;
        m_GLType = GL_FLOAT;
        break;
    case RHIFormat::R8_UNORM:
        m_GLInternalFormat = GL_R8;
        m_GLFormat = GL_RED;
        m_GLType = GL_UNSIGNED_BYTE;
        break;
    case RHIFormat::D32_FLOAT:
        m_GLInternalFormat = GL_DEPTH_COMPONENT32F;
        m_GLFormat = GL_DEPTH_COMPONENT;
        m_GLType = GL_FLOAT;
        break;
    case RHIFormat::D24_UNORM_S8_UINT:
        m_GLInternalFormat = GL_DEPTH24_STENCIL8;
        m_GLFormat = GL_DEPTH_STENCIL;
        m_GLType = GL_UNSIGNED_INT_24_8;
        break;
    default:
        EDGE_LOG_WARN("Unknown texture format, defaulting to RGBA8");
        m_GLInternalFormat = GL_RGBA8;
        m_GLFormat = GL_RGBA;
        m_GLType = GL_UNSIGNED_BYTE;
        break;
    }
}

GLSampler::GLSampler(const RHISamplerDesc& desc) : m_Desc(desc) {}

GLSampler::~GLSampler() {
    Shutdown();
}

bool GLSampler::Initialize() {
    glGenSamplers(1, &m_Sampler);

    GLenum minFilter = (m_Desc.minFilter == RHIFilter::Linear) ? GL_LINEAR : GL_NEAREST;
    GLenum magFilter = (m_Desc.magFilter == RHIFilter::Linear) ? GL_LINEAR : GL_NEAREST;

    glSamplerParameteri(m_Sampler, GL_TEXTURE_MIN_FILTER, minFilter);
    glSamplerParameteri(m_Sampler, GL_TEXTURE_MAG_FILTER, magFilter);

    auto toGLWrap = [](RHISamplerAddressMode mode) {
        switch (mode) {
        case RHISamplerAddressMode::Repeat:
            return GL_REPEAT;
        case RHISamplerAddressMode::MirroredRepeat:
            return GL_MIRRORED_REPEAT;
        case RHISamplerAddressMode::ClampToEdge:
            return GL_CLAMP_TO_EDGE;
        case RHISamplerAddressMode::ClampToBorder:
            return GL_CLAMP_TO_BORDER;
        }
        return GL_REPEAT;
    };

    glSamplerParameteri(m_Sampler, GL_TEXTURE_WRAP_S, toGLWrap(m_Desc.addressModeU));
    glSamplerParameteri(m_Sampler, GL_TEXTURE_WRAP_T, toGLWrap(m_Desc.addressModeV));
    glSamplerParameteri(m_Sampler, GL_TEXTURE_WRAP_R, toGLWrap(m_Desc.addressModeW));

    if (m_Desc.anisotropyEnable) {
        glSamplerParameterf(m_Sampler, GL_TEXTURE_MAX_ANISOTROPY_EXT, m_Desc.maxAnisotropy);
    }

    return true;
}

void GLSampler::Shutdown() {
    if (m_Sampler != 0) {
        glDeleteSamplers(1, &m_Sampler);
        m_Sampler = 0;
    }
}

void GLSampler::Bind(uint32_t unit) const {
    glBindSampler(unit, m_Sampler);
}

} // namespace edge::rhi::opengl