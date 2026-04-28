add_library(Engine)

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
)

target_link_libraries(Engine
    PUBLIC
        SDL3::SDL3
)