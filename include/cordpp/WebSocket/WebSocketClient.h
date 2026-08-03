#ifndef CORDPP_WEBSOCKET_CLIENT_H
#define CORDPP_WEBSOCKET_CLIENT_H

#include <string>
#include <optional>
#include <asio/ip/tcp.hpp>
#include <asio/ssl/context.hpp>
#include <asio/ssl/stream.hpp>
#include <cordpp/Async/Task.h>
#include <asio/connect.hpp>
#include <string>
#include <stdexcept>
#include <cctype>
#include <cordpp/Async/Task.h>
#include <asio/ip/tcp.hpp>
#include <asio/connect.hpp>
#include <asio/streambuf.hpp>
#include <asio/ip/basic_resolver_results.hpp>
#include <asio/write.hpp>
#include <asio/read.hpp>
#include <asio/read_until.hpp>
#include <asio/completion_condition.hpp>
#include <istream>
#include <cordpp/Common.h>
#include <ostream>
#include <cordpp/Json.h>
#include <asio/ssl/stream.hpp>
#include <asio/ssl/host_name_verification.hpp>
#include <cordpp/JsonParsers/GatewayInfo.h>
#include <asio/ip/basic_resolver.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/read.hpp>

namespace cordpp
{
    using SSLSocket = asio::ssl::stream<asio::ip::tcp::socket>;

    // Thin, Discord-agnostic WebSocket transport over a TLS stream. It deals in
    // frames, not opcodes: hand it a url, then pull raw text messages off it.
    // The socket is created inside Connect() (on the coroutine's executor) and
    // kept as a member so the connection lives on for later sends/reads.
    class WebSocketClient
    {
    public:
        // TLS-connect to the host in `url` and perform the WebSocket upgrade
        // handshake (expect HTTP 101 Switching Protocols). Throws on failure.
        [[nodiscard]] Task<void> Connect(std::string url);

        // Read exactly one text message; returns its decoded payload. Owning
        // string, so it is safe to hold across a co_await.
        [[nodiscard]] Task<std::string> ReadMessage();

        // (Send + Close arrive with the heartbeat rung — left out for now.)

    private:
        asio::ssl::context       m_ssl{asio::ssl::context::tls};
        std::optional<SSLSocket> m_socket;

        [[nodiscard]] Task<uint32> ReadMask();
    };
}

#endif
