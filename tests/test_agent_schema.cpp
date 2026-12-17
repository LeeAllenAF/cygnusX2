#include "agent_rig.h"

#include "agent/Schema.h"
#include "files/ProjectFiles.h"

#include <catch2/catch_test_macros.hpp>

#include <utility>

using namespace cygnus;
using namespace cygnus::agent;
using cygnus::testing::exampleProject;

namespace {

// The name of each alternative of the Operation variant, in order, made from a default one of each.
template <std::size_t... I>
std::vector<std::string> variantNames(std::index_sequence<I...>)
{
    return { std::string { operationName(Operation { std::in_place_index<I> }) }... };
}

juce::var parsed(const std::string& text)
{
    std::string problem;
    auto value = json::parse(text, problem);
    INFO(problem);
    REQUIRE(value.has_value());
    return *value;
}

// A shape that holds one operation, to check one on its own.
const Shape& oneOperation()
{
    static const Shape shape { { Field { .name = "operation", .type = Type::operation, .about = "one", .required = true } } };
    return shape;
}

} // namespace

TEST_CASE("Every operation has an entry in the description, in the variant's order", "[agent][schema]")
{
    const auto names = variantNames(std::make_index_sequence<std::variant_size_v<Operation>> {});
    const auto& schemas = operationSchemas();
    REQUIRE(schemas.size() == std::variant_size_v<Operation>);
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        INFO(names[i]);
        CHECK(schemas[i].name == names[i]);
        CHECK(operationSchema(names[i]) == &schemas[i]);
        CHECK_FALSE(schemas[i].about.empty());
        CHECK_FALSE(schemas[i].example.empty());
    }
}

TEST_CASE("Every example passes its own check, reads through the project's reader, and applies", "[agent][schema]")
{
    for (const auto& schema : operationSchemas())
    {
        INFO(schema.name << ": " << schema.example);
        const auto example = parsed(schema.example);
        CHECK(example["op"].toString().toStdString() == schema.name);

        auto wrapped = json::Object().set("operation", example);
        const auto problem = check(wrapped, oneOperation());
        CHECK_FALSE(problem.has_value());
        if (problem)
            FAIL(problem->message);

        const auto read = readOperation(example);
        REQUIRE(std::holds_alternative<Operation>(read));
        const auto& operation = std::get<Operation>(read);
        CHECK(operationName(operation) == schema.name);

        auto project = exampleProject();
        const auto applied = applyTo(project, operation);
        if (applied.error)
            FAIL(applied.error->code + ": " + applied.error->message);

        // As applied, it is written and read back the same: what events and the journal carry agrees with the description.
        const auto again = files::operationFromJson(files::toJson(applied.done));
        REQUIRE(std::holds_alternative<Operation>(again));
        CHECK(operationName(std::get<Operation>(again)) == schema.name);
    }
}

TEST_CASE("The checks refuse unknown keys, missing fields and wrong types, and say where", "[agent][schema]")
{
    const auto bad = [](const std::string& text) {
        auto wrapped = json::Object().set("operation", parsed(text));
        return check(wrapped, oneOperation());
    };

    auto problem = bad(R"({"op": "add-track", "kind": "instrument", "colour": 3})");
    REQUIRE(problem);
    CHECK(problem->code == "unknown-key");
    CHECK(problem->message.find("\"colour\"") != std::string::npos);

    problem = bad(R"({"op": "add-region", "track": "track:1", "region": {"start": 0, "length": 960, "notes": [{"at": 0, "length": 1, "pitch": 60, "velocity": 1}]}})");
    REQUIRE(problem);
    CHECK(problem->code == "unknown-key");
    CHECK(problem->message.starts_with("operation (add-region).region.notes[0]"));

    problem = bad(R"({"op": "add-track"})");
    REQUIRE(problem);
    CHECK(problem->code == "missing");

    problem = bad(R"({"op": "set-tempo", "at": 0, "bpm": "fast"})");
    REQUIRE(problem);
    CHECK(problem->code == "bad-value");

    problem = bad(R"({"op": "set-tempo", "at": 0, "bpm": 5000})");
    REQUIRE(problem);
    CHECK(problem->code == "out-of-range");

    problem = bad(R"({"op": "add-track", "kind": "video"})");
    REQUIRE(problem);
    CHECK(problem->code == "bad-value");

    problem = bad(R"({"op": "play-a-tune"})");
    REQUIRE(problem);
    CHECK(problem->code == "bad-value");

    // JSON's null stands for "none" where the project writes it so.
    CHECK_FALSE(bad(R"({"op": "add-group", "name": "Keys", "parent": null})"));
}

