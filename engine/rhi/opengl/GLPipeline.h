#pragma once
#include "rhi/IRHIPipeline.h"
#include "rhi/RHITypes.h"
#include <glad/glad.h>
#include <vector>

namespace edge::rhi::opengl {

class GLDevice;

class GLPipeline : public IRHIPipeline {
  public:
    GLPipeline(GLDevice* device, const RHIPipelineDesc& desc);
    ~GLPipeline() override;

    bool Initialize();
    void Shutdown();
    void Bind();
    void SetupVertexAttributes();
    void BindTexture(uint32_t unit, GLuint texture, GLuint sampler = 0);

    GLuint GetGLProgramID() const { return m_Program; }

  private:
    GLDevice* m_Device;
    RHIPipelineDesc m_Desc;
    GLuint m_Program = 0;

    bool CompileShaderStage(GLuint shader, const uint32_t* code, size_t sizeWords);
    bool LinkProgram(GLuint vertShader, GLuint fragShader);
};

} // namespace edge::rhi::opengl