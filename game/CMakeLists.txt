add_executable(Sandbox)

target_sources(Sandbox
    PRIVATE
        main.cxx
)

target_link_libraries(Sandbox
    PRIVATE
        Engine
)

add_custom_command(TARGET Sandbox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_RUNTIME_DLLS:Sandbox>
    $<TARGET_FILE_DIR:Sandbox>
    COMMAND_EXPAND_LISTS
)