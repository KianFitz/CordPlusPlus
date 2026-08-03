# CordPlusPlus — Parked Rework

Findings from code review that are **deliberately deferred**. Nothing here blocks
the next feature; it is all "make the WebSocket layer respectable" work to be
done in one focused hardening pass, not dribbled between features.

Parked 2026-08-03, at the point where the M3 spine first ran live end to end
(`GET /api/v10/gateway` → wss connect → op-10 Hello, heartbeat_interval 41250 ms).

Legend: [ ] parked   [x] done during the pass

---

## 1. Latent bugs (do these first when the pass starts)

[ ] **The 101 header drain reads the wrong stream.**
    `WebSocketClient::Connect` does `async_read_until(..., "\r\n")` into
    `responseBuf`, consumes only the status line from it, then drains the
    remaining headers **byte-at-a-time off the socket** — while unread header
    bytes may still be sitting in `responseBuf`. `read_until` over-reads by
    design, so whether this works depends on how the server's TLS records
    happen to split. It passed live on 2026-08-03; that is luck, not
    correctness. Fix: one `async_read_until(..., "\r\n\r\n")`, parse the whole
    header block out of the streambuf, and reason explicitly about what is left
    in the buffer (leftover bytes are the start of the first WebSocket frame and
    must be fed to the frame decoder, not dropped).
    *src/WebSocket/WebSocketClient.cpp — the `while (response.size() < 4 ...)` loop.*

[ ] **`Sec-WebSocket-Accept` is never verified.**
    A 101 alone does not prove the peer spoke WebSocket. Compute
    `base64(SHA1(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"))` and compare
    against the header the server sent.

[ ] **Control frames are decoded and thrown away.**
    `ReadMessage` computes `FIN`, `opcode` and `mask` and uses none of them —
    MSVC flags all three as C4189. Route opcode `0x8` (close) to a clean
    shutdown, `0x9` (ping) to a pong, and only return payloads for `0x1` text.
    This one graduates out of "rework" the moment the heartbeat rung starts,
    since a live connection will be pinged.

[ ] **Fragmented messages are not reassembled.**
    One frame is not one message. Loop until `FIN` is set, appending
    continuation frames (opcode `0x0`). Discord rarely fragments JSON at current
    sizes, which is exactly why this will surface at the worst moment.

## 2. Error handling

[ ] **Replace the asserts with real errors.** `ReadMessage()` and `Connect()`
    use `assert(m_socket.has_value())`. Asserts vanish in release builds. Throw
    a descriptive `std::runtime_error`, matching the status-line paths.

[ ] **`Connect()` silently succeeds on a malformed URL.** A missing `"/?"` or
    `"://"` does a bare `co_return` — the caller gets a "connected" socket that
    was never connected. Throw instead.

[ ] **`serialize<T>` masks failure as a string.** `include/cordpp/Json.h` returns
    `value_or("ERROR: Unable to serialise JSON value.")`, which is not JSON and
    is not an error either. Decide: is serialization failure impossible (assert
    it) or possible (return `expected`)? Folds naturally into the deferred
    `expected<T, discord_error>` upgrade below.

[ ] **The error-model upgrade itself.** Both transports currently throw. The
    `std::expected<T, discord_error>` migration has been deferred since the REST
    rung. It is one decision plus a mechanical sweep — worth doing as its own
    slice, not inside this pass.

## 3. Design decisions to write down

[ ] **`GatewayClient::Connect` vs the `sync_wait` seam.** `GatewayClient` owns
    its own `io_context` and blocks, while `Async/Task.h` already provides
    `sync_wait`. Both are defensible; having both undocumented is not. Decide
    which is the public story — blocking facade, or a `Task` the caller drives —
    and record why in the header.

[ ] **The fate of `WebSocketClient::ReadMask`.** Server-to-client frames are
    never masked, so it is dead on the read path. Either delete it, or move it
    to where masking actually belongs: the client-side `Send()`.

[ ] **`load_verify_file` sits in the hot path.** The CA bundle is loaded from
    disk in the middle of `Connect()`, after the verify callback is set. Load it
    once when the `ssl::context` is built.

## 4. Hygiene

[ ] **Duplicate includes in `WebSocketClient.h`.** `asio/ip/tcp.hpp`,
    `Async/Task.h`, `asio/connect.hpp`, `asio/read.hpp`, `asio/ssl/stream.hpp`
    and `<string>` each appear twice. Cut to the set the declarations need.

[ ] **Document the frame layout above `ReadMessage`.** Four lines on the
    FIN/opcode byte and the 7/16/64-bit length ladder, so future-you does not
    re-read RFC 6455 from scratch.

[ ] **Settle `Payload::op`.** `GatewayClient.h` carries `uint8 op{}; // Size?`.
    Gateway opcodes top out at 11, so `uint8` is right — confirm, delete the
    comment, note the choice.

## 5. Test coverage

[ ] **Unit-test the URL splitter offline.** Pull the host/path split out of
    `Connect()` into a free function and give it a Catch2 case: with and without
    a path, with and without a query. No network, so it runs in the default
    suite — the only WebSocket logic that can be tested without Discord.

---

## Not parked — these stay on the critical path

Deliberately excluded from this document so they do not get buried:
`Send()` with client-side masking, and the heartbeat loop (op 1 on interval,
op 11 ACKs, read-loop ‖ heartbeat-loop under structured concurrency). Those are
the next rung, not rework.
