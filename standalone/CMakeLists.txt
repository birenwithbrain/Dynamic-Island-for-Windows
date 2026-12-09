cmake_minimum_required(VERSION 3.25)

project(DynamicIslandStandalone
    VERSION 0.1.0
    DESCRIPTION "Native Windows Dynamic Island application"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the MSVC runtime statically for a self-contained preview executable.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(DynamicIsland WIN32
    app/main.cpp
)

target_compile_definitions(DynamicIsland PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0A00
    WINVER=0x0A00
)

if(MSVC)
    target_compile_options(DynamicIsland PRIVATE
        /W4
        /permissive-
        /EHsc
        /utf-8
    )
endif()

target_link_libraries(DynamicIsland PRIVATE
    d2d1
    dwrite
    dwmapi
    user32
)
