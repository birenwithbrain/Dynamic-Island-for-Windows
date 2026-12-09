cmake_minimum_required(VERSION 3.25)

project(DynamicIslandStandalone
    VERSION 1.4.0
    DESCRIPTION "Standalone native Windows host for Dynamic Island"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Keep the app independent of a separate MSVC runtime installation.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(DynamicIsland WIN32
    ${CMAKE_CURRENT_SOURCE_DIR}/../dynamic-island-for-windows.wh.cpp
    platform/windhawk_compat.cpp
    platform/composition_backdrop.cpp
)

target_include_directories(DynamicIsland PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

target_compile_definitions(DynamicIsland PRIVATE
    DYNAMIC_ISLAND_STANDALONE=1
    UNICODE
    _UNICODE
    _WIN32_WINNT=0x0A00
    WINVER=0x0A00
)

if(MSVC)
    target_compile_options(DynamicIsland PRIVATE
        /W3
        /permissive-
        /EHsc
        /utf-8
        /Zc:__cplusplus
    )
endif()

target_link_libraries(DynamicIsland PRIVATE
    ole32
    oleaut32
    shcore
    d2d1
    dwrite
    dwmapi
    gdi32
    user32
    shell32
    runtimeobject
    windowsapp
    coremessaging
    uuid
    windowscodecs
    setupapi
    winhttp
    pdh
    winmm
    uiautomationcore
    advapi32
    propsys
)
