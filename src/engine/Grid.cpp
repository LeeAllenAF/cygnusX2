#include "engine/Grid.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>

namespace cygnus::engine {

namespace {

float gainOf(double decibels)
{
    return decibels <= -120.0 ? 0.0f : static_cast<float>(std::pow(10.0, decibels / 20.0));
}

std::optional<std::string> inRange(std::string_view setting, double value, double low, double high)
{
    if (!std::isfinite(value) || value < low || value > high)
        return std::string { setting } + " is from " + std::to_string(low) + " to " + std::to_string(high) + ".";
    return std::nullopt;
}

std::optional<std::string> unknownSetting(std::string_view kind, std::string_view setting)
{
    return std::string { kind } + " has no setting \"" + std::string { setting } + "\".";
}

// Gain, with a modulation input that moves it: the input at 1 doubles it, at -1 silences it.
class GainBlock final : public Block
{
public:
    std::string_view kind() const override { return "gain"; }
    const std::vector<Port>& inputs() const override { return inputs_; }
    const std::vector<Port>& outputs() const override { return outputs_; }

    std::optional<std::string> set(std::string_view setting, double value) override
    {
        if (setting != "gain")
            return unknownSetting(kind(), setting);
        if (auto problem = inRange(setting, value, -120.0, 24.0))
            return problem;
        gain_ = gainOf(value);
        return std::nullopt;
    }

    void prepare(double, int) override {}

    void process(std::span<const Channels> in, std::span<const Channels> out, int samples) override
    {
        const auto* moving = in[1].data[0];
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < samples; ++i)
                out[0].data[c][i] = in[0].data[c][i] * gain_ * std::max(0.0f, 1.0f + moving[i]);
    }

private:
    std::vector<Port> inputs_ { { "in", Signal::audio, 2 }, { "gain", Signal::modulation, 1 } };
    std::vector<Port> outputs_ { { "out", Signal::audio, 2 } };
    float gain_ = 1.0f;
};

// A stereo echo: time, feedback and how much of the echo is heard.
class DelayBlock final : public Block
{
public:
    std::string_view kind() const override { return "delay"; }
    const std::vector<Port>& inputs() const override { return inputs_; }
    const std::vector<Port>& outputs() const override { return outputs_; }

    std::optional<std::string> set(std::string_view setting, double value) override
    {
        if (setting == "time")
        {
            if (auto problem = inRange(setting, value, 1.0, 2000.0))
                return problem;
            timeMs_ = value;
        }
        else if (setting == "feedback")
        {
            if (auto problem = inRange(setting, value, 0.0, 0.95))
                return problem;
            feedback_ = static_cast<float>(value);
        }
        else if (setting == "mix")
        {
            if (auto problem = inRange(setting, value, 0.0, 1.0))
                return problem;
            mix_ = static_cast<float>(value);
        }
        else
            return unknownSetting(kind(), setting);
        return std::nullopt;
    }

    void prepare(double sampleRate, int) override
    {
        sampleRate_ = sampleRate;
        lines_ = Buffer { 2, static_cast<int>(2.0 * sampleRate) + 1 };
        lines_.clear(lines_.samples());
        at_ = 0;
    }

    void process(std::span<const Channels> in, std::span<const Channels> out, int samples) override
    {
        const auto length = lines_.samples();
        const auto delay = std::clamp(static_cast<int>(timeMs_ * sampleRate_ / 1000.0), 1, length - 1);
        for (int i = 0; i < samples; ++i)
        {
            const auto read = (at_ - delay + length) % length;
            for (int c = 0; c < 2; ++c)
            {
                const auto echo = lines_.channel(c)[read];
                const auto dry = in[0].data[c][i];
                lines_.channel(c)[at_] = dry + echo * feedback_;
                out[0].data[c][i] = dry * (1.0f - mix_) + echo * mix_;
            }
            at_ = (at_ + 1) % length;
        }
    }

private:
    std::vector<Port> inputs_ { { "in", Signal::audio, 2 } };
    std::vector<Port> outputs_ { { "out", Signal::audio, 2 } };
    double sampleRate_ = 48000.0, timeMs_ = 250.0;
    float feedback_ = 0.3f, mix_ = 0.3f;
    Buffer lines_;
    int at_ = 0;
};

// A sine that moves other blocks' settings.
class LfoBlock final : public Block
{
public:
    std::string_view kind() const override { return "lfo"; }
    const std::vector<Port>& inputs() const override { return inputs_; }
    const std::vector<Port>& outputs() const override { return outputs_; }

