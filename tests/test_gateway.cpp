// ===========================================================================
// M2 — Async spine, rung 2+3: the first real Discord call  (TDD spec, Catch2)
//
// Everything so far has been offline: domain types, flag math, a JSON seam, and
// the Task<T> coroutine seam. This rung finally puts them on the wire. A single
// coroutine reaches out to discord.com over a *verified* TLS connection, issues
//
//     GET /api/v10/gateway HTTP/1.1
//
// reads the 200 response, and hands back the WebSocket URL Discord tells every
// client to connect to — the unauthenticated endpoint, so no bot token is
// needed to make it real.
//
// This is also where M2 reconnects to M1. The response body is JSON:
//     {"url":"wss://gateway.discord.gg"}
// and turning that into a GatewayInfo is a job for the parse<T> seam you already
// built — GatewayInfo is just another entity with a JsonParsers adapter, exactly
// like User and Role. The transport is the new muscle; the parsing is a muscle
// you already have. (How you structure GatewayInfo / its adapter is yours — the
// contract below pins only what get_gateway() observably returns.)
//
// Consistency with rung 1: get_gateway() takes no executor. Just like the timer
// coroutine in test_task.cpp reached its executor via `co_await
// asio::this_coro::executor`, this coroutine gets its resolver/socket from the
// executor sync_wait is already running it on. The call site stays exactly the
// shape rung 1 established:  sync_wait(get_gateway()).
//
// Your job: create the header(s) so the case below goes RED -> GREEN. The
// contract pins the public name + observable behaviour only; the mechanism (DNS
// resolve, TLS handshake + certificate verification, building the request,
// reading + parsing the response) is yours — that IS the exercise.
//
// ---------------------------------------------------------------------------
// CONTRACT   (include/cordpp/Rest/Gateway.h, namespace cordpp)
//
//   struct GatewayInfo {
//       std::string Url;
//       friend bool operator==(const GatewayInfo&, const GatewayInfo&) = default;
//   };
//
//   [[nodiscard]] Task<GatewayInfo> get_gateway();
//
//     A coroutine that performs a certificate-verified TLS request to Discord's
//     GET /api/v10/gateway and returns the gateway URL it reports. Driven from an
//     ordinary caller via cordpp::sync_wait, exactly like any other Task<T>.
//
// Behaviour this test pins:
//   - sync_wait(get_gateway()).Url is the live WebSocket URL, i.e. it begins
//     with "wss://".
//
// Error policy for THIS rung: get_gateway throws on failure (DNS, TLS, non-200,
// bad body) and sync_wait rethrows — the same throwing contract rung 1 already
// carries. The std::expected<T, discord_error> upgrade is a deliberate later
// slice; do not fold it in here.
//
// NOTE ON RUNNING IT: this case talks to the real discord.com, so it must not
// run as part of the ordinary offline suite. It is gated on an environment
// variable: with CORDPP_RUN_NETWORK_TESTS unset it records a pass and returns
// without touching the network (so `.\test.ps1` stays green offline); set
// CORDPP_RUN_NETWORK_TESTS=1 to actually make the call. It is still a normal
// registered ctest test, so `.\test.ps1 -R Gateway` selects it either way.
// ===========================================================================

#include <cstdlib> // std::getenv
#include <string>

#if __has_include(<cordpp/Rest/Gateway.h>)
#  include <cordpp/Rest/Gateway.h>  // cordpp::get_gateway() + cordpp::GatewayInfo
#  include <cordpp/Async/Task.h>    // cordpp::sync_wait
#  define CORDPP_HAVE_GATEWAY 1
#else
#  define CORDPP_HAVE_GATEWAY 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_GATEWAY

TEST_CASE("Gateway: get_gateway() completes a verified TLS call and returns the wss url",
          "[Gateway][integration][async]") {
    if (std::getenv("CORDPP_RUN_NETWORK_TESTS") == nullptr) {
        SUCCEED("live network test skipped; set CORDPP_RUN_NETWORK_TESTS=1 to hit discord.com");
        return;
    }

    const cordpp::GatewayInfo info = cordpp::sync_wait(cordpp::get_gateway());
    INFO("gateway url: " << info.Url);
    CHECK(info.Url.starts_with("wss://"));
}

#else // !CORDPP_HAVE_GATEWAY

TEST_CASE("Gateway: not implemented yet", "[Gateway][integration][async]") {
    FAIL("create include/cordpp/Rest/Gateway.h defining cordpp::GatewayInfo and "
         "cordpp::Task<GatewayInfo> cordpp::get_gateway() to satisfy the contract "
         "at the top of this file");
}

#endif
