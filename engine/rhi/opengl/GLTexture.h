#pragma once
#include <glad/glad.h>
#include "rhi/IRHISampler.h"
#include "rhi/IRHITexture.h"

namespace edge::rhi::opengl {

class GLTexture : public IRHITexture {
  public:
    GLTexture(const RHITextureDesc& desc);
    ~GLTexture() override;

    bool Initialize();
    void Shutdown();

    uint32_t GetWidth() const override { return m_Desc.width; }
    uint32_t GetHeight() const override { return m_Desc.height; }
    RHIFormat GetFormat() const override { return m_Desc.format; }

    GLuint GetGLTexture() const { return m_Texture; }
    GLenum GetGLTarget() const { return m_Target; }

    void UploadData(const void* data, uint32_t mipLevel = 0);

    void GenerateMips();

  private:
    RHITextureDesc m_Desc;
    GLuint m_Texture = 0;
    GLenum m_Target = GL_TEXTURE_2D;
    GLenum m_GLFormat = GL_RGBA;
    GLenum m_GLInternalFormat = GL_RGBA8;
    GLenum m_GLType = GL_UNSIGNED_BYTE;

    void DeduceGLFormats();
};

class GLSampler : public IRHISampler {
  public:
    GLSampler(const RHISamplerDesc& desc);
    ~GLSampler() override;

    bool Initialize();
    void Shutdown();

    void Bind(uint32_t unit) const;
    GLuint GetGLSampler() const { return m_Sampler; }

  private:
    RHISamplerDesc m_Desc;
    GLuint m_Sampler = 0;
};

} // namespace edge::rhi::opengl