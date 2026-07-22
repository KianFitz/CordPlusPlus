#ifndef CORDPP_ASYNC_TASK_H
#define CORDPP_ASYNC_TASK_H

#include <asio/awaitable.hpp>
#include <asio/co_spawn.hpp>
#include <asio/io_context.hpp>
#include <asio/use_future.hpp>
#include <future>
#include <utility>

namespace cordpp
{
    template <typename T = void>
    using Task = asio::awaitable<T>;

    template <typename T>
    [[nodiscard]] T sync_wait(Task<T> task)
    {
        asio::io_context ctx(1);
        std::future<T> ret = asio::co_spawn(ctx, std::move(task), asio::use_future);
        ctx.run();
        return ret.get();
    }
}

#endif