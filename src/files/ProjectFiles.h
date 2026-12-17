#pragma once

#include "core/History.h"
#include "core/Project.h"

#include <juce_core/juce_core.h>

#include <optional>
#include <variant>

// Projects on disk. The core keeps no files and uses no JUCE; this layer turns a project and its operations into JSON
// with JUCE's well-tested reader and writer, and keeps the folder a project lives in.
namespace cygnus::files {

// The project file's format. A new version comes with a way to read every older one: saved work keeps loading.
inline constexpr int formatVersion = 1;

juce::var toJson(const Project& project);
std::variant<Project, Error> projectFromJson(const juce::var& json);

juce::var toJson(const Operation& operation);
std::variant<Operation, Error> operationFromJson(const juce::var& json);

// A project lives in a folder: project.json, journal.jsonl with every change since it was saved, and audio/ with its
// recordings. Saving writes project.json whole, then empties the journal.
std::optional<Error> save(const Project& project, const juce::File& folder);

struct Opened
{
    Project project;
    int replayed = 0;                         // changes found in the journal and applied: work a crash would have lost
    std::optional<Error> journalProblem;      // where the journal could not be followed further, if anywhere
};

// Reads project.json, then applies what the journal holds since.
std::variant<Opened, Error> open(const juce::File& folder);

// Writes each change to a project folder's journal as it happens. Listen to a History with it.
class Journal
{
public:
    explicit Journal(const juce::File& folder);
    void record(const Change& change);

private:
    juce::File file_;
};

} // namespace cygnus::files
