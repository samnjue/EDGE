cmake_minimum_required(VERSION 3.23)
project(EDGE VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_definitions(NOMINMAX)

if(NOT DEFINED EDGE_RHI_BACKEND)
    set(EDGE_RHI_BACKEND "OPENGL" CACHE STRING "RHI backend: VULKAN OR OPENGL")
endif()
set(EDGE_RHI_BACKEND ${EDGE_RHI_BACKEND} CACHE STRING "RHI backend" FORCE)
set_property(CACHE EDGE_RHI_BACKEND PROPERTY STRINGS VULKAN OPENGL)

if(EDGE_RHI_BACKEND STREQUAL "VULKAN")
    message(STATUS "EDGE RHI Backend: Vulkan")
    add_compile_definitions(EDGE_RHI_VULKAN)
    find_package(Vulkan REQUIRED)
elseif(EDGE_RHI_BACKEND STREQUAL "OPENGL")
    message(STATUS "EDGE RHI Backend: OpenGL")
    add_compile_definitions(EDGE_RHI_OPENGL)
    find_package(OpenGL REQUIRED)
else()
    message(FATAL ERROR "Unknown EDGE_RHI_BACKEND: ${EDGE_RHI_BACKEND}. Use VULKAN or OPENGL.")
endif()

include(FetchContent)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG main
)
set(SDL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3)

if(EDGE_RHI_BACKEND STREQUAL "OPENGL")
    add_library(Glad STATIC 
        third_party/glad/src/glad.c
    )
    target_include_directories(Glad PUBLIC 
        third_party/glad/include
    )
endif()

add_subdirectory(engine)
add_subdirectory(game)

add_executable(MathTests tests/MathTests.cxx)
target_link_libraries(MathTests PRIVATE Engine)
target_include_directories(MathTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(JobSystemTests tests/JobSystemTests.cxx)
target_link_libraries(JobSystemTests PRIVATE Engine)
target_include_directories(JobSystemTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_custom_command(TARGET JobSystemTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_RUNTIME_DLLS:JobSystemTests>
    $<TARGET_FILE_DIR:JobSystemTests>
    COMMAND_EXPAND_LISTS
)

add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/wd4324>)