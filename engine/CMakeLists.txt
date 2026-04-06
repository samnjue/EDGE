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