#ifndef CORDPP_GATEWAY_CLIENT_H
#define CORDPP_GATEWAY_CLIENT_H

#include <string>
#include <chrono>
#include <cordpp/Async/Task.h>
#include <cordpp/WebSocket/WebSocketClient.h>

namespace cordpp
{
    // op-10 Hello payload: the heartbeat cadence Discord expects. It arrives in
    // the gateway envelope's `d` object (d.heartbeat_interval, milliseconds).
    struct Hello
    {
        std::chrono::milliseconds heartbeat_interval;
    };

    // Owns the live gateway connection. Constructed with the wss:// url from
    // get_gateway(); the WebSocket transport is a member so it outlives
    // Connect() for the heartbeat / read-loop rungs still to come.
    class GatewayClient
    {
    public:
        explicit GatewayClient(std::string url);

        // Open the WebSocket (adds ?v=10&encoding=json), read the initial
        // op-10 Hello, and return it. Throws on failure.
        [[nodiscard]] Task<Hello> Connect();

    private:
        std::string     m_url;
        WebSocketClient m_ws;
    };
}

#endif
