#pragma once
#include "rhi/IRHIShader.h"
#include "rhi/RHITypes.h"
#include <vector>

namespace edge::rhi::opengl {

class GLDevice;

class GLShader : public IRHIShader {
  public:
    GLShader(GLDevice* device, RHIShaderStage stage, const uint32_t* spirvCode, size_t codeSizeWords);
    ~GLShader() override;

    void Shutdown();

    RHIShaderStage GetStage() const { return m_Stage; }

    const uint32_t* GetCodeData() const { return m_Code.data(); }
    size_t GetCodeSize() const { return m_Code.size(); }

  private:
    GLDevice* m_Device;
    RHIShaderStage m_Stage;

    std::vector<uint32_t> m_Code;
};

} // namespace edge::rhi::opengl