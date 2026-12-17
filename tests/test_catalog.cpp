#include "core/Catalog.h"
#include "engine/Grid.h"
#include "engine/Instrument.h"

#include <catch2/catch_test_macros.hpp>

#include <set>
#include <string>

using namespace cygnus;
using namespace cygnus::engine;

namespace {

void checkModule(const ModuleInfo& module)
{
    INFO(module.kind);
    CHECK_FALSE(module.name.empty());
    CHECK_FALSE(module.about.empty());
    std::set<std::string_view> names;
    for (const auto& setting : module.settings)
    {
        INFO(setting.name);
        CHECK(names.insert(setting.name).second);
        CHECK(setting.low < setting.high);
        CHECK(problemWith(setting, setting.standard).empty());
        CHECK(problemWith(setting, setting.low).empty());
        CHECK(problemWith(setting, setting.high).empty());
        CHECK_FALSE(problemWith(setting, setting.high + 1.0).empty());
        CHECK_FALSE(setting.about.empty());
    }
}

std::vector<PortInfo> infoOf(const std::vector<Port>& ports)
{
    std::vector<PortInfo> infos;
    for (const auto& port : ports)
        infos.push_back({ port.name, port.signal == Signal::audio ? PortSignal::audio : PortSignal::modulation, port.channels });
    return infos;
}

} // namespace

TEST_CASE("Every module in the catalog is named once, and its settings make sense", "[catalog]")
{
    std::set<std::string_view> kinds;
    for (const auto& module : instrumentCatalog())
    {
        CHECK(kinds.insert(module.kind).second);
        checkModule(module);
    }
    for (const auto& module : blockCatalog())
    {
        CHECK(kinds.insert(module.kind).second);
        checkModule(module);
        CHECK_FALSE(module.outputs.empty());
    }
}

TEST_CASE("The engine's instruments are as the catalog describes them", "[catalog][engine]")
{
    for (const auto& module : instrumentCatalog())
    {
        INFO(module.kind);
        const auto instrument = makeInstrument(module.kind);
        REQUIRE(instrument);
        std::vector<PortInfo> outputs;
        for (const auto& output : instrument->outputs())
            outputs.push_back({ output.name, PortSignal::audio, output.channels });
        CHECK(outputs == instrumentOutputs(module, {}));
        for (const auto& setting : module.settings)
            if (!setting.shapesOutputs)
            {
                CHECK_FALSE(instrument->set(setting.name, setting.low));
                CHECK(instrument->set(setting.name, setting.high + 1.0));
            }
        CHECK(instrument->set("no-such-setting", 0.0));
    }
}

TEST_CASE("A kit's outputs follow its settings", "[catalog][engine]")
{
    const auto& kit = *instrumentCalled("test-kit");
    for (int count = 1; count <= 4; ++count)
    {
        const Settings settings { { "outputs", count } };
        const auto made = makeInstrument("test-kit", settings);
        REQUIRE(made);
        CHECK(static_cast<int>(made->outputs().size()) == count);
        CHECK(instrumentOutputs(kit, settings).size() == static_cast<std::size_t>(count));
    }
    CHECK(instrumentOutputs(kit, { { "outputs", 1 } })[0].name == "Out");
    // A value outside the range, as a file might hold, counts as the standard.
    CHECK(valueOf(kit, { { "outputs", 0 } }, "outputs") == 4.0);
    CHECK(instrumentOutputs(kit, { { "outputs", 2.5 } }).size() == 4);
    CHECK(instrumentOutputs(kit, { { "outputs", 2 } })[1].name == "Snare");
}

TEST_CASE("The engine's blocks are as the catalog describes them", "[catalog][grid]")
{
    for (const auto& module : blockCatalog())
    {
        INFO(module.kind);
        const auto block = makeBlock(module.kind);
        REQUIRE(block);
        CHECK(block->kind() == module.kind);
        CHECK(infoOf(block->inputs()) == module.inputs);
        CHECK(infoOf(block->outputs()) == module.outputs);
        for (const auto& setting : module.settings)
        {
            CHECK_FALSE(block->set(setting.name, setting.standard));
            CHECK(block->set(setting.name, setting.low - 1.0));
        }
        CHECK(block->set("no-such-setting", 0.0));
    }
    CHECK(blockKinds().size() == blockCatalog().size());
}