TEST_CASE("A new region or recording may leave out its id, and gets the next free one", "[agent][schema]")
{
    auto project = exampleProject();
    const auto next = project.nextId;
    const auto read = readOperation(parsed(R"({"op": "add-region", "track": "track:1", "region": {"start": 3840, "length": 960, "notes": []}})"));
    REQUIRE(std::holds_alternative<Operation>(read));
    CHECK(std::get<AddRegion>(std::get<Operation>(read)).region.id == 0);
    const auto applied = applyTo(project, std::get<Operation>(read));
    REQUIRE_FALSE(applied.error);
    CHECK(std::get<AddRegion>(applied.done).region.id == next);

    // An id that is given is kept, and the reader's own errors come back as bad-value.
    const auto wrong = readOperation(parsed(R"({"op": "remove-track", "id": "bus:4"})"));
    REQUIRE(std::holds_alternative<Error>(wrong));
    CHECK(std::get<Error>(wrong).code == "bad-value");
}

TEST_CASE("Tools' input schemas are JSON Schema, with apply's items naming every operation", "[agent][schema]")
{
    const Shape apply { { Field { .name = "operations", .type = Type::list, .about = "x", .required = true, .items = Type::operation } } };
    const auto schema = jsonSchema(apply);
    CHECK(schema["type"].toString() == "object");
    CHECK(static_cast<bool>(schema["additionalProperties"]) == false);
    // Named rather than spelled out, to keep the tool list small: describe gives each operation's fields.
    const auto& items = schema["properties"]["operations"]["items"];
    CHECK(items["required"].indexOf("op") >= 0);
    const auto& names = items["properties"]["op"]["enum"];
    REQUIRE(names.size() == static_cast<int>(std::variant_size_v<Operation>));
    for (int i = 0; i < names.size(); ++i)
        CHECK(names[i].toString().toStdString() == operationSchemas()[static_cast<std::size_t>(i)].name);
    CHECK(juce::JSON::toString(schema, true).length() < 4000);

    // One operation's own schema is spelled out and closed.
    const auto one = jsonSchema(*operationSchema("connect"));
    CHECK(one["properties"]["op"]["const"].toString() == "connect");
    CHECK(static_cast<bool>(one["additionalProperties"]) == false);
    CHECK(static_cast<bool>(one["properties"]["cable"]["properties"]["from"]["additionalProperties"]) == false);
    const auto settings = jsonSchema(*operationSchema("add-block"))["properties"]["block"]["properties"]["settings"];
    CHECK(settings["additionalProperties"]["type"].toString() == "number");
    // A nested object is closed too, and a nullable reference may be null.
    const auto track = jsonSchema(*operationSchema("restore-track"))["properties"]["track"];
    CHECK(static_cast<bool>(track["additionalProperties"]) == false);
    CHECK(track["properties"]["group"]["type"].indexOf("null") >= 0);
}

TEST_CASE("Notes are read from numbers and names", "[agent][schema]")
{
    CHECK(noteNumber(60) == 60);
    CHECK(noteNumber("C4") == 60);
    CHECK(noteNumber("A4") == 69);
    CHECK(noteNumber("A#3") == 58);
    CHECK(noteNumber("Bb3") == 58);
    CHECK(noteNumber("c-1") == 0);
    CHECK(noteNumber("G9") == 127);
    CHECK_FALSE(noteNumber("G#9"));
    CHECK_FALSE(noteNumber("H2"));
    CHECK_FALSE(noteNumber(128));
    CHECK_FALSE(noteNumber("60"));
    CHECK_FALSE(noteNumber(true));
}

TEST_CASE("describe lists the operations, properties, instruments, blocks and error codes", "[agent][schema]")
{
    const auto described = describeOperations();
    CHECK(described["operations"].size() == static_cast<int>(std::variant_size_v<Operation>));
    CHECK(described["properties"].size() == static_cast<int>(propertyRules().size()));
    REQUIRE(described["instruments"].size() == static_cast<int>(instrumentCatalog().size()));
    const auto& kit = described["instruments"][1];
    CHECK(kit["kind"].toString() == "test-kit");
    CHECK(kit["outputs"].size() == 4);
    CHECK(kit["settings"][1]["name"].toString() == "outputs");
    CHECK(static_cast<bool>(kit["settings"][1]["shapesOutputs"]));
    REQUIRE(described["blocks"].size() == static_cast<int>(blockCatalog().size()));
    const auto& gain = described["blocks"][0];
    CHECK(gain["kind"].toString() == "gain");
    CHECK(gain["inputs"][1]["signal"].toString() == "modulation");
    CHECK(gain["settings"][0]["unit"].toString() == "dB");
    CHECK(described["errors"].indexOf("changed-since") >= 0);
    CHECK(described["operations"][0]["example"]["op"].toString() == "add-track");
}
