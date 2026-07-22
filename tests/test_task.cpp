// ===========================================================================
// M2 — Async spine, rung 1: the Task<T> seam  (TDD spec, Catch2)
//
// This is the foundation the whole REST + gateway stack stands on. Before any
// TLS or HTTP, we establish the ONE async return type the rest of the library
// will speak, and the single bridge that lets an ordinary (synchronous) main()
// run one of these coroutines to completion.
//
// Why a seam (see CPP_FEATURES §3, "Async behind a seam"): today the engine is
// Asio coroutines; tomorrow it may be std::execution senders. Every co_awaitable
// function in cordpp returns `cordpp::Task<T>` — never a raw Asio type — so when
// the engine changes we swap ONE alias, not hundreds of call sites.
//
// This rung deliberately does NOT touch the network. It proves exactly three
// things, each a prerequisite for the TLS/HTTP rungs that follow:
//   - a function returning cordpp::Task<T> is a real awaitable that suspends and
//     resumes (here: on a timer) and carries a T back out,
//   - a synchronous caller can drive one to completion and get its result,
//   - an error raised inside the coroutine surfaces to that caller rather than
//     vanishing.
//
// Your job: create the seam header so the cases below go RED -> GREEN. The
// contract pins the public names + observable behaviour only; the mechanism
// (how you spawn, run the loop, and marshal the result/exception back) is yours
// to implement — that IS the exercise.
//
// ---------------------------------------------------------------------------
// CONTRACT   (include/cordpp/Async/Task.h, namespace cordpp)
//
//   template <typename T = void>
//   using Task = /* the async return type */;
//
//     The single alias every co_await-able function in cordpp returns. It is the
//     ONLY place the underlying coroutine library is named — nothing else in the
//     codebase mentions the engine's coroutine type directly. `Task<>` (i.e.
//     Task<void>) is a valid, value-less async result.
//
//   template <typename T>
//   T sync_wait(Task<T> t);            // and a Task<void> overload returning void
//
//     Drives a top-level Task to completion and returns its result. Callable
//     from an ordinary non-coroutine function (e.g. main(), a TEST_CASE): the
//     caller does NOT have to be a coroutine and does NOT have to run any event
//     loop itself — sync_wait owns that. If the coroutine finishes by throwing,
//     sync_wait rethrows that same exception to its caller.
//
// Behaviour these tests pin:
//   - a Task<int> that suspends on a timer then co_returns 42  ->  sync_wait == 42
//   - a Task<void> runs to completion (observed via a side effect)
//   - an exception thrown inside the coroutine propagates out of sync_wait
//   - forward-looking: the ONLY cordpp name the call sites use is Task<>/sync_wait
//
// NOTE ON THE TIMER: the test builds an asio::steady_timer directly to force a
// real suspension/resumption. That is intentional for THIS rung — the whole
// point is to prove cordpp::Task interoperates with genuine Asio awaitables. The
// coroutine reaches its executor via `co_await asio::this_coro::executor`, so it
// never needs an io_context handed to it. Later rungs get their timers/sockets
// the same way, from the executor sync_wait is running them on.
// ===========================================================================

#include <stdexcept>

#if __has_include(<cordpp/Async/Task.h>)
#  include <cordpp/Async/Task.h>   // cordpp::Task<T> + cordpp::sync_wait
#  include <asio/steady_timer.hpp> // a concrete awaitable to suspend on
#  include <asio/this_coro.hpp>    // reach the executor from inside the coroutine
#  include <asio/use_awaitable.hpp>
#  include <chrono>
#  define CORDPP_HAVE_TASK 1
#else
#  define CORDPP_HAVE_TASK 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_TASK

using cordpp::Task;
using cordpp::sync_wait;

namespace {

// Suspends on a 1ms timer (a real await point), then returns a value through the
// seam. If Task<T> did not carry T, or sync_wait did not run the loop, this
// could not compile / could not return 42.
Task<int> answer() {
    auto executor = co_await asio::this_coro::executor;
    asio::steady_timer timer{executor, std::chrono::milliseconds{1}};
    co_await timer.async_wait(asio::use_awaitable);
    co_return 42;
}

// A value-less async result: proves Task<> (Task<void>) is usable and that
// sync_wait can drive it purely for its side effect.
Task<> touch(bool& ran) {
    auto executor = co_await asio::this_coro::executor;
    asio::steady_timer timer{executor, std::chrono::milliseconds{1}};
    co_await timer.async_wait(asio::use_awaitable);
    ran = true;
    co_return;
}

// Finishes by throwing — sync_wait must surface this, not swallow it.
Task<int> boom() {
    co_await asio::this_coro::executor;   // make it a genuine coroutine
    throw std::runtime_error("kaboom");
    co_return 0;                          // unreachable
}

} // namespace

TEST_CASE("Task: sync_wait drives a value-returning coroutine to completion", "[Task][async]") {
    const int result = sync_wait(answer());
    CHECK(result == 42);
}

TEST_CASE("Task: a Task<void> runs to completion", "[Task][async]") {
    bool ran = false;
    sync_wait(touch(ran));
    CHECK(ran);
}

TEST_CASE("Task: an exception inside the coroutine propagates out of sync_wait", "[Task][async]") {
    CHECK_THROWS_AS(sync_wait(boom()), std::runtime_error);
}

#else // !CORDPP_HAVE_TASK

TEST_CASE("Task: not implemented yet", "[Task][async]") {
    FAIL("create include/cordpp/Async/Task.h defining cordpp::Task<T> and "
         "cordpp::sync_wait to satisfy the contract at the top of this file");
}

#endif
