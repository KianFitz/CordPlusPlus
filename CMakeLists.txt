cmake_minimum_required(VERSION 3.28)

# ---------------------------------------------------------------------------
# Dependency toolchain (vcpkg)
#
# MUST run before project(). This makes a bare Configure — e.g. from cmake-gui
# with the "Visual Studio 18 2026" generator — pick up vcpkg automatically, so
# find_package() (Catch2, and later asio/openssl/glaze/...) resolves from vcpkg
# instead of any stray system-wide install. A CMakePreset or an explicit
# -DCMAKE_TOOLCHAIN_FILE still takes precedence: the guard only fills the value
# in when it is otherwise unset.
#
# NOTE: a toolchain can only be chosen on a *fresh* cache. If you already
# configured build/ without vcpkg, delete that cache (cmake-gui: File > Delete
# Cache) and Configure again — CMake ignores toolchain changes on an existing
# cache.
# ---------------------------------------------------------------------------
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND NOT DEFINED ENV{CMAKE_TOOLCHAIN_FILE})
    if(DEFINED ENV{VCPKG_ROOT} AND EXISTS "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
            CACHE STRING "Vcpkg toolchain file")
    elseif(EXISTS "C:/Program Files/Microsoft Visual Studio/18/Community/VC/vcpkg/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE "C:/Program Files/Microsoft Visual Studio/18/Community/VC/vcpkg/scripts/buildsystems/vcpkg.cmake"
            CACHE STRING "Vcpkg toolchain file")
    endif()
endif()

# ---------------------------------------------------------------------------
# CordPlusPlus — a modern C++26 Discord bot library
# ---------------------------------------------------------------------------
project(CordPlusPlus
    VERSION 0.1.0
    DESCRIPTION "A modern C++26 Discord bot library"
    LANGUAGES CXX)

# Guard against in-source builds.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "In-source builds are not allowed. Use a separate build directory, e.g. `cmake --preset msvc`.")
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(CORDPP_BUILD_EXAMPLES "Build example bots" ON)
option(CORDPP_BUILD_TESTS    "Build unit tests"   ON)
option(CORDPP_WERROR         "Treat warnings as errors" OFF)

# Only the top-level project drives global settings like the folder layout.
if(PROJECT_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    # Note: the C++26 standard flag is applied on the cordpp target itself
    # (src/CMakeLists.txt) and propagates PUBLIC-ly to everything that links it,
    # rather than via CMAKE_CXX_STANDARD, which CMake 3.31 cannot yet map to
    # MSVC's /std:c++latest.

    # Sensible default build type for single-config generators.
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
    endif()
endif()

# ---------------------------------------------------------------------------
# The library target
# ---------------------------------------------------------------------------
add_subdirectory(src)

# ---------------------------------------------------------------------------
# Examples and tests (only when we are the top-level project)
# ---------------------------------------------------------------------------
if(PROJECT_IS_TOP_LEVEL)
    if(CORDPP_BUILD_EXAMPLES)
        add_subdirectory(examples)
    endif()

    if(CORDPP_BUILD_TESTS)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()
