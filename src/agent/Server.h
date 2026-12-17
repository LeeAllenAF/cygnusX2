#pragma once

#include "agent/Http.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace cygnus::agent {

// HTTP/1.1 on 127.0.0.1, written on JUCE's sockets: a thread a connection, up to `maxConnections` at once. A connection
// stays open for the next request until it has been idle for `idleSeconds`; an event stream stays open until its client
// goes. Every answer but an event stream has a Content-Length.
class Server
{
public:
    static constexpr int maxConnections = 32;
    static constexpr int idleSeconds = 60;
    static constexpr std::size_t maxHead = 32 * 1024;
    static constexpr std::size_t maxBody = 8 * 1024 * 1024;

    explicit Server(Router& router);
    ~Server();
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    // Listens on 127.0.0.1 at `port`, or any free port for 0. False if it cannot, when the port is taken.
    bool start(int port);
    void stop();

    int port() const { return port_; }
    int connections() const;

private:
    struct Connection
    {
        std::thread thread;
        std::shared_ptr<std::atomic<bool>> done;
    };

    void acceptLoop();
    void serve(juce::StreamingSocket& socket);
    void streamEvents(juce::StreamingSocket& socket, const Response& response);
    void reap(bool all);

    Router& router_;
    std::unique_ptr<juce::StreamingSocket> listener_;
    std::thread acceptor_;
    std::atomic<bool> stopping_ { false };
    mutable std::mutex lock_;
    std::vector<Connection> connections_;
    int port_ = 0;
};

} // namespace cygnus::agent
