#include "agent/Service.h"

#include "core/Log.h"

namespace cygnus::agent {

Service::Service(Host& host, Options options) : port_(host, dispatcher_, std::move(options)) {}

Service::~Service()
{
    stopTimer();
    dispatcher_.stop(); // a request waiting for the message thread gives up now, rather than in two seconds
    if (started_)
    {
        server_.stop();
        log::info("port", "stopped", { { "port", static_cast<std::int64_t>(server_.port()) } });
    }
}

bool Service::start(int port)
{
    if (!server_.start(port))
    {
        log::warn("port", "port_taken",
                  { { "port", static_cast<std::int64_t>(port) },
                    { "message", "Another program listens on 127.0.0.1:" + std::to_string(port) + ", so agents cannot reach this copy." } });
        return false;
    }
    started_ = true;
    startTimerHz(10);
    log::info("port", "started",
              { { "port", static_cast<std::int64_t>(server_.port()) },
                { "mode", port_.options().mode },
                { "mcp", "http://127.0.0.1:" + std::to_string(server_.port()) + "/mcp" } });
    return true;
}

void Service::timerCallback()
{
    port_.poll();
}

} // namespace cygnus::agent
