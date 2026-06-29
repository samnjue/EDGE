#pragma once
#include "rhi/RHITypes.h"
#include "rhi/IRHIBuffer.h"
#include <SDL3/SDL_opengl.h>

namespace edge::rhi::opengl {

class GLDevice;

class GLBuffer : public IRHIBuffer {
  public:
    GLBuffer(GLDevice* device, const RHIBufferDesc& desc);
    ~GLBuffer() override;

    bool Initialize();
    void Shutdown();

    void* Map() override;
    void Unmap() override;
    size_t GetSize() const override { return m_Desc.size; }

    GLuint GetGLBuffer() const { return m_Buffer; }

  private:
    GLDevice* m_Device;
    RHIBufferDesc m_Desc;
    GLuint m_Buffer = 0;
    void* m_MappedPtr = nullptr;
};

} // namespace edge::rhi::opengl