    std::optional<std::string> set(std::string_view setting, double value) override
    {
        if (setting == "rate")
        {
            if (auto problem = inRange(setting, value, 0.01, 40.0))
                return problem;
            rate_ = value;
        }
        else if (setting == "depth")
        {
            if (auto problem = inRange(setting, value, 0.0, 1.0))
                return problem;
            depth_ = static_cast<float>(value);
        }
        else
            return unknownSetting(kind(), setting);
        return std::nullopt;
    }

    void prepare(double sampleRate, int) override
    {
        sampleRate_ = sampleRate;
        phase_ = 0.0;
    }

    void process(std::span<const Channels>, std::span<const Channels> out, int samples) override
    {
        const auto step = rate_ / sampleRate_;
        for (int i = 0; i < samples; ++i)
        {
            out[0].data[0][i] = depth_ * static_cast<float>(std::sin(2.0 * std::numbers::pi * phase_));
            phase_ += step;
            phase_ -= std::floor(phase_);
        }
    }

private:
    std::vector<Port> inputs_;
    std::vector<Port> outputs_ { { "out", Signal::modulation, 1 } };
    double sampleRate_ = 48000.0, rate_ = 2.0, phase_ = 0.0;
    float depth_ = 0.5f;
};

} // namespace

std::unique_ptr<Block> makeBlock(std::string_view kind)
{
    if (kind == "gain")
        return std::make_unique<GainBlock>();
    if (kind == "delay")
        return std::make_unique<DelayBlock>();
    if (kind == "lfo")
        return std::make_unique<LfoBlock>();
    return nullptr;
}

std::vector<std::string_view> blockKinds()
{
    return { "gain", "delay", "lfo" };
}

GridSpec GridSpec::through(int points)
{
    GridSpec spec;
    for (int point = 0; point < points; ++point)
        spec.cables.push_back({ { 0, point }, { 0, 0 } });
    return spec;
}

