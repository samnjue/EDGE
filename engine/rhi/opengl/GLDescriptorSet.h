#pragma once
#include "rhi/IRHIDescriptorSet.h"

namespace edge::rhi::opengl {

class GLDescriptorSetLayout : public IRHIDescriptorSetLayout {
  public:
    GLDescriptorSetLayout(const RHIDescriptorSetLayoutDesc& desc);
    ~GLDescriptorSetLayout() override;

    const RHIDescriptorSetLayoutDesc& GetDesc() const { return m_Desc; }

  private:
    RHIDescriptorSetLayoutDesc m_Desc;
};

class GLDescriptorSet : public IRHIDescriptorSet {
  public:
    GLDescriptorSet(GLDescriptorSetLayout* layout);
    ~GLDescriptorSet() override;

    void UpdateBuffer(uint32_t binding, IRHIBuffer* buffer, size_t offset, size_t range) override;
    void UpdateTexture(uint32_t binding, IRHITexture* texture, IRHISampler* sampler) override;

    void ApplyBindings();

  private:
    GLDescriptorSetLayout* m_Layout;

    struct BufferBinding {
        IRHIBuffer* buffer = nullptr;
        size_t offset = 0;
        size_t range = 0;
    };
    struct TextureBinding {
        IRHITexture* texture = nullptr;
        IRHISampler* sampler = nullptr;
    };

    BufferBinding m_BufferBindings[16] = {};
    TextureBinding m_TextureBindings[16] = {};
};

} // namespace edge::rhi::opengl