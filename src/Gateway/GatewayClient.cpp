#include <cordpp/Gateway/GatewayClient.h>

#include <future>
#include <stdexcept>
#include <utility>
#include <asio/co_spawn.hpp>
#include <asio/use_future.hpp>

namespace cordpp
{
    GatewayClient::GatewayClient(std::string url)
        : m_url(std::move(url))
    {
    }

    Hello GatewayClient::Connect()
    {
        std::future<Hello> result = asio::co_spawn(m_ctx, ConnectAsync(), asio::use_future);
        m_ctx.run();
        return result.get();
    }

    Task<Hello> GatewayClient::ConnectAsync()
    {
        co_await m_ws.Connect(m_url + "/?v=10&encoding=json");
        const std::string frame = co_await m_ws.ReadMessage();

        auto const& payload = parse<Payload>(frame);
        if (payload.has_value())
        {
            auto const& hello = parse<Hello>(payload.value().d.str);
            if (hello.has_value())
                co_return hello.value();
            else
                throw std::runtime_error(hello.error());
        }
        else
            throw std::runtime_error(payload.error());
    }
}
