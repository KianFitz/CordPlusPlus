# C++ Feature Considerations

A running guide to *which* C++ features to reach for, *where* they pay off in this
project, and the *gotcha* to watch for with each. Not a tutorial — pointers for
your own research. Primary compiler: **MSVC 19.51 (`/std:c++latest`)**.

Availability legend:  ✅ shipped in MSVC 19.51 · ⚠️ partial/flag-dependent · ❌ not yet

---

## 0. Guiding principles (decide once, apply everywhere)

- **One error model.** Expected failures (network, 429, bad JSON, missing field)
  return `std::expected<T, discord_error>`. Exceptions are reserved for
  programmer bugs / truly exceptional states. Don't mix per-call.
- **Async behind a seam.** Everything async returns your own `task<T>` alias, not
  a raw Asio type. When `std::execution` senders ship, you swap the alias, not
  the call sites.
- **JSON behind a seam.** Entities never mention glaze directly — one
  `parse<T>()`/`serialize<T>()` header is the only place the JSON lib appears.
  When reflection (P2996) ships, you replace that seam, not 30 structs.
- **`const` and `constexpr` by default.** Anything computable at compile time
  (flag math, opcode tables) should be. Mark everything `const` that isn't
  reassigned.
- **Value semantics first.** Prefer owning values + moves over shared pointers;
  reach for `shared_ptr` only where async lifetime genuinely demands it.

---

## 1. Type safety & domain modelling

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| `enum class` (scoped) | Every enum: channel types, opcodes, close codes | No implicit int conversion — that's the point; cast explicitly at the JSON boundary | ✅ |
| `enum class : std::uint64_t` + bit-op overloads | Permissions, Intents, MessageFlags | Define `\|` `&` `~` `has()` yourself (or a `flags<E>` wrapper); make them `constexpr` | ✅ |
| **Strong typedef / phantom type** | `Snowflake`, and ideally distinct id types so a channel id ≠ user id | Std has none — wrap a `uint64_t` in a struct; add `<=>`, hashing, and a `from_string` | ✅ |
| `std::optional<T>` | A field that may be **absent** | Cannot represent "present but null" — see the three-state note below | ✅ |
| Three-state field (absent / null / value) | Discord PATCH-style objects | Model as `optional<optional<T>>` or a small custom type; **document which is which** | ✅ |
| `std::variant` + `std::visit` | Union payloads (interaction data), typed state machines | Exhaustive `visit` via overload set; beware valueless-by-exception | ✅ |
| `std::chrono` (`sys_time`, `utc_clock`) | Snowflake→timestamp, rate-limit resets, heartbeat intervals | Discord epoch ≠ Unix epoch (offset 1420070400000 ms); do the math once | ✅ |

## 2. Error handling

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| `std::expected<T,E>` | Return type of parse + every REST call | No `.and_then` chaining habit yet — learn the monadic ops (`and_then`/`transform`/`or_else`) to avoid `if(!x)` ladders | ✅ |
| `discord_error` type | The `E` in every expected | Give it a category + code + message; consider `std::error_code` interop | ✅ |
| `[[nodiscard]]` | On every function returning `expected` | Easy to forget; without it, a dropped error compiles silently | ✅ |
| Exceptions (narrow use) | Constructor invariants, unrecoverable setup | Don't throw across coroutine/async boundaries casually — decide the policy | ✅ |
| Contracts `pre`/`post` (P2900) | Validating snowflakes, content ≤ 2000 chars | ❌ not shipped — use `assert` / a `CORDPP_EXPECT` macro as a stand-in now | ❌ |

## 3. Async & concurrency (the spine)

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| Coroutines (`co_await`/`co_return`/`co_yield`) | REST calls, gateway read + heartbeat loops | **Frame lifetime**: locals/refs held across a suspension can dangle — never `co_await` on a reference to a temporary | ✅ (lang) |
| `task<T>` alias (your own) | The single async return type | Type-erasing a coroutine behind a `virtual` is non-trivial — research eager vs lazy tasks before designing the seam | ✅ |
| `std::generator<T>` | Lazy pagination (message history), event streams | Input-range only, move-only; don't try to iterate twice | ✅ |
| Structured concurrency (`co_spawn`, cancellation, `parallel_group`) | Run read-loop + heartbeat-loop together, cancel both on disconnect | Cancellation is cooperative — every await point must be cancellable; this is Asio API, research its cancellation slots | ✅ (via Asio) |
| `std::execution` senders (P2300) | The *future* async model | ❌ not in MSVC stdlib — keep the seam so you can migrate; optionally prototype with NVIDIA `stdexec` | ❌ |
| `std::jthread` + `std::stop_token` | The thread(s) running `io_context`; graceful shutdown | Prefer few threads + strands over many threads; `stop_token` pairs with cooperative cancel | ✅ |
| `std::atomic` / `std::atomic_ref` | Sequence number, "last ACK" flag shared across loops | If you stay single-threaded-async you may not need atomics — a strand removes the data race | ✅ |
| Async sync primitives (Asio `experimental::channel`, awaitable mutex) | Rate-limit bucket gating, producer/consumer | **Don't** use `std::mutex` to guard across a `co_await` — it blocks the io thread; use async equivalents | ✅ (via Asio) |

