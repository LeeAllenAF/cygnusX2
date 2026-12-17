#include "app/Studio.h"

#include "core/Log.h"

namespace cygnus {

namespace {

constexpr int timerHz = 20;
constexpr int metricsEvery = 10 * timerHz; // every ten seconds

} // namespace

Studio::Studio(bool withDevices)
{
    history_.listen([this](const Change&) { engine_.update(project_); });
    history_.apply({ AddTrack { 0, TrackKind::instrument, -1, "Synth", "test-synth" }, AddTrack { 0, TrackKind::instrument, -1, "Kit", "test-kit" } },
                   Author { Author::Who::system, {} }, "The demo tracks");

    if (withDevices)
    {
        const auto settings = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("CygnusX2").getChildFile("devices.xml");
        host_ = std::make_unique<io::AudioHost>(engine_, settings);
        problem_ = host_->open();
        host_->setTrackToPlay(synthTrack);
    }
    startTimerHz(timerHz);
}

Studio::~Studio()
{
    stopTimer();
    host_.reset(); // the device stops calling the engine before the engine goes
}

void Studio::playOrStop()
{
    if (engine_.readout().playing)
        engine_.stop();
    else
        engine_.play();
}

void Studio::backToStart()
{
    engine_.locate(0);
}

void Studio::toggleClick()
{
    click_ = !click_;
    engine_.setClick(click_);
}

void Studio::timerCallback()
{
    engine_.tidy();
    if (engine_.needsUpdate())
        engine_.update(project_); // the device changed

    // How the audio is doing, in the log, so an agent can tell without anyone listening.
    if (host_ && ++sinceMetrics_ >= metricsEvery)
    {
        sinceMetrics_ = 0;
        const auto readout = engine_.readout();
        log::info("audio", "metrics",
                  { { "load", static_cast<double>(readout.load) },
                    { "peak_load", static_cast<double>(readout.peakLoad) },
                    { "overloads", static_cast<std::int64_t>(readout.overloads) },
                    { "blocks", static_cast<std::int64_t>(readout.blocks) },
                    { "xruns", static_cast<std::int64_t>(host_->xruns()) },
                    { "playing", readout.playing } });
        engine_.resetPeak();
    }
}

} // namespace cygnus