std::variant<std::unique_ptr<Grid>, std::string> Grid::build(const GridSpec& spec, std::vector<Port> points, double sampleRate, int maxBlock)
{
    auto grid = std::unique_ptr<Grid>(new Grid());
    grid->points_ = std::move(points);

    // The blocks, made and set.
    std::map<std::uint32_t, std::size_t> place;
    std::vector<Node> made;
    for (const auto& blockSpec : spec.blocks)
    {
        if (blockSpec.id == 0 || place.contains(blockSpec.id))
            return "Block ids start at 1 and are used once: " + std::to_string(blockSpec.id) + ".";
        auto block = makeBlock(blockSpec.kind);
        if (!block)
            return "There is no block \"" + blockSpec.kind + "\".";
        for (const auto& [setting, value] : blockSpec.settings)
            if (auto problem = block->set(setting, value))
                return *problem;
        block->prepare(sampleRate, maxBlock);
        place[blockSpec.id] = made.size();
        Node node;
        node.feeds.resize(block->inputs().size());
        node.block = std::move(block);
        made.push_back(std::move(node));
    }

    // The cables, each checked at both ends.
    const auto portOf = [&](const End& end, bool asStart) -> std::variant<Port, std::string> {
        if (end.block == 0)
        {
            if (asStart)
            {
                if (end.port < 0 || end.port >= static_cast<int>(grid->points_.size()))
                    return std::string { "The grid has no input point " } + std::to_string(end.port) + ".";
                return grid->points_[static_cast<std::size_t>(end.port)];
            }
            if (end.port != 0)
                return std::string { "The grid has one output." };
            return Port { "out", Signal::audio, 2 };
        }
        const auto found = place.find(end.block);
        if (found == place.end())
            return "There is no block " + std::to_string(end.block) + ".";
        const auto& ports = asStart ? made[found->second].block->outputs() : made[found->second].block->inputs();
        if (end.port < 0 || end.port >= static_cast<int>(ports.size()))
            return "Block " + std::to_string(end.block) + " has no " + (asStart ? "output " : "input ") + std::to_string(end.port) + ".";
        return ports[static_cast<std::size_t>(end.port)];
    };
    std::vector<std::vector<std::size_t>> feedsInto(made.size());
    std::vector<int> waitingFor(made.size(), 0);
    for (const auto& cable : spec.cables)
    {
        const auto from = portOf(cable.from, true);
        if (const auto* problem = std::get_if<std::string>(&from))
            return *problem;
        const auto to = portOf(cable.to, false);
        if (const auto* problem = std::get_if<std::string>(&to))
            return *problem;
        if (std::get<Port>(from).signal != std::get<Port>(to).signal)
            return std::string { "A cable joins audio to audio, or modulation to modulation." };

        const Source source { cable.from.block == 0 ? -1 : static_cast<int>(place[cable.from.block]), cable.from.port };
        if (cable.to.block == 0)
            grid->outputFeeds_.push_back(source);
        else
        {
            const auto target = place[cable.to.block];
            made[target].feeds[static_cast<std::size_t>(cable.to.port)].push_back(source);
            if (source.node >= 0)
            {
                feedsInto[static_cast<std::size_t>(source.node)].push_back(target);
                ++waitingFor[target];
            }
        }
    }

    // Every block after what feeds it. Blocks left over feed each other in a ring.
    std::vector<std::size_t> order, ready;
    for (std::size_t i = 0; i < made.size(); ++i)
        if (waitingFor[i] == 0)
            ready.push_back(i);
    while (!ready.empty())
    {
        const auto next = ready.back();
        ready.pop_back();
        order.push_back(next);
        for (const auto target : feedsInto[next])
            if (--waitingFor[target] == 0)
                ready.push_back(target);
    }
    if (order.size() != made.size())
        return std::string { "Sound on the grid would come back round to where it left." };

    // Renumber the sources by the order of play, and make every buffer.
    std::vector<int> newPlace(made.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        newPlace[order[i]] = static_cast<int>(i);
    const auto renumber = [&](Source& source) {
        if (source.node >= 0)
            source.node = newPlace[static_cast<std::size_t>(source.node)];
    };
    for (const auto index : order)
    {
        auto node = std::move(made[index]);
        for (auto& feeds : node.feeds)
            std::for_each(feeds.begin(), feeds.end(), renumber);
        for (const auto& port : node.block->inputs())
            node.inputs.emplace_back(port.channels, maxBlock);
        for (const auto& port : node.block->outputs())
            node.outputs.emplace_back(port.channels, maxBlock);
        for (auto& buffer : node.inputs)
            node.inViews.push_back({ buffer.data(), buffer.channels() });
        for (auto& buffer : node.outputs)
            node.outViews.push_back({ buffer.data(), buffer.channels() });
        grid->nodes_.push_back(std::move(node));
    }
    std::for_each(grid->outputFeeds_.begin(), grid->outputFeeds_.end(), renumber);
    return grid;
}

Channels Grid::sourceOf(const Source& source, std::span<const Channels> points) const
{
    if (source.node < 0)
        return points[static_cast<std::size_t>(source.port)];
    return nodes_[static_cast<std::size_t>(source.node)].outViews[static_cast<std::size_t>(source.port)];
}

// Adds a signal into another that may have a different number of channels: mono goes to every channel, many go to one as
// their average, and otherwise channel by channel.
void Grid::addInto(Channels from, float* const* to, int toCount, int samples)
{
    for (int c = 0; c < toCount; ++c)
    {
        if (toCount == 1 && from.count > 1)
        {
            const auto share = 1.0f / static_cast<float>(from.count);
            for (int s = 0; s < from.count; ++s)
                for (int i = 0; i < samples; ++i)
                    to[0][i] += from.data[s][i] * share;
            continue;
        }
        const auto* source = from.data[c % from.count];
        for (int i = 0; i < samples; ++i)
            to[c][i] += source[i];
    }
}

void Grid::process(std::span<const Channels> points, Channels out, int samples)
{
    for (auto& node : nodes_)
    {
        for (std::size_t input = 0; input < node.inputs.size(); ++input)
        {
            node.inputs[input].clear(samples);
            for (const auto& source : node.feeds[input])
                addInto(sourceOf(source, points), node.inputs[input].data(), node.inputs[input].channels(), samples);
        }
        node.block->process(node.inViews, node.outViews, samples);
    }
    for (int c = 0; c < out.count; ++c)
        std::fill_n(out.data[c], samples, 0.0f);
    for (const auto& source : outputFeeds_)
        addInto(sourceOf(source, points), out.data, out.count, samples);
}

} // namespace cygnus::engine
