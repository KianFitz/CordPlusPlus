// ===========================================================================
// M3 — Gateway, rung 1: connect the WebSocket and receive Hello  (TDD spec)
//
// M2 ended by fetching the gateway URL over REST: wss://gateway.discord.gg.
// M3 is the real-time half of Discord — a persistent WebSocket over which
// events stream in and heartbeats go out. This first rung stands the socket up
// and reads the very first thing Discord says on it.
//
// The moment a client connects, Discord sends an "op 10 Hello" payload whose
// data carries `heartbeat_interval` (milliseconds) — the cadence the client
// must later heartbeat at to stay alive. Crucially, Hello arrives BEFORE any
// authentication (before IDENTIFY), so — exactly like GET /gateway — this rung
// is verifiable against the live server with no bot token.
//
// WHY A CLASS, NOT A FREE FUNCTION.  Unlike get_gateway() — a one-shot request
// that opens a socket, reads a reply, and is done — the gateway connection is a
// long-lived thing. The socket must outlive Connect(): the very next rungs add
// a heartbeat loop and a read loop that both keep using it, plus per-session
// state (heartbeat interval, sequence number, session id) that has to live
// somewhere between calls. That "state + socket kept alive across calls" is
// exactly what an object is for, so the gateway becomes a `GatewayClient` now.
//
// A NOTE ON LAYERING (guidance, not contract).  There are two responsibilities
// hiding here: the *transport* (WebSocket framing over the TLS stream — a fixed
// spec: upgrade handshake, encode/decode frames, send/read one message) and the
// *protocol* (what Discord's messages mean — Hello, heartbeats, resume,
// dispatch). They change for different reasons, so the clean shape is a thin,
// Discord-agnostic WebSocket transport that GatewayClient *owns* and drives.
// You don't have to build that split to satisfy this test — GatewayClient's
// public surface below is all it pins — but structuring Connect() as "transport
// does the framing, GatewayClient recognizes op 10" is the seam that pays off
// as the protocol logic piles up. Extract the transport when it earns its keep.
//
// What's genuinely new here, and what isn't:
//   - NEW: the WebSocket layer. There is no WebSocket in std or in Asio, so
//     (as with HTTP) you build it on top of your TLS stream: a one-time upgrade
//     handshake to switch the connection from HTTP to WebSocket, then Discord's
//     messages arrive as WebSocket *frames* you decode. Discord wants the
//     connection parameters `?v=10&encoding=json` — Connect() is responsible for
//     connecting with those, given the plain URL from get_gateway().
//   - REUSED: TLS transport (verified handshake + SNI + the CA bundle) is the
//     same muscle as the REST rung — just to gateway.discord.gg this time. And
//     the Hello payload is JSON, so pulling heartbeat_interval out of it is a
//     job for the parse<T> seam, same as every entity.
//
// Your job: create the seam header so the case below goes RED -> GREEN. The
// contract pins the public name + observable behaviour only; the mechanism
// (URL parse, TLS connect, the WebSocket upgrade handshake, frame decode, and
// pulling heartbeat_interval from the op-10 payload) is yours — that's the
// exercise. It's a big rung; if you want a natural split, get the upgrade
// handshake returning "101 Switching Protocols" working first, then decode the
// first frame.
//
// ---------------------------------------------------------------------------
// CONTRACT   (include/cordpp/Gateway/GatewayClient.h, namespace cordpp)
//
//   struct Hello {
//       std::chrono::milliseconds heartbeat_interval;
//   };
//
//   class GatewayClient {
//   public:
//       explicit GatewayClient(std::string url);
//       [[nodiscard]] Hello Connect();
//   };
//
//     Construct with the wss:// URL from get_gateway(). Connect() opens the
//     WebSocket to that gateway (adding `?v=10&encoding=json`), reads the
//     initial op-10 Hello, and returns it. It is a BLOCKING call — no sync_wait
//     at the call site. Unlike the one-shot REST helpers (which are Task<T>s a
//     caller drives with sync_wait), the gateway connection is persistent: the
//     client owns its socket AND the io_context that socket runs on, so it
//     drives that context itself. The socket stays alive after Connect() returns
//     for the heartbeat/read rungs to come. Throws on failure (same throwing
//     policy as the REST rung); the expected<T, discord_error> upgrade remains a
//     later slice.
//
// Behaviour this test pins:
//   - after connecting, hello.heartbeat_interval is a positive duration
//     (Discord currently sends ~41s; the invariant under test is simply > 0).
//
// NOTE ON RUNNING IT: like the REST rung, this talks to the live gateway, so it
// is gated on CORDPP_RUN_NETWORK_TESTS — unset, it records a pass and returns
// without touching the network; set to 1 to actually connect. It is a normal
// registered ctest test, so `.\test.ps1 -R GatewayWS` selects it either way.
// ===========================================================================

#include <cstdlib> // std::getenv
#include <chrono>
#include <utility> // std::move

#if __has_include(<cordpp/Gateway/GatewayClient.h>)
#  include <cordpp/Gateway/GatewayClient.h> // cordpp::GatewayClient + cordpp::Hello
#  include <cordpp/Rest/Gateway.h>          // get_gateway() — fetch the url end-to-end
#  include <cordpp/Async/Task.h>            // cordpp::sync_wait
#  define CORDPP_HAVE_GATEWAY_WS 1
#else
#  define CORDPP_HAVE_GATEWAY_WS 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_GATEWAY_WS

TEST_CASE("Gateway WS: connect and receive a Hello with a positive heartbeat interval",
          "[GatewayWS][integration][async]") {
    if (std::getenv("CORDPP_RUN_NETWORK_TESTS") == nullptr) {
        SUCCEED("live network test skipped; set CORDPP_RUN_NETWORK_TESTS=1 to hit the gateway");
        return;
    }

    // The whole M2->M3 spine end to end: REST tells us where the gateway is,
    // then we open the WebSocket to it and read the first thing it says.
    const cordpp::GatewayInfo info = cordpp::sync_wait(cordpp::get_gateway());

    cordpp::GatewayClient client(info.Url);
    const cordpp::Hello hello = client.Connect(); // blocking; drives its own io_context

    INFO("heartbeat_interval ms: " << hello.heartbeat_interval.count());
    CHECK(hello.heartbeat_interval > std::chrono::milliseconds::zero());
}

#else // !CORDPP_HAVE_GATEWAY_WS

TEST_CASE("Gateway WS: not implemented yet", "[GatewayWS][integration][async]") {
    FAIL("create include/cordpp/Gateway/GatewayClient.h defining cordpp::Hello and "
         "cordpp::GatewayClient (constructed with the wss url; Hello Connect()) "
         "to satisfy the contract at the top of this file");
}

#endif
