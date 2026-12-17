#pragma once

#include "core/Value.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

// The log: what happened, one JSON object a line, so agents and tests can read it without guessing at a format (see
// .claude/rules/logging-and-telemetry.md). Never write to it from the audio thread: writing can wait on a lock or a file.
namespace cygnus::log {

enum class Level : std::uint8_t
{
    debug,
    info,
    warn,
    error,
};

std::string_view nameOf(Level level);

struct Field
{
    std::string key;
    Value value;
};

struct Entry
{
    std::chrono::system_clock::time_point time;
    Level level = Level::info;
    std::string area;  // such as "edit", "audio", "midi"
    std::string event; // a stable name in snake_case: agents and tests search by it
    std::vector<Field> fields;
};

// One line of JSON, without the line's end: {"time":"2026-12-17T16:02:11.482Z","level":"info","area":...,"event":...,...}
std::string jsonLine(const Entry& entry);

// Where entries go. A sink is called from whichever thread writes, so it guards itself.
class Sink
{
public:
    virtual ~Sink() = default;
    virtual void write(const Entry& entry) = 0;
};

// Keeps entries in memory, for tests and for a window that shows the latest.
class MemorySink final : public Sink
{
public:
    void write(const Entry& entry) override;
    std::vector<Entry> entries() const;
    bool has(std::string_view area, std::string_view event) const;
    void clear();

private:
    mutable std::mutex lock_;
    std::vector<Entry> entries_;
};

// Writes JSON lines to a file of its own in a folder, one file a run, and keeps the folder small: at most `keepFiles`
// files and `keepBytes` bytes in all, the oldest going first. A file that reaches `fileBytes` is followed by a new one.
class FileSink final : public Sink
{
public:
    explicit FileSink(std::filesystem::path folder, std::size_t keepFiles = 10, std::uintmax_t keepBytes = 50u << 20,
                      std::uintmax_t fileBytes = 10u << 20);

    void write(const Entry& entry) override;
    std::filesystem::path file() const;

private:
    void openNext();
    void prune();

    mutable std::mutex lock_;
    std::filesystem::path folder_, file_;
    std::size_t keepFiles_;
    std::uintmax_t keepBytes_, fileBytes_, written_ = 0;
    int part_ = 0;
    std::string stamp_;
    std::ofstream out_;
};

// Where entries go from now on; nothing for nowhere. Until a sink is set, entries are dropped.
void use(std::shared_ptr<Sink> sink);

void write(Level level, std::string area, std::string event, std::vector<Field> fields = {});

inline void debug(std::string area, std::string event, std::vector<Field> fields = {}) { write(Level::debug, std::move(area), std::move(event), std::move(fields)); }
inline void info(std::string area, std::string event, std::vector<Field> fields = {}) { write(Level::info, std::move(area), std::move(event), std::move(fields)); }
inline void warn(std::string area, std::string event, std::vector<Field> fields = {}) { write(Level::warn, std::move(area), std::move(event), std::move(fields)); }
inline void error(std::string area, std::string event, std::vector<Field> fields = {}) { write(Level::error, std::move(area), std::move(event), std::move(fields)); }

} // namespace cygnus::log