## 4. Data structures & memory

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| `std::flat_map` / `std::flat_set` | Snowflake-keyed caches, rate-limit buckets | Great for read-heavy, insert-rarely; O(n) insert — wrong choice if churn is high | ✅ |
| `std::unordered_map` | High-churn caches (members) | Provide a hash for `Snowflake`; watch iterator invalidation | ✅ |
| `std::span<T>` / `std::span<std::byte>` | Frame parsing, buffer slices without copies | Non-owning — never outlive the buffer; pair with clear ownership | ✅ |
| `std::string_view` | Header parsing, prefix-command splitting | Non-owning — never store one that outlives its string; watch the null-terminator assumption | ✅ |
| `std::byte` + bit ops (`<<`,`&`), `std::byteswap` | WebSocket frame headers, network-order lengths | `std::byteswap` for endianness; don't `reinterpret_cast` structs over the wire | ✅ |
| `std::shared_ptr` / `std::weak_ptr` | Cached objects with async lifetime; `enable_shared_from_this` | Overuse = hidden costs + cycles; use `weak_ptr` to break gateway↔handler cycles | ✅ |
| `std::pmr` (polymorphic allocators) | *Maybe* later: per-connection arena for frame buffers | Premature until profiled; note it exists, don't reach for it in M1–M3 | ✅ |
| `std::mdspan` | Not obviously needed here | Skip unless a real matrix-shaped need appears | ✅ |

## 5. Compile-time & templates

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| Concepts (`requires`, `concept`) | Constrain handler/command signatures, the executor/transport seam | Write the concept *before* the template to get readable errors | ✅ |
| `constexpr` / `consteval` | Flag math, opcode→name tables, compile-time validation | `consteval` forces compile-time; use for things that must never hit runtime | ✅ |
| `if constexpr` | Branching in serialization/handler glue by type | Both branches must parse; only the taken one is instantiated | ✅ |
| Variadic templates + fold expressions | Command arg binding (`tuple` of parsed args), event dispatch | Deep packs hurt compile times & error messages — keep them shallow | ✅ |
| `std::tuple` + `std::apply` | Bind parsed command args to a handler's parameters | Ordering/index gymnastics — `apply` avoids manual `get<I>` | ✅ |
| **Static reflection (P2996)** + `std::meta` | *Dream:* auto-derive JSON + `to_string` from struct members | ❌ not shipped — glaze's reflection stands in; isolate behind the JSON seam | ❌ |
| Deducing `this` (explicit object param) | De-duplicate const/non-const accessors; CRTP-free mixins | ✅ shipped; nice for cache accessors — optional polish | ✅ |

## 6. Text, formatting, I/O

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| `std::print` / `std::println` | Logging, examples — no `<iostream>` | In the *library*, route through a logging facade, not raw `print` (see M5) | ✅ |
| `std::format` / `std::formatter<T>` | Build request lines; format your own types (Snowflake, errors) in logs | Write `formatter` specializations for your domain types early | ✅ |
| `#embed` | Bundle a CA cert bundle or gateway schema into the binary | ⚠️ compiler support varies — verify on MSVC before relying on it | ⚠️ |
| `char8_t` / UTF-8 awareness | Discord is UTF-8 throughout | Don't assume 1 char = 1 byte (message length limits are in *code points*) | ✅ |

## 7. Modules & build (optional, evaluate don't assume)

| Feature | Use it for | Gotcha | Avail |
|---|---|---|---|
| C++20 **modules** (`import`, `export`) | Could replace the header umbrella | ⚠️ MSVC+CMake+vcpkg module support is workable but still sharp-edged; **stay with headers for M1–M4**, revisit only if you want the learning detour | ⚠️ |
| `import std;` | Replace many std includes | ⚠️ needs specific CMake settings (`CMAKE_CXX_MODULE_STD`); optional experiment, not a dependency | ⚠️ |

---

## Per-milestone cheat sheet

- **M1 (model/JSON):** enum class + flag ops · strong `Snowflake` · `optional`/three-state · `variant` · `chrono` · `expected` · `constexpr` · glaze seam · `formatter` specializations.
- **M2 (REST):** coroutines · `task<T>` seam · `expected` · async mutex/channel for buckets · `chrono` backoff · `string_view`/`span` parsing · `flat_map` buckets.
- **M3 (gateway):** coroutines + structured concurrency + cancellation · `std::byte`/`span`/`byteswap` framing · `variant` state machine · `generator` event stream · `atomic`/strand for seq & ACK.
- **M4 (ergonomics):** concepts · variadic templates + `tuple`/`apply` · `move_only_function` · `flat_map`/`weak_ptr` cache · deducing `this` accessors.
- **M5 (scale):** `jthread` + `stop_token` shutdown · logging facade over `format` · maybe `pmr`, maybe modules.

## Things to explicitly NOT do (yet)
- Don't force `std::execution`/reflection now — seams let you adopt them later.
- Don't reach for `pmr`, `mdspan`, or `simd` without a profiled reason.
- Don't guard cross-`co_await` state with `std::mutex`.
- Don't store `string_view`/`span` that outlive their buffer — the #1 async bug.
- Don't convert to modules mid-milestone; it's a separate, deliberate detour.
