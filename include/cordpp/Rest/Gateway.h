#ifndef CORDPP_REST_GATEWAY_H
#define CORDPP_REST_GATEWAY_H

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

namespace cordpp {
    using cordpp::parse;

    [[nodiscard]] inline Task<GatewayInfo> get_gateway()
    {
        std::string host = "discord.com";
        std::string endpointPath = "/api/v10/gateway";

        auto executor = co_await asio::this_coro::executor;

        asio::ip::tcp::resolver tcpResolver(executor);
        auto results = co_await tcpResolver.async_resolve(host, "443", asio::use_awaitable);

        asio::ssl::context ssl_ctx(asio::ssl::context::tls);

        asio::ssl::stream<asio::ip::tcp::socket> sslSocket(executor, ssl_ctx);
        co_await asio::async_connect(sslSocket.next_layer(), results.begin(), results.end(), asio::use_awaitable);
        sslSocket.set_verify_mode(asio::ssl::verify_peer);
        sslSocket.set_verify_callback(asio::ssl::host_name_verification(host));

        if (!SSL_set_tlsext_host_name(sslSocket.native_handle(), host.c_str()))
        {
            throw std::runtime_error("get_gateway: failed to set TLS SNI hostname");
        }

        ssl_ctx.load_verify_file(CORDPP_CACERT_FILE);

        co_await sslSocket.async_handshake(asio::ssl::stream<asio::ip::tcp::socket>::client, asio::use_awaitable);

        asio::streambuf requestBuf;
        std::ostream request_stream(&requestBuf);

        request_stream << "GET " << endpointPath << " HTTP/1.1" << "\r\n";
        request_stream << "Host: " << host << "\r\n";
        request_stream << "User-Agent: DiscordBot (https://github.com/you/CordPlusPlus, 1.0)" << "\r\n";
        request_stream << "Accept: */*" << "\r\n";
        request_stream << "Connection: close" << "\r\n\r\n";

        co_await asio::async_write(sslSocket, requestBuf, asio::use_awaitable);

        asio::streambuf responseBuf;
        co_await asio::async_read_until(sslSocket, responseBuf, "\r\n", asio::use_awaitable);

        std::istream response_stream(&responseBuf);
        std::string http_version;
        response_stream >> http_version;
        uint32 status_code;
        response_stream >> status_code;
        std::string status_message;
        response_stream >> status_message;

        std::getline(response_stream, status_message);
        if (!response_stream || http_version.substr(0, 5) != "HTTP/")
        {
            throw std::runtime_error("get_gateway: malformed HTTP status line");
        }
        if (status_code != 200)
        {
            throw std::runtime_error("get_gateway: unexpected HTTP status " +
                                     std::to_string(status_code));
        }

        // Read through the end of the header block, then pull Content-Length out
        // of it so we know exactly how many body bytes to read. Discord serves
        // this endpoint with Content-Length; chunked transfer-encoding is a
        // separate, not-yet-implemented path (see CordPlusPlus.todo).
        co_await asio::async_read_until(sslSocket, responseBuf, "\r\n\r\n", asio::use_awaitable);

        std::size_t contentLength = 0;
        bool haveContentLength = false;
        std::string header;
        while (std::getline(response_stream, header) && header != "\r")
        {
            if (!header.empty() && header.back() == '\r')
                header.pop_back();

            const std::size_t colon = header.find(':');
            if (colon == std::string::npos)
                continue;

            std::string name = header.substr(0, colon);
            for (char& c : name)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            if (name == "content-length")
            {
                contentLength = static_cast<std::size_t>(std::stoul(header.substr(colon + 1)));
                haveContentLength = true;
            }
        }

        if (!haveContentLength)
            throw std::runtime_error("get_gateway: response missing Content-Length");

        // async_read_until may have already buffered part (or all) of the body;
        // read only the remaining bytes needed to reach Content-Length, then take
        // exactly that many bytes as the JSON payload.
        if (contentLength > responseBuf.size())
            co_await asio::async_read(sslSocket, responseBuf,
                asio::transfer_exactly(contentLength - responseBuf.size()), asio::use_awaitable);

        std::string json(contentLength, '\0');
        response_stream.read(json.data(), static_cast<std::streamsize>(contentLength));

        auto result = parse<GatewayInfo>(json);
        if (!result)
            throw std::runtime_error("get_gateway: failed to parse response body: " + result.error());

        co_return std::move(result).value();
    }
}
#endif