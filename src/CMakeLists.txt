# ---------------------------------------------------------------------------
# libcordpp
# ---------------------------------------------------------------------------

# Generate the version header from the CMake project version.
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/cordpp/version.hpp"
    @ONLY)

# glaze — header-only JSON (de)serialization. The library only touches it behind
# the parse<T>/serialize<T> seam (include/cordpp/Json.h); entities never mention
# it directly. Linked PUBLIC because that seam is a header, so glaze is a
# compile-time dependency of anything that includes it.
find_package(glaze CONFIG REQUIRED)

add_library(cordpp)
add_library(cordpp::cordpp ALIAS cordpp)

# Public headers — listed once and reused for both the install FILE_SET and the
# IDE source_group below, so the Visual Studio filter tree mirrors the on-disk
# folder layout under include/ instead of showing one flat list.
set(cordpp_public_headers
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/cordpp.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Common.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/FlagUtils.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Permissions.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Intents.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/MessageFlags.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonField.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Json.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/Snowflake.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/User.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/Role.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/Snowflake.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/Role.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/User.h")


set(cordpp_generated_headers
    "${CMAKE_CURRENT_BINARY_DIR}/generated/cordpp/version.hpp")

target_sources(cordpp
    PRIVATE
        version.cpp
    PUBLIC
        FILE_SET cordpp_headers TYPE HEADERS
            BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../include"
            FILES ${cordpp_public_headers}
    PUBLIC
        FILE_SET cordpp_generated TYPE HEADERS
            BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/generated"
            FILES ${cordpp_generated_headers})

target_link_libraries(cordpp PUBLIC glaze::glaze)

# Mirror the on-disk folder layout in IDE project trees (Visual Studio filters,
# Xcode groups). TREE roots at include/ so a header at
# include/cordpp/Entities/Snowflake.h shows under "Header Files/cordpp/Entities".
# Without this, IDEs list every header flat under a single folder.
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/../include"
    PREFIX "Header Files"
    FILES ${cordpp_public_headers})
source_group(TREE "${CMAKE_CURRENT_BINARY_DIR}/generated"
    PREFIX "Header Files"
    FILES ${cordpp_generated_headers})

# C++26. CMake 3.31 does not yet register cxx_std_26 as a known meta-feature
# for MSVC, so we apply the standard flag directly (PUBLIC so consumers of the
# headers compile against the same standard). Swap to target_compile_features
# once the toolchain/CMake pairing recognises cxx_std_26.
if(MSVC)
    target_compile_options(cordpp PUBLIC /std:c++latest /Zc:__cplusplus)
else()
    target_compile_options(cordpp PUBLIC -std=c++2c)
endif()

# Per-compiler warning flags (private — not forced on consumers).
if(MSVC)
    target_compile_options(cordpp PRIVATE /W4 /permissive- /utf-8 /Zc:preprocessor)
    if(CORDPP_WERROR)
        target_compile_options(cordpp PRIVATE /WX)
    endif()
else()
    target_compile_options(cordpp PRIVATE -Wall -Wextra -Wpedantic)
    if(CORDPP_WERROR)
        target_compile_options(cordpp PRIVATE -Werror)
    endif()
endif()
