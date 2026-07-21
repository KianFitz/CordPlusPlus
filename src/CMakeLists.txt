# ---------------------------------------------------------------------------
# libcordpp
# ---------------------------------------------------------------------------

# Generate the version header from the CMake project version.
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/cordpp/version.hpp"
    @ONLY)

add_library(cordpp)
add_library(cordpp::cordpp ALIAS cordpp)

target_sources(cordpp
    PRIVATE
        version.cpp
    PUBLIC
        FILE_SET cordpp_headers TYPE HEADERS
            BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../include"
            FILES
                "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/cordpp.hpp"
		"${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/Snowflake.h"
		"${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Common.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Permissions.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/FlagUtils.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonField.h"

    PUBLIC
        FILE_SET cordpp_generated TYPE HEADERS
            BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/generated"
            FILES
                "${CMAKE_CURRENT_BINARY_DIR}/generated/cordpp/version.hpp")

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
