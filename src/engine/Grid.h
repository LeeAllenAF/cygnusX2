#pragma once

#include "engine/Buffer.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// The grid: effects joined by cables, the flexible way to route, chain and modulate them (decided 2026-12-17). Every track,
// bus and the master has one. A track's grid has an input point for each output of its instrument; a bus's and the
// master's have one stereo input. Each grid has one stereo output.
namespace cygnus::engine {

enum class Signal : std::uint8_t
{
    audio,
    modulation, // one channel, about -1 to 1, that moves a setting of another block
};

struct Port
{
    std::string name;
    Signal signal = Signal::audio;
    int channels = 2;
};

// The samples of one port.
struct Channels
{
    float* const* data = nullptr;
    int count = 0;
};

// An effect, or a source of modulation, as the catalog (core/Catalog.h) describes it. prepare() is called on the message
// thread before it plays; set() on the message thread at any time, since settings are atomics; process() on the audio
// thread, where it never allocates, locks or waits.
class Block
{
public:
    virtual ~Block() = default;

    virtual std::string_view kind() const = 0;
    virtual const std::vector<Port>& inputs() const = 0;
    virtual const std::vector<Port>& outputs() const = 0;

    // Changes a setting, or says why it cannot.
    virtual std::optional<std::string> set(std::string_view setting, double value) = 0;
    virtual void prepare(double sampleRate, int maxBlock) = 0;

    // A modulation input that nothing feeds holds zeros.
    virtual void process(std::span<const Channels> in, std::span<const Channels> out, int samples) = 0;
};

std::unique_ptr<Block> makeBlock(std::string_view kind);
std::vector<std::string_view> blockKinds();

// What a grid is made of, as plain data: the engine's copy of a GridLayout in the project.
struct BlockSpec
{
    std::uint64_t id = 0; // not 0, which stands for the grid itself
    std::string kind;
    std::vector<std::pair<std::string, double>> settings;
};

// One end of a cable: a port of a block. Block 0 is the grid itself: as a cable's start, one of its input points; as its
// end, its output.
struct End
{
    std::uint64_t block = 0;
    int port = 0;
};

struct Cable
{
    End from;
    End to;
};

struct GridSpec
{
    std::vector<BlockSpec> blocks;
    std::vector<Cable> cables;

    // Every input point straight to the output: what a grid is before anything is put on it.
    static GridSpec through(int points);
};

// A grid made ready to play: its blocks in an order where each comes after everything that feeds it, with every buffer
// it needs made in advance. Built on the message thread.
class Grid
{
public:
    // Builds it, or says why it cannot be built: a block that does not exist, a port that does not, a cable whose ends
    // carry different signals, or sound that would come back round to where it left.
    static std::variant<std::unique_ptr<Grid>, std::string> build(const GridSpec& spec, std::vector<Port> points, double sampleRate, int maxBlock);

    // Plays a block of samples. `points` holds the samples at the input points, in order; `out` gets the stereo result.
    void process(std::span<const Channels> points, Channels out, int samples);

    const std::vector<Port>& points() const { return points_; }

    // Moves a block's setting while the grid plays, on the message thread. Returns why it cannot, or nothing.
    std::optional<std::string> set(std::uint64_t block, std::string_view setting, double value);

private:
    // Where an input's samples come from: a block's output, or (node -1) an input point of the grid.
    struct Source
    {
        int node = -1;
        int port = 0;
    };

    struct Node
    {
        std::uint64_t id = 0;
        std::unique_ptr<Block> block;
        std::vector<Buffer> inputs, outputs;
        std::vector<std::vector<Source>> feeds; // for each input, what is added into it
        std::vector<Channels> inViews, outViews;
    };

    Channels sourceOf(const Source& source, std::span<const Channels> points) const;
    static void addInto(Channels from, float* const* to, int toCount, int samples);

    std::vector<Port> points_;
    std::vector<Node> nodes_; // in the order they are played
    std::vector<Source> outputFeeds_;
};

} // namespace cygnus::engine
