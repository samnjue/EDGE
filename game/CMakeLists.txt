add_executable(Sandbox)

target_sources(Sandbox
    PRIVATE
        main.cxx
)

target_link_libraries(Sandbox
    PRIVATE
        Engine
)