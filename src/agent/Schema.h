#pragma once

#include "core/Operation.h"

#include <juce_core/juce_core.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The one description of what agents can say: each operation's fields and an example, and the shapes of the port's
// requests. The MCP tools' input schemas, `GET /` help, `GET /describe` and the checks on every request are all made from
// it, so none of them can drift from another.
//
// A new operation is one entry in operationSchemas() (Schema.cpp), beside its reader and writer in src/files/ProjectJson.cpp.
// The tests fail until it has one.
namespace cygnus::agent {

// What a field holds, as JSON.
enum class Type : std::uint8_t
{
    text,      // a string
    whole,     // an integer
    number,    // any number
    flag,      // true or false
    value,     // text, a number, or true or false: what `set` puts in a property
    note,      // a MIDI note: a number from 0 to 127, or a name such as "C4" (60) or "F#2"
    object,    // an object of the fields in `shape`
    list,      // a list of `items`; of objects of `shape` when they are objects
    operation, // one operation, as listed in operationSchemas(), told apart by its "op"
    numbers,   // an object of numbers by name: an instrument's or a block's settings
};

struct Shape;

struct Field
{
    std::string name;
    Type type = Type::text;
    std::string about;
    bool required = false;
    bool nullable = false;             // JSON null stands for "none", as the project's writer writes it
    const Shape* shape = nullptr;      // an object's fields, or the fields of a list's objects
    Type items = Type::object;         // what a list holds
    std::vector<std::string> choices;  // the only words it may be
    std::string pattern;               // what text must look like, as a regular expression, such as "^track:[0-9]+$"
    std::optional<double> minimum, maximum;
};

struct Shape
{
    std::vector<Field> fields;
    const Field* find(std::string_view name) const;
};

// An operation as agents write it: {"op": name, ...fields}.
struct OperationSchema
{
    std::string name; // operationName(): never changes
    std::string about;
    Shape shape;      // its fields besides "op"
    std::string example;
};

// Every operation, in the order of the Operation variant.
const std::vector<OperationSchema>& operationSchemas();
const OperationSchema* operationSchema(std::string_view name);

// Fields that several requests share.
Field refField(std::string name, Kind kind, std::string about, bool required = true);
Field authorField();

// JSON Schema, dialect 2020-12, for a request's shape and for one operation.
juce::var jsonSchema(const Shape& shape);
juce::var jsonSchema(const OperationSchema& operation);

// Checks a request against its shape before anything is done with it: every key known, every required one there, each of
// the right type, each operation in a list against its own fields. The message says where: "operations[2].region.notes[0]".
std::optional<Error> check(const juce::var& value, const Shape& shape);

// Reads a note given as a number or as a name: "C4" is 60, middle C; "A#3", "Bb3" and "a#3" are 58.
std::optional<int> noteNumber(const juce::var& value);

// Everything an agent needs to write operations: each operation with its fields and example, the properties `set`
// changes, the instruments and the grid's blocks from the catalog with their settings and ports, the scales and the error
// codes.
juce::var describeOperations();

// The fields of a shape as JSON, for describe: name, type, whether needed, what it is, and the fields of its objects.
juce::var describeShape(const Shape& shape);

// The fields of a shape as lines of help, each indented by `indent`.
std::string helpLines(const Shape& shape, const std::string& indent);

// The words a refusal can carry, for documents and help.
const std::vector<std::string_view>& errorCodes();

} // namespace cygnus::agent
