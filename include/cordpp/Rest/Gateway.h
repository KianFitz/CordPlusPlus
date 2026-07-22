#ifndef CORDPP_REST_GATEWAY_H
#define CORDPP_REST_GATEWAY_H

#include <string>
#include <cordpp/Async/Task.h>
#include <asio/io_service.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/connect.hpp>
#include <asio/streambuf.hpp>
#include <asio/ip/basic_resolver_results.hpp>
#include <asio/write.hpp>
#include <asio/read_until.hpp>
#include <istream>
#include <cordpp/Common.h>
#include <ostream>
#include <iostream>
#include <cordpp/Json.h>
#include <asio/ssl/stream.hpp>
#include <asio/ssl/host_name_verification.hpp>
#include <cordpp/JsonParsers/GatewayInfo.h>
#include <utility>
#include <asio/ip/basic_resolver.hpp>
#include <asio/use_awaitable.hpp>

namespace cordpp {
    using cordpp::parse;

    [[nodiscard]] inline Task<GatewayInfo> get_gateway()
    {
        std::string url;
        std::string host = "discord.com";
        std::string endpointPath = "/api/v10/gateway";

        auto executor = co_await asio::this_coro::executor;

        asio::ip::tcp::resolver tcpResolver(executor);
        auto results = co_await tcpResolver.async_resolve(host, "443", asio::use_awaitable);

        asio::ssl::context ssl_ctx(asio::ssl::context::tls);
        ssl_ctx.set_default_verify_paths();

        asio::ssl::stream<asio::ip::tcp::socket> sslSocket(executor, ssl_ctx);
        co_await asio::async_connect(sslSocket.next_layer(), results.begin(), results.end(), asio::use_awaitable);
        sslSocket.set_verify_mode(asio::ssl::verify_peer);
        sslSocket.set_verify_callback(asio::ssl::host_name_verification(host));

        if (!SSL_set_tlsext_host_name(sslSocket.native_handle(), host.c_str()))
        {
            // Error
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
            // What to do in a failure?
        }
        if (status_code != 200)
        {
            // Same question
        }

        co_await asio::async_read_until(sslSocket, responseBuf, "\r\n\r\n", asio::use_awaitable);

        std::string header;
        while (std::getline(response_stream, header) && header != "\r")
        {
            // Process headers if we need to
        }

        std::string json;
        response_stream >> json;

        co_return parse<GatewayInfo>(json).value();
    }
}
#endif