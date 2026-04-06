add_library(Engine)

target_sources(Engine
    PRIVATE
        Core.cxx
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS .
        FILES
            Core.h
)

target_link_libraries(Engine
    PUBLIC
        SDL3::SDL3
)