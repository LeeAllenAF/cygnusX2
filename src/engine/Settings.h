#pragma once

#include "core/Catalog.h"

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace cygnus::engine {

// The settings of an instrument or a block, in the order the catalog lists them. The message thread sets them while the
// audio thread reads them: each is an atomic, so moving a knob never waits, locks, or rebuilds anything.
class SettingValues
{
public:
    explicit SettingValues(const ModuleInfo& module) : module_(&module), values_(std::make_unique<std::atomic<double>[]>(module.settings.size()))
    {
        for (std::size_t i = 0; i < module.settings.size(); ++i)
            values_[i].store(module.settings[i].standard);
    }

    // On the message thread. Returns why it cannot be set, or nothing.
    std::optional<std::string> set(std::string_view name, double value)
    {
        for (std::size_t i = 0; i < module_->settings.size(); ++i)
            if (module_->settings[i].name == name)
            {
                if (auto problem = problemWith(module_->settings[i], value); !problem.empty())
                    return problem;
                values_[i].store(value, std::memory_order_relaxed);
                return std::nullopt;
            }
        return std::string { module_->name } + " has no setting \"" + std::string { name } + "\".";
    }

    void setAll(const Settings& settings)
    {
        for (std::size_t i = 0; i < module_->settings.size(); ++i)
            values_[i].store(valueOf(*module_, settings, module_->settings[i].name), std::memory_order_relaxed);
    }

    // On the audio thread: the setting at its place in the catalog.
    double operator[](std::size_t index) const { return values_[index].load(std::memory_order_relaxed); }

    const ModuleInfo& module() const { return *module_; }

private:
    const ModuleInfo* module_;
    std::unique_ptr<std::atomic<double>[]> values_;
};

} // namespace cygnus::engine
