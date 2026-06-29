add_executable(Sandbox)

target_sources(Sandbox
    PRIVATE
        main.cxx
)

target_link_libraries(Sandbox
    PRIVATE
        Engine
)

if(EDGE_RHI_BACKEND STREQUAL "VULKAN")
    find_program(GLSLANG_VALIDATOR glslangValidator 
        HINTS $ENV{VULKAN_SDK}/Bin $ENV{VULKAN_SDK}/Bin32)
    
    if(NOT GLSLANG_VALIDATOR)
        message(FATAL_ERROR "glslangValidator not found. Install Vulkan SDK.")
    endif()

    set(SHADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR})

    set(SHADERS
        ${SHADER_DIR}/triangle.vert
        ${SHADER_DIR}/triangle.frag
    )

    foreach(SHADER ${SHADERS})
        get_filename_component(FILENAME ${SHADER} NAME)
        set(OUTPUT ${SHADER_OUTPUT_DIR}/${FILENAME}.spv)
        add_custom_command(
            OUTPUT ${OUTPUT}
            COMMAND ${GLSLANG_VALIDATOR} -V ${SHADER} -o ${OUTPUT}
            DEPENDS ${SHADER}
            COMMENT "Compiling SPIR-V: ${FILENAME}"
        )
        list(APPEND SPIRV_BINARIES ${OUTPUT})
    endforeach()

    add_custom_target(Shaders DEPENDS ${SPIRV_BINARIES})
    add_dependencies(Sandbox Shaders)
elseif(EDGE_RHI_BACKEND STREQUAL "OPENGL")
    set(SHADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
    file(GLOB GLSL_SHADERS ${SHADER_DIR}/*.vert ${SHADER_DIR}/*.frag)
    
    foreach(SHADER ${GLSL_SHADERS})
        get_filename_component(FILENAME ${SHADER} NAME)
        add_custom_command(
            OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${FILENAME}
            COMMAND ${CMAKE_COMMAND} -E copy ${SHADER} ${CMAKE_CURRENT_BINARY_DIR}/${FILENAME}
            DEPENDS ${SHADER}
        )
        list(APPEND COPIED_SHADERS ${CMAKE_CURRENT_BINARY_DIR}/${FILENAME})
    endforeach()
    
    add_custom_target(Shaders ALL DEPENDS ${COPIED_SHADERS})
    add_dependencies(Sandbox Shaders)
endif()

add_custom_command(TARGET Sandbox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_RUNTIME_DLLS:Sandbox>
    $<TARGET_FILE_DIR:Sandbox>
    COMMAND_EXPAND_LISTS
)