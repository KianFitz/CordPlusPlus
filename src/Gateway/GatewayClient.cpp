#include <cordpp/Gateway/GatewayClient.h>

#include <utility> // std::move

namespace cordpp
{
    GatewayClient::GatewayClient(std::string url)
        : m_url(std::move(url))
    {
    }

    Task<Hello> GatewayClient::Connect()
    {
        // TODO(you): the real thing —
        co_await m_ws.Connect(m_url + "/?v=10&encoding=json");
        const std::string frame = co_await m_ws.ReadMessage();
        //   parse the op-10 Hello out of the envelope's `d` object and
        //   co_return it (heartbeat_interval = d.heartbeat_interval, ms).
        co_return Hello{ std::chrono::milliseconds::zero() };
    }
}
