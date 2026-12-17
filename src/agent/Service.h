#pragma once

#include "agent/Dispatch.h"
#include "agent/Http.h"
#include "agent/Port.h"
#include "agent/Server.h"

#include <juce_events/juce_events.h>

#include <memory>

namespace cygnus::agent {

// The agent port as the app runs it: the port on the message thread, the server on its own threads, and a timer that
// follows the transport for events. Make it and destroy it on the message thread.
class Service final : private juce::Timer
{
public:
    static constexpr int appPort = 5865;
    static constexpr int silentPort = 5866;

    Service(Host& host, Options options);
    ~Service() override;

    // Listens on 127.0.0.1 at `port`. Logs port/started, or port/port_taken and returns false: the app carries on without one.
    bool start(int port);
    int port() const { return server_.port(); }

private:
    void timerCallback() override;

    MessageThreadDispatcher dispatcher_;
    Port port_;
    Router router_ { port_ };
    Server server_ { router_ };
    bool started_ = false;
};

} // namespace cygnus::agent
