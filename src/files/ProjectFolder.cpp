#include "files/ProjectFiles.h"

#include "core/Log.h"

namespace cygnus::files {

namespace {

constexpr const char* projectFileName = "project.json";
constexpr const char* journalFileName = "journal.jsonl";
constexpr const char* audioFolderName = "audio";

std::string pathOf(const juce::File& file)
{
    return file.getFullPathName().toStdString();
}

std::int64_t count(std::size_t size)
{
    return static_cast<std::int64_t>(size);
}

} // namespace

std::optional<Error> save(const Project& project, const juce::File& folder)
{
    if (!folder.createDirectory() || !folder.getChildFile(audioFolderName).createDirectory())
        return Error { "could-not-write", "The folder " + pathOf(folder) + " could not be made." };

    // Written beside the old file first, then moved over it, so a failure halfway leaves the last save whole.
    const auto target = folder.getChildFile(projectFileName);
    const auto saving = folder.getChildFile(juce::String { projectFileName } + ".saving");
    if (!saving.replaceWithText(juce::JSON::toString(toJson(project)), false, false, "\n") || !saving.moveFileTo(target))
    {
        saving.deleteFile();
        log::error("files", "save_failed", { { "folder", pathOf(folder) } });
        return Error { "could-not-write", "The project could not be written to " + pathOf(target) + "." };
    }
    folder.getChildFile(journalFileName).deleteFile();
    log::info("files", "saved", { { "folder", pathOf(folder) }, { "tracks", count(project.tracks.size()) } });
    return std::nullopt;
}

std::variant<Opened, Error> open(const juce::File& folder)
{
    const auto file = folder.getChildFile(projectFileName);
    if (!file.existsAsFile())
        return Error { "not-found", "There is no project in " + pathOf(folder) + "." };

    juce::var json;
    if (const auto parsed = juce::JSON::parse(file.loadFileAsString(), json); parsed.failed())
        return Error { "bad-file", "The project file could not be read: " + parsed.getErrorMessage().toStdString() };
    auto read = projectFromJson(json);
    if (auto* problem = std::get_if<Error>(&read))
    {
        log::error("files", "open_failed", { { "folder", pathOf(folder) }, { "code", problem->code }, { "message", problem->message } });
        return *problem;
    }

    // The journal holds every change made since the last save: replayed in order, they bring back what a crash took.
    Opened opened { std::get<Project>(std::move(read)) };
    juce::StringArray lines;
    folder.getChildFile(journalFileName).readLines(lines);
    for (const auto& line : lines)
    {
        if (line.trim().isEmpty())
            continue;
        juce::var change;
        if (juce::JSON::parse(line, change).failed() || change["applied"].getArray() == nullptr)
        {
            opened.journalProblem = Error { "bad-journal", "A line of the journal could not be read; the changes after it are lost." };
            break;
        }
        for (const auto& item : *change["applied"].getArray())
        {
            auto operation = operationFromJson(item);
            auto result = std::holds_alternative<Operation>(operation) ? applyTo(opened.project, std::get<Operation>(operation))
                                                                       : Applied { {}, {}, std::get<Error>(operation) };
            if (result.error)
            {
                opened.journalProblem = Error { "bad-journal", "A change in the journal could not be made again: " + result.error->message };
                break;
            }
        }
        if (opened.journalProblem)
            break;
        ++opened.replayed;
    }

    log::info("files", "opened", { { "folder", pathOf(folder) }, { "tracks", count(opened.project.tracks.size()) }, { "replayed", static_cast<std::int64_t>(opened.replayed) } });
    if (opened.journalProblem)
        log::warn("files", "journal_stopped", { { "folder", pathOf(folder) }, { "message", opened.journalProblem->message } });
    return opened;
}

Journal::Journal(const juce::File& folder) : file_(folder.getChildFile(journalFileName)) {}

void Journal::record(const Change& change)
{
    juce::Array<juce::var> applied;
    for (const auto& operation : change.applied)
        applied.add(toJson(operation));

    auto* object = new juce::DynamicObject();
    object->setProperty("revision", static_cast<juce::int64>(change.revision));
    object->setProperty("what", juce::String { std::string { nameOf(change.what) } });
    object->setProperty("author", juce::String::fromUTF8(toText(change.author).c_str()));
    object->setProperty("label", juce::String::fromUTF8(change.label.c_str()));
    object->setProperty("applied", applied);
    if (!file_.getParentDirectory().createDirectory() || !file_.appendText(juce::JSON::toString(juce::var(object), true) + "\n", false, false, "\n"))
        log::error("files", "journal_failed", { { "file", pathOf(file_) } });
}

} // namespace cygnus::files
