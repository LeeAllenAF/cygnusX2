#include "core/Catalog.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace cygnus {

namespace {

const PortInfo stereo { "out", PortSignal::audio, 2 };

} // namespace

const std::vector<ModuleInfo>& instrumentCatalog()
{
    static const std::vector<ModuleInfo> instruments {
        { "test-synth", "Test synth", "A plain synth to try the engine with: a sine and a softer octave above, with a short attack and release.",
          {
              { "level", "dB", -60.0, 6.0, 0.0, false, false, "How loud it plays" },
              { "attack", "ms", 0.5, 2000.0, 5.0, false, false, "How long a note takes to rise" },
              { "release", "ms", 5.0, 5000.0, 250.0, false, false, "How long a note takes to fade once let go" },
              { "octave", "", 0.0, 1.0, 0.3, false, false, "How much of the octave above sounds with each note" },
          },
          {},
          {} },
        { "test-kit", "Test kit", "Four drums made from sines and noise, on notes 36 (kick), 38 (snare), 42 (hat) and 39 (clap), each pad to an output.",
          {
              { "level", "dB", -60.0, 6.0, 0.0, false, false, "How loud it plays" },
              { "outputs", "", 1.0, 4.0, 4.0, true, true, "How many outputs: pad n plays on output n, counted round" },
          },
          {},
          {} },
    };
    return instruments;
}

const std::vector<ModuleInfo>& blockCatalog()
{
    static const std::vector<ModuleInfo> blocks {
        { "gain", "Gain", "Turns the sound up or down. Its modulation input at 1 doubles it, at -1 silences it.",
          { { "gain", "dB", -120.0, 24.0, 0.0, false, false, "The gain" } },
          { { "in", PortSignal::audio, 2 }, { "gain", PortSignal::modulation, 1 } },
          { stereo } },
        { "delay", "Delay", "A stereo echo.",
          {
              { "time", "ms", 1.0, 2000.0, 250.0, false, false, "The time between echoes" },
              { "feedback", "", 0.0, 0.95, 0.3, false, false, "How much of each echo comes back" },
              { "mix", "", 0.0, 1.0, 0.3, false, false, "How much of the echo is heard, against the dry sound" },
          },
          { { "in", PortSignal::audio, 2 } },
          { stereo } },
        { "lfo", "LFO", "A sine that moves other blocks' settings.",
          {
              { "rate", "Hz", 0.01, 40.0, 2.0, false, false, "How many cycles a second" },
              { "depth", "", 0.0, 1.0, 0.5, false, false, "How far it swings" },
          },
          {},
          { { "out", PortSignal::modulation, 1 } } },
    };
    return blocks;
}

const ModuleInfo* instrumentCalled(std::string_view kind)
{
    const auto& all = instrumentCatalog();
    const auto found = std::find_if(all.begin(), all.end(), [&](const ModuleInfo& module) { return module.kind == kind; });
    return found == all.end() ? nullptr : &*found;
}

const ModuleInfo* blockCalled(std::string_view kind)
{
    const auto& all = blockCatalog();
    const auto found = std::find_if(all.begin(), all.end(), [&](const ModuleInfo& module) { return module.kind == kind; });
    return found == all.end() ? nullptr : &*found;
}

const SettingInfo* settingOf(const ModuleInfo& module, std::string_view name)
{
    const auto found = std::find_if(module.settings.begin(), module.settings.end(), [&](const SettingInfo& setting) { return setting.name == name; });
    return found == module.settings.end() ? nullptr : &*found;
}

double valueOf(const ModuleInfo& module, const Settings& settings, std::string_view name)
{
    const auto* setting = settingOf(module, name);
    if (setting == nullptr)
        return 0.0;
    // Edits are checked, but a file is not: a value outside the setting's range, such as a kit with no outputs, counts as
    // the standard rather than reaching the sound.
    if (const auto found = settings.find(std::string { name }); found != settings.end() && problemWith(*setting, found->second).empty())
        return found->second;
    return setting->standard;
}

std::string problemWith(const SettingInfo& setting, double value)
{
    if (!std::isfinite(value) || value < setting.low || value > setting.high || (setting.whole && value != std::floor(value)))
    {
        std::ostringstream text;
        text << setting.name << " is " << (setting.whole ? "a whole number " : "") << "from " << setting.low << " to " << setting.high
             << (setting.unit.empty() ? "" : " ") << setting.unit << ".";
        return text.str();
    }
    return {};
}

std::vector<PortInfo> instrumentOutputs(const ModuleInfo& instrument, const Settings& settings)
{
    if (instrument.kind == "test-kit")
    {
        static const std::string pads[] { "Kick", "Snare", "Hat", "Clap" };
        const auto count = static_cast<int>(valueOf(instrument, settings, "outputs"));
        std::vector<PortInfo> outputs;
        for (int i = 0; i < count; ++i)
            outputs.push_back({ count == 1 ? std::string { "Out" } : pads[i % 4], PortSignal::audio, 2 });
        return outputs;
    }
    return { { "Out", PortSignal::audio, 2 } };
}

} // namespace cygnus
