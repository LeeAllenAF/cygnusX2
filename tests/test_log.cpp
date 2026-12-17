#include "core/Log.h"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <regex>

using namespace cygnus;

namespace {

// A folder of its own under the system's temporary folder, gone when the test ends.
struct TemporaryFolder
{
    // ctest runs tests side by side in separate processes, so the name must differ between them, not only within one.
    std::filesystem::path path = std::filesystem::temp_directory_path()
                                 / ("cygnus-log-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TemporaryFolder() { std::filesystem::create_directories(path); }
    ~TemporaryFolder()
    {
        std::error_code ignored;
        std::filesystem::remove_all(path, ignored);
    }
};

std::size_t filesIn(const std::filesystem::path& folder)
{
    std::size_t count = 0;
    for (const auto& item : std::filesystem::directory_iterator(folder))
        count += item.path().extension() == ".jsonl" ? 1 : 0;
    return count;
}

} // namespace

TEST_CASE("A log entry is one line of JSON that agents can read", "[log]")
{
    log::Entry entry;
    entry.time = std::chrono::sys_days { std::chrono::year { 2026 } / 12 / 17 } + std::chrono::hours { 16 } + std::chrono::milliseconds { 2482 };
    entry.level = log::Level::warn;
    entry.area = "midi";
    entry.event = "port_lost";
    entry.fields = { { "port", std::string { "MPK49 \"USB\"\n" } }, { "tries", std::int64_t { 3 } }, { "late", 1.5 }, { "again", true } };

    // Out of the check, because MSVC's preprocessor mangles a raw string inside a macro that turns it into text.
    const std::string expected
        = R"({"time":"2026-12-17T16:00:02.482Z","level":"warn","area":"midi","event":"port_lost","port":"MPK49 \"USB\"\n","tries":3,"late":1.5,"again":true})";
    CHECK(log::jsonLine(entry) == expected);
}

TEST_CASE("Entries go nowhere until a sink is set", "[log]")
{
    auto sink = std::make_shared<log::MemorySink>();
    log::info("test", "dropped");
    log::use(sink);
    log::info("test", "kept", { { "n", std::int64_t { 1 } } });
    log::use(nullptr);
    log::info("test", "dropped_again");

    CHECK(sink->entries().size() == 1);
    CHECK(sink->has("test", "kept"));
}

TEST_CASE("A file log writes JSON lines and keeps its folder small", "[log]")
{
    TemporaryFolder folder;
    for (int i = 0; i < 12; ++i)
        std::ofstream { folder.path / ("2000-01-01T00-00-" + std::to_string(10 + i) + ".000Z.jsonl") } << "{}\n";

    log::FileSink sink { folder.path, 10 };
    CHECK(filesIn(folder.path) == 10); // the oldest went to make room

    log::Entry entry;
    entry.area = "app";
    entry.event = "started";
    sink.write(entry);
    std::ifstream in { sink.file() };
    std::string line;
    std::getline(in, line);
    const std::regex expected { R"(\{"time":"[0-9T:.Z-]+","level":"info","area":"app","event":"started"\})" };
    CHECK(std::regex_match(line, expected));
}

TEST_CASE("A file log starts a new file when one is full", "[log]")
{
    TemporaryFolder folder;
    log::FileSink sink { folder.path, 10, 1u << 20, 300 };
    log::Entry entry;
    entry.area = "test";
    entry.event = "filling";
    const auto first = sink.file();
    for (int i = 0; i < 10; ++i)
        sink.write(entry);
    CHECK(sink.file() != first);
    CHECK(filesIn(folder.path) > 1);
}
