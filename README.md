# CordPlusPlus

A modern **C++26** Discord bot library.

## Status

Early scaffolding. The build system, library target, an example, and a test
harness are in place and green. No Discord functionality yet — see the roadmap.

## Requirements

- **CMake ≥ 3.28** (bundled with VS 2026 works)
- **A C++26-capable compiler.** Developed against **MSVC 19.51** (VS 2026,
  `/std:c++latest`). GCC 15+/Clang 20+ (`-std=c++2c`) should work as the code
  stays portable, but MSVC is the primary target.
- **vcpkg** for dependencies (bundled with VS 2026).

## Building

```pwsh
# From a "Developer PowerShell for VS 2026" (so cl + ninja are on PATH):
cmake --preset msvc          # configure (Ninja + vcpkg toolchain)
cmake --build --preset msvc  # build
ctest --preset msvc          # run tests
```

Presets: `msvc` (Debug) and `msvc-release` (RelWithDebInfo). The vcpkg toolchain
path in `CMakePresets.json` points at the VS-bundled vcpkg; adjust it if you use
a standalone vcpkg (or set `VCPKG_ROOT`).

## Layout

```
include/cordpp/   public headers      (installed surface)
src/              library sources + generated version.hpp
examples/         runnable example bots
tests/            unit tests (assert-based for now, Catch2 later)
```

---

## Architecture

A Discord bot library is, at its core, three long-lived pieces of I/O plus the
domain model that sits on top:

```
          ┌─────────────────────────────────────────────┐
          │                  Your bot                    │
          │   on_message(), commands, slash handlers     │
          └───────────────▲──────────────┬──────────────┘
                          │ events       │ actions
          ┌───────────────┴──────────────▼──────────────┐
          │                  Client / Bot                │  <- facade
          └───────┬───────────────┬───────────────┬──────┘
                  │               │               │
          ┌───────▼──────┐ ┌──────▼───────┐ ┌─────▼───────┐
          │   Gateway    │ │  REST client │ │    Cache    │
          │ (WebSocket)  │ │ (HTTP + rate │ │ guilds,     │
          │ events in    │ │  limiting)   │ │ channels…   │
          └───────┬──────┘ └──────┬───────┘ └─────────────┘
                  │               │
          ┌───────▼───────────────▼──────────────────────┐
          │        Async runtime + TLS + JSON             │
          │   (Asio io_context / senders, OpenSSL, glaze) │
          └───────────────────────────────────────────────┘
```

- **REST client** — talks HTTP/1.1+TLS to `discord.com/api/v10`. Every
  action (send message, create channel, register slash commands) is a REST
  call. Must honour Discord's per-route + global **rate limits** (bucket
  headers) and retry on 429.
- **Gateway** — a persistent **WebSocket** connection over TLS. Discord pushes
  events (MESSAGE_CREATE, GUILD_CREATE, …) as JSON frames. We must handle the
  heartbeat/ACK protocol, `IDENTIFY`/`RESUME`, `zlib`-stream compression, and
  reconnection. Large bots need **sharding** (N gateway connections).
- **Cache** — keeps the objects Discord has told us about (guilds, channels,
  members, roles) so handlers can look them up without a REST round-trip.
- **Domain model** — strongly-typed `Snowflake`, `User`, `Guild`, `Channel`,
  `Message`, `Interaction`, plus the bitflag enums (permissions, intents).

### Planned dependencies (added per milestone, via vcpkg)

| Need              | Choice              | Notes                                        |
|-------------------|---------------------|----------------------------------------------|
| Async I/O + sockets | **Asio** (standalone) | Coroutine-friendly; migrate to `std::execution` later |
| TLS               | **OpenSSL**         | Required for both HTTPS and WSS              |
| JSON              | **glaze**           | Extremely fast, compile-time reflection today; drops in favour of P2996 later |
| Gateway compression | **zlib**          | `zlib-stream` transport                      |
| WebSocket         | thin in-house layer, or Boost.Beast | RFC 6455 over Asio's TLS stream |
| Testing           | **Catch2**          | Added when surface justifies it              |
| Voice (later)     | **libsodium + Opus**| Encryption + audio codec (optional module)   |

---

## Roadmap

### M0 — Scaffold ✅
CMake + presets + vcpkg, library/example/test targets, CI-able build. *Done.*

### M1 — Domain model & JSON
`Snowflake`, core entities, intent/permission flag enums, `std::expected`-based
error type. Wire up glaze (de)serialization for the entities. Pure, testable,
no I/O.

### M2 — REST client
Asio+OpenSSL HTTPS. `co_await client.create_message(channel, content)`.
Rate-limit buckets, 429 handling, auth header. This alone enables webhook-style
and interaction-response bots.

### M3 — Gateway
WSS connection, heartbeat loop, IDENTIFY/RESUME, zlib-stream, event decode →
typed event objects → dispatch. First real bot: reply to `!ping`.

### M4 — Ergonomics
Event subscription API, a cache, command framework (prefix + slash commands),
graceful reconnect/backoff.

### M5 — Scale & extras
Sharding, sane logging, optional **voice** module, hardening + docs.

---

> **See also:** [`CPP_FEATURES.md`](CPP_FEATURES.md) — a per-subsystem guide to
> which C++ features to use, where they pay off, and the gotcha for each.

## How C++26 earns its place here

This library is a good showcase for C++26 because a bot is I/O-bound, async, and
serialization-heavy — exactly where the new features pay off. Being honest about
current MSVC (19.51) support:

| Feature | Where it helps | Available now on MSVC? |
|---|---|---|
| **`std::execution` senders/receivers** (P2300) | The whole async spine — structured concurrency for "connect → identify → heartbeat + dispatch" | ❌ not in stdlib yet. Bridge with **coroutines (C++20)** + Asio now; keep the async surface abstract so we can swap to senders. Optionally pull in NVIDIA **stdexec** to prototype today. |
| **Static reflection** (P2996) + `std::meta` | Auto-generate JSON (de)serialization & `to_string` for every entity from its members — no boilerplate, no macros | ❌ not shipped. Use **glaze**'s reflection as a stand-in; migrate entity (de)serialization to P2996 when it lands. |
| **`std::expected`** (C++23) | Every REST call returns `expected<T, discord_error>` instead of throwing | ✅ |
| **`std::generator`** (C++23) | Lazy pagination (`for (auto m : channel.messages())`) | ✅ |
| **`std::flat_map` / `flat_set`** (C++23) | Cache-friendly caches keyed by `Snowflake` | ✅ |
| **`std::print`/`std::println`** (C++23) | Logging without `<iostream>` | ✅ (used already) |
| **`#embed`** | Bundle a CA cert / gateway schema into the binary | ⚠️ compiler-dependent |
| **Contracts** (P2900) | `pre`/`post` on REST params (valid snowflake, content ≤ 2000 chars) | ❌ not shipped; use asserts for now |
| **`constexpr` everywhere / `std::string` constexpr** | Compile-time permission/intent bitflag math | ✅ |

**Design rule that follows from this:** keep the *async model* behind our own
small abstraction (a `task<T>`/awaitable alias and an executor concept) so the
initial coroutine+Asio implementation can be replaced by `std::execution`
senders without touching bot-facing code. Same for JSON: entities declare their
fields through one seam (glaze today, reflection tomorrow).
