#include "GLPipeline.h"
#include "GLDevice.h"
#include "GLShader.h"
#include "core/Log.h"

namespace edge::rhi::opengl {

GLPipeline::GLPipeline(GLDevice* device, const RHIPipelineDesc& desc) : m_Device(device), m_Desc(desc) {}

GLPipeline::~GLPipeline() {
    Shutdown();
}

bool GLPipeline::Initialize() {
    GLuint vertShader = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragShader = glCreateShader(GL_FRAGMENT_SHADER);

    GLShader* glVert = static_cast<GLShader*>(m_Desc.vertexShader);
    GLShader* glFrag = static_cast<GLShader*>(m_Desc.fragmentShader);

    if (!glVert || !glFrag) {
        EDGE_LOG_ERROR("Failed to initialize pipeline: Missing assigned shader stages.");
        return false;
    }

    if (!CompileShaderStage(vertShader, glVert->GetCodeData(), glVert->GetCodeSize())) {
        glDeleteShader(vertShader);
        glDeleteShader(fragShader);
        return false;
    }
    if (!CompileShaderStage(fragShader, glFrag->GetCodeData(), glFrag->GetCodeSize())) {
        glDeleteShader(vertShader);
        glDeleteShader(fragShader);
        return false;
    }

    if (!LinkProgram(vertShader, fragShader)) {
        glDeleteShader(vertShader);
        glDeleteShader(fragShader);
        return false;
    }

    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    glUseProgram(m_Program);
    GLint texLoc = glGetUniformLocation(m_Program, "texSampler");
    if (texLoc != -1) { glUniform1i(texLoc, 0); }
    glUseProgram(0);

    return true;
}

bool GLPipeline::CompileShaderStage(GLuint shader, const uint32_t* code, size_t sizeWords) {
    if (!code || sizeWords == 0) return false;

    const char* sourceStr = reinterpret_cast<const char*>(code);
    glShaderSource(shader, 1, &sourceStr, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        EDGE_LOG_ERROR("Shader Compilation Error: {}", infoLog);
        return false;
    }
    return true;
}

bool GLPipeline::LinkProgram(GLuint vertShader, GLuint fragShader) {
    m_Program = glCreateProgram();
    glAttachShader(m_Program, vertShader);
    glAttachShader(m_Program, fragShader);
    glLinkProgram(m_Program);

    GLint success;
    glGetProgramiv(m_Program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(m_Program, 512, nullptr, infoLog);
        EDGE_LOG_ERROR("Shader Program Linking Error: {}", infoLog);
        return false;
    }
    return true;
}

void GLPipeline::Bind() {
    glUseProgram(m_Program);

    if (m_Desc.depthStencil.depthTest) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
    } else {
        glDisable(GL_DEPTH_TEST);
    }

    if (m_Desc.depthStencil.depthWrite) {
        glDepthMask(GL_TRUE);
    } else {
        glDepthMask(GL_FALSE);
    }

    switch (m_Desc.raster.cullMode) {
    case RHICullMode::None:
        glDisable(GL_CULL_FACE);
        break;
    case RHICullMode::Front:
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        break;
    case RHICullMode::Back:
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        break;
    }
}

void GLPipeline::SetupVertexAttributes() {
    for (uint32_t i = 0; i < m_Desc.vertexLayout.attributeCount; i++) {
        const auto& attr = m_Desc.vertexLayout.attributes[i];
        glEnableVertexAttribArray(attr.location);

        GLint components = 2;
        if (attr.format == RHIFormat::R32G32B32_FLOAT)
            components = 3;
        else if (attr.format == RHIFormat::R32G32B32A32_FLOAT)
            components = 4;

        glVertexAttribPointer(attr.location, components, GL_FLOAT, GL_FALSE, m_Desc.vertexLayout.bindings[0].stride,
                              reinterpret_cast<const void*>(static_cast<uintptr_t>(attr.offset)));
    }
}

void GLPipeline::BindTexture(uint32_t unit, GLuint texture, GLuint sampler) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
    if (sampler != 0) { glBindSampler(unit, sampler); }
}

void GLPipeline::Shutdown() {
    if (m_Program != 0) {
        glDeleteProgram(m_Program);
        m_Program = 0;
    }
}

} // namespace edge::rhi::opengl