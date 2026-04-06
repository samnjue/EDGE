cmake_minimum_required(VERSION 3.23)
project(Tutorial VERSION 1.0)

add_subdirectory(MathFunctions)

add_executable(Tutorial)

target_link_libraries(Tutorial
    PRIVATE
        MathFunctions
)

target_sources(Tutorial
    PRIVATE
        Tutorial.cxx
)