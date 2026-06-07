add_library(Engine)

if(MSVC)
    target_compile_options(Engine PRIVATE /W4 /wd4201)
    # Telling the compiler to enable SSE2/AVX instructions
    target_compile_options(Engine PRIVATE /arch:AVX2) 
else()
    target_compile_options(Engine PRIVATE -Wall -Wextra)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "(x86_64|AMD64|amd64|i386|i686)")
        target_compile_options(Engine PRIVATE -msse4.1)
    endif()
endif()

target_include_directories(Engine PUBLIC .)

target_compile_features(Engine PUBLIC cxx_std_20)

target_sources(Engine
    PRIVATE
        Core.cxx
        core/Log.cxx
        core/SDLPlatform.cxx
        core/FileSystem.cxx
        memory/LinearAllocator.cxx
        memory/PoolAllocator.cxx
        memory/StackAllocator.cxx
        memory/MemoryManager.cxx
        math/Vec4.cxx
        math/Mat4.cxx
        math/Vec3.cxx
        math/Vec2.cxx
        math/Quaternion.cxx
        math/Geometry.cxx
        math/Frustum.cxx
        math/Spline.cxx
        job/WorkStealingQueue.cxx
        job/JobSystem.cxx
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS .
        FILES
            Core.h
            core/Log.h
            core/Event.h
            core/IPlatform.h
            core/SDLPlatform.h
            core/FileSystem.h
            memory/IAllocator.h
            memory/LinearAllocator.h
            memory/PoolAllocator.h
            memory/StackAllocator.h
            memory/MemoryManager.h
            math/MathBase.h
            math/Vec4.h
            math/Vec3.h
            math/Mat4.h
            math/Vec2.h
            math/Quaternion.h
            math/Geometry.h
            math/Frustum.h
            math/Spline.h
            job/Job.h
            job/WorkStealingQueue.h
            job/JobSystem.h
)

target_link_libraries(Engine
    PUBLIC
        SDL3::SDL3
)