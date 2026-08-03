#include <cordpp/WebSocket/WebSocketClient.h>

namespace cordpp
{
    Task<void> WebSocketClient::Connect(std::string url)
    {
        auto const& executor = co_await asio::this_coro::executor;

        const std::size_t queryPos = url.find("/?");
        if (queryPos == std::string::npos)
            co_return;

        const std::size_t endOfProtocol = url.find("://");
        if (endOfProtocol == std::string::npos)
            co_return;

        const std::size_t hostStart = endOfProtocol + 3;
        std::string host = url.substr(hostStart, queryPos - hostStart);
        std::string endpointPath = url.substr(queryPos);

        // Resolve IP Address over DNS
        asio::ip::tcp::resolver tcpResolver(executor);
        auto results = co_await tcpResolver.async_resolve(host, "443", asio::use_awaitable);

        m_socket = SSLSocket(executor, m_ssl);
        assert(m_socket.has_value());

        co_await asio::async_connect(m_socket.value().next_layer(), results.begin(), results.end(), asio::use_awaitable);
        m_socket.value().set_verify_mode(asio::ssl::verify_peer);
        m_socket.value().set_verify_callback(asio::ssl::host_name_verification(host));

        if (!SSL_set_tlsext_host_name(m_socket.value().native_handle(), host.c_str()))
        {
            throw std::runtime_error("get_gateway: failed to set TLS SNI hostname");
        }

        m_ssl.load_verify_file(CORDPP_CACERT_FILE);

        co_await m_socket.value().async_handshake(asio::ssl::stream<asio::ip::tcp::socket>::client, asio::use_awaitable);

        unsigned char nonce[16];
        int wsKeyGenerated = RAND_bytes(nonce, sizeof(nonce));

        if (wsKeyGenerated != 1)
            throw std::runtime_error("Unable to generate Sec-WebSocket-Key");

        // Need an extra byte for the /NUL 
        unsigned char nonceEncodedBytes[25];
        size_t encodedBytes = EVP_EncodeBlock(nonceEncodedBytes, nonce, sizeof(nonce));
        if (!encodedBytes)
            throw std::runtime_error("Unable to encode Sec-WebSocket-Key");

        std::string nonceEncoded = std::string(reinterpret_cast<const char*>(nonceEncodedBytes), encodedBytes);

        asio::streambuf requestBuf;
        std::ostream request_stream(&requestBuf);

        request_stream << "GET " << endpointPath << " HTTP/1.1" << "\r\n";
        request_stream << "Host: " << host << "\r\n";
        request_stream << "User-Agent: DiscordBot (https://github.com/KianFitz/CordPlusPlus, 1.0)" << "\r\n";
        request_stream << "Sec-WebSocket-Key: " << nonceEncoded << "\r\n";
        request_stream << "Sec-WebSocket-Version: " << "13" << "\r\n";
        request_stream << "Upgrade: websocket" << "\r\n";
        request_stream << "Connection: Upgrade" << "\r\n\r\n";

        co_await asio::async_write(m_socket.value(), requestBuf, asio::use_awaitable);

        asio::streambuf responseBuf;
        co_await asio::async_read_until(m_socket.value(), responseBuf, "\r\n", asio::use_awaitable);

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
            throw std::runtime_error("WebSocketClient::Connect - malformed HTTP status line");
        }
        if (status_code != 101)
        {
            throw std::runtime_error("WebSocketClient::Connect - unexpected HTTP status " +
                std::to_string(status_code));
        }

        std::string response;
        char c;
        while (response.size() < 4 || response.compare(response.size() - 4, 4, "\r\n\r\n") != 0)
        {
            co_await asio::async_read(m_socket.value(), asio::buffer(&c, 1), asio::use_awaitable);
            response.push_back(c);
        }

        co_return;
    }

    Task<std::string> WebSocketClient::ReadMessage()
    {
        assert(m_socket.has_value());
        // Need some further assert to check socket is connected to something.

        //assert(m_socket.value().connected)
        unsigned char header[2];
        co_await asio::async_read(m_socket.value(), asio::buffer(header), asio::transfer_exactly(sizeof(header)), asio::use_awaitable);
         
        bool FIN = header[0] & 0x80;
        uint8 opcode = header[0] & 0x0F;
        bool mask = header[1] & 0x80;
        uint8 length = header[1] & 0x7F;
        uint64 extendedLength = 0;

        if (length <= 125)
        {
            extendedLength |= length;
        }
        if (length == 126)
        {
            unsigned char extLength[2];
            co_await asio::async_read(m_socket.value(), asio::buffer(extLength), asio::transfer_exactly(sizeof(extLength)), asio::use_awaitable);

            extendedLength |= (uint16_t)extLength[0] << 8;
            extendedLength |= (uint16_t)extLength[1];

        }
        if (length == 127)
        {
            unsigned char extLength[8];
            co_await asio::async_read(m_socket.value(), asio::buffer(extLength), asio::transfer_exactly(sizeof(extLength)), asio::use_awaitable);

            extendedLength |= (uint64_t)extLength[0] << 56;
            extendedLength |= (uint64_t)extLength[1] << 48;
            extendedLength |= (uint64_t)extLength[2] << 40;
            extendedLength |= (uint64_t)extLength[3] << 32;
            extendedLength |= (uint64_t)extLength[4] << 24;
            extendedLength |= (uint64_t)extLength[5] << 16;
            extendedLength |= (uint64_t)extLength[6] << 8;
            extendedLength |= (uint64_t)extLength[7];
        }

        std::vector<char> data(extendedLength);

        co_await asio::async_read(m_socket.value(), asio::buffer(data), asio::transfer_exactly(data.size()), asio::use_awaitable);
        co_return std::string(data.begin(), data.end());
    }

    Task<uint32> WebSocketClient::ReadMask()
    {
        unsigned char maskingKeyBytes[4];

        co_await asio::async_read(m_socket.value(), asio::buffer(maskingKeyBytes), asio::transfer_exactly(sizeof(maskingKeyBytes)), asio::use_awaitable);

        uint32 maskingKey = 0;

        maskingKey |= maskingKeyBytes[0] << 24;
        maskingKey |= maskingKeyBytes[1] << 16;
        maskingKey |= maskingKeyBytes[2] << 8;
        maskingKey |= maskingKeyBytes[3];

        co_return maskingKey;
    }
}
