#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

// The catalog: every instrument and every grid block there is, as data. What each is called, the settings it has with
// their units, ranges and defaults, and its ports. The model checks edits against it, agents read it as their schema, the
// interface will draw from it, and the engine's implementations are tested to match it. Adding an instrument or an effect
// is an entry here and its sound in src/engine.
namespace cygnus {

struct SettingInfo
{
    std::string_view name;  // saved, and used by agents: never change one
    std::string_view unit;  // "dB", "ms", "Hz", "" for a plain number
    double low = 0.0;
    double high = 1.0;
    double standard = 0.0;  // what it is until set
    bool whole = false;     // whole numbers only
    bool shapesOutputs = false; // changing it changes the instrument's outputs, so its grid's points
    std::string_view about;
};

enum class PortSignal : unsigned char
{
    audio,
    modulation, // one channel, about -1 to 1, that moves a setting of another block
};

struct PortInfo
{
    std::string name;
    PortSignal signal = PortSignal::audio;
    int channels = 2;

    bool operator==(const PortInfo&) const = default;
};

struct ModuleInfo
{
    std::string_view kind; // saved, and used by agents: never change one
    std::string_view name; // shown to people
    std::string_view about;
    std::vector<SettingInfo> settings;
    std::vector<PortInfo> inputs;  // a block's; an instrument takes notes
    std::vector<PortInfo> outputs; // a block's; an instrument's come from instrumentOutputs()
};

// A module's settings as saved: only those set; the rest are at their standard.
using Settings = std::map<std::string, double>;

const std::vector<ModuleInfo>& instrumentCatalog();
const std::vector<ModuleInfo>& blockCatalog();
const ModuleInfo* instrumentCalled(std::string_view kind);
const ModuleInfo* blockCalled(std::string_view kind);
const SettingInfo* settingOf(const ModuleInfo& module, std::string_view name);

// A setting's value: as saved, or its standard if it was never set or is outside its range.
double valueOf(const ModuleInfo& module, const Settings& settings, std::string_view name);

// Why a value does not suit a setting, or nothing.
std::string problemWith(const SettingInfo& setting, double value);

// An instrument's outputs, which may depend on its settings: a kit set to two outputs has two.
std::vector<PortInfo> instrumentOutputs(const ModuleInfo& instrument, const Settings& settings);

} // namespace cygnus
