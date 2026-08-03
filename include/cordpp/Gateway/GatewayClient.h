#ifndef CORDPP_GATEWAY_CLIENT_H
#define CORDPP_GATEWAY_CLIENT_H

#include <chrono>
#include <string>
#include <asio/io_context.hpp>
#include <cordpp/Async/Task.h>
#include <cordpp/WebSocket/WebSocketClient.h>

namespace cordpp
{
    struct Payload
    {
        uint8 op{}; // Size? 
        glz::raw_json d{};
        std::optional<uint32> s{}; // Sequence
        std::optional<std::string> t{}; // Event Name
    };

    struct Hello
    {
        std::chrono::milliseconds heartbeat_interval;
    };

    // Owns the persistent gateway connection. m_ctx is declared first so it
    // outlives m_ws's socket (members destroy in reverse order) — an Asio I/O
    // object must not outlive the io_context it runs on.
    class GatewayClient
    {
    public:
        explicit GatewayClient(std::string url);

        // Blocking: drives m_ctx to open the socket and read the op-10 Hello.
        [[nodiscard]] Hello Connect();

    private:
        [[nodiscard]] Task<Hello> ConnectAsync();

        asio::io_context m_ctx{1};
        std::string      m_url;
        WebSocketClient  m_ws;
    };
}

#endif
