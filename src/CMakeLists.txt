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

# asio (standalone, header-only) — the async spine. The Task<T> / awaitable seam
# (include/cordpp/...) is a header, so asio is a PUBLIC compile-time dependency of
# anything that includes it, exactly like glaze.
# OpenSSL — TLS for the REST + gateway transports. PUBLIC for now because the
# coroutine transport lives largely in headers; tighten to PRIVATE later if the
# TLS implementation moves fully into .cpp.
find_package(asio CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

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
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Async/Task.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/Snowflake.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/User.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/Role.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Entities/GatewayInfo.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/Snowflake.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/Role.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/User.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/JsonParsers/GatewayInfo.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Rest/Gateway.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/WebSocket/WebSocketClient.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include/cordpp/Gateway/GatewayClient.h"
        )


set(cordpp_generated_headers
    "${CMAKE_CURRENT_BINARY_DIR}/generated/cordpp/version.hpp")

target_sources(cordpp
    PRIVATE
        version.cpp
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/Gateway/GatewayClient.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/WebSocket/WebSocketClient.cpp"
    PUBLIC
        FILE_SET cordpp_headers TYPE HEADERS
            BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../include"
            FILES ${cordpp_public_headers}
    PUBLIC
        FILE_SET cordpp_generated TYPE HEADERS
            BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/generated"
            FILES ${cordpp_generated_headers})

target_link_libraries(cordpp
    PUBLIC
        glaze::glaze
        asio::asio
        OpenSSL::SSL
        OpenSSL::Crypto)

# Asio on Windows/MSVC: silence the Winsock version warning by pinning the target
# Windows version, and keep std chrono/coroutines happy. ASIO_STANDALONE makes the
# intent explicit even though the vcpkg asio port is already standalone.
target_compile_definitions(cordpp PUBLIC ASIO_STANDALONE)
if(WIN32)
    target_compile_definitions(cordpp PUBLIC _WIN32_WINNT=0x0A00)
endif()

# CA trust bundle (Mozilla roots, from curl's caextract: https://curl.se/ca/).
# OpenSSL on Windows ships no usable default trust store, so the TLS transport
# must load these roots explicitly (SSL context's load_verify_file). Exposed as
# an absolute-path string macro CORDPP_CACERT_FILE so the transport code doesn't
# hardcode a path. NOTE: this points into the source tree — a dev-time
# convenience. A real install should ship resources/cacert.pem alongside the
# binary and resolve it relative to the executable (or #embed it); revisit then.
target_compile_definitions(cordpp PUBLIC
    CORDPP_CACERT_FILE="${CMAKE_CURRENT_SOURCE_DIR}/../resources/cacert.pem")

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
