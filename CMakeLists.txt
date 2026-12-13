cmake_minimum_required(VERSION 3.28)

set(CMAKE_SYSTEM_VERSION 10.0)
project(AwesomeWotlk LANGUAGES CXX C)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "AwesomeWotlk targets 32-bit WoW 3.3.5a.")
endif()

if(NOT (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR
        (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")))
    message(FATAL_ERROR "Build with cmake/toolchain-xwin-x86.cmake (clang-cl).")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/$<CONFIG>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/$<CONFIG>")

if(DEFINED XWIN_INCLUDE_FLAGS)
    add_compile_options(${XWIN_INCLUDE_FLAGS})
endif()
if(DEFINED XWIN_LINK_FLAGS)
    add_link_options(${XWIN_LINK_FLAGS})
endif()

add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/EHsc>")

include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error)
if(ipo_supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
endif()

add_library(Skia::Skia STATIC IMPORTED)
set_target_properties(Skia::Skia PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/deps/skia/skia.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/deps/skia/include"
)

add_subdirectory(deps)
add_subdirectory(tools)

add_library(AwesomeWotlk_Common INTERFACE)
target_include_directories(AwesomeWotlk_Common INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools"
)
target_compile_definitions(AwesomeWotlk_Common INTERFACE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _X86_
    _CRT_SECURE_NO_WARNINGS
    UNICODE
    _UNICODE
)
target_compile_options(AwesomeWotlk_Common INTERFACE
    /utf-8
    /W3
    /wd4458
    /Gw
    /Gd
)
target_link_libraries(AwesomeWotlk_Common INTERFACE
    freetype
    msdfgen::msdfgen-core
    msdfgen::msdfgen-ext
    Hookkit
    blpcodec
    unordered_dense::unordered_dense
    Skia::Skia
)

add_subdirectory(src)
