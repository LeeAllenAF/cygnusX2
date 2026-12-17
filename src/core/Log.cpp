#include "core/Log.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>

namespace cygnus::log {

namespace {

constexpr std::array<std::string_view, 4> levelNames { "debug", "info", "warn", "error" };

std::mutex sinkLock;
std::shared_ptr<Sink> currentSink;

void appendQuoted(std::string& out, std::string_view text)
{
    constexpr std::string_view hex = "0123456789abcdef";
    out += '"';
    for (const char c : text)
    {
        switch (c)
        {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20)
                {
                    out += "\\u00";
                    out += hex[static_cast<unsigned char>(c) >> 4];
                    out += hex[static_cast<unsigned char>(c) & 0xF];
                }
                else
                    out += c;
        }
    }
    out += '"';
}

void appendValue(std::string& out, const Value& value)
{
    if (const auto* flag = std::get_if<bool>(&value))
        out += *flag ? "true" : "false";
    else if (const auto* whole = std::get_if<std::int64_t>(&value))
        out += std::to_string(*whole);
    else if (const auto* number = std::get_if<double>(&value))
    {
        std::array<char, 32> buffer {};
        const auto [end, problem] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), *number);
        out += std::isfinite(*number) && problem == std::errc {} ? std::string_view { buffer.data(), static_cast<std::size_t>(end - buffer.data()) }
                                                                 : std::string_view { "null" };
    }
    else
        appendQuoted(out, std::get<std::string>(value));
}

std::string timeText(std::chrono::system_clock::time_point time)
{
    using namespace std::chrono;
    const auto day = floor<days>(time);
    const year_month_day date { day };
    const hh_mm_ss clock { floor<milliseconds>(time - day) };
    std::array<char, 32> buffer {};
    const auto length = std::snprintf(buffer.data(), buffer.size(), "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ", static_cast<int>(date.year()),
                                      static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()), static_cast<int>(clock.hours().count()),
                                      static_cast<int>(clock.minutes().count()), static_cast<int>(clock.seconds().count()),
                                      static_cast<int>(clock.subseconds().count()));
    return { buffer.data(), static_cast<std::size_t>(std::max(length, 0)) };
}

} // namespace

std::string_view nameOf(Level level)
{
    return levelNames[static_cast<std::size_t>(level)];
}

std::string jsonLine(const Entry& entry)
{
    std::string out = "{\"time\":";
    appendQuoted(out, timeText(entry.time));
    out += ",\"level\":";
    appendQuoted(out, nameOf(entry.level));
    out += ",\"area\":";
    appendQuoted(out, entry.area);
    out += ",\"event\":";
    appendQuoted(out, entry.event);
    for (const auto& field : entry.fields)
    {
        out += ',';
        appendQuoted(out, field.key);
        out += ':';
        appendValue(out, field.value);
    }
    out += '}';
    return out;
}

void MemorySink::write(const Entry& entry)
{
    const std::scoped_lock guard { lock_ };
    entries_.push_back(entry);
}

std::vector<Entry> MemorySink::entries() const
{
    const std::scoped_lock guard { lock_ };
    return entries_;
}

bool MemorySink::has(std::string_view area, std::string_view event) const
{
    const std::scoped_lock guard { lock_ };
    return std::any_of(entries_.begin(), entries_.end(), [&](const Entry& entry) { return entry.area == area && entry.event == event; });
}

void MemorySink::clear()
{
    const std::scoped_lock guard { lock_ };
    entries_.clear();
}

FileSink::FileSink(std::filesystem::path folder, std::size_t keepFiles, std::uintmax_t keepBytes, std::uintmax_t fileBytes)
    : folder_(std::move(folder)), keepFiles_(std::max<std::size_t>(keepFiles, 1)), keepBytes_(keepBytes), fileBytes_(fileBytes)
{
    // The run's files are named by when it started, so their names sort in time order.
    auto stamp = timeText(std::chrono::system_clock::now());
    std::replace(stamp.begin(), stamp.end(), ':', '-');
    stamp_ = stamp;
    std::error_code ignored;
    std::filesystem::create_directories(folder_, ignored);
    const std::scoped_lock guard { lock_ };
    openNext();
}

void FileSink::write(const Entry& entry)
{
    const auto line = jsonLine(entry) + "\n";
    const std::scoped_lock guard { lock_ };
    if (written_ + line.size() > fileBytes_)
        openNext();
    if (!out_)
        return;
    out_ << line;
    out_.flush();
    written_ += line.size();
}

std::filesystem::path FileSink::file() const
{
    const std::scoped_lock guard { lock_ };
    return file_;
}

void FileSink::openNext()
{
    out_.close();
    ++part_;
    file_ = folder_ / (stamp_ + (part_ > 1 ? "-" + std::to_string(part_) : std::string {}) + ".jsonl");
    out_.open(file_, std::ios::binary | std::ios::app);
    written_ = 0;
    prune();
}

void FileSink::prune()
{
    std::error_code problem;
    std::vector<std::filesystem::directory_entry> files;
    for (const auto& item : std::filesystem::directory_iterator(folder_, problem))
        if (item.is_regular_file(problem) && item.path().extension() == ".jsonl")
            files.push_back(item);
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return a.path().filename() < b.path().filename(); });

    std::uintmax_t total = 0;
    for (const auto& item : files)
        total += item.file_size(problem);
    // Oldest first, never the file being written.
    for (std::size_t i = 0; i < files.size() && (files.size() - i > keepFiles_ || total > keepBytes_); ++i)
    {
        if (files[i].path() == file_)
            continue;
        total -= std::min(total, files[i].file_size(problem));
        std::filesystem::remove(files[i].path(), problem);
    }
}

void use(std::shared_ptr<Sink> sink)
{
    const std::scoped_lock guard { sinkLock };
    currentSink = std::move(sink);
}

void write(Level level, std::string area, std::string event, std::vector<Field> fields)
{
    std::shared_ptr<Sink> sink;
    {
        const std::scoped_lock guard { sinkLock };
        sink = currentSink;
    }
    if (sink)
        sink->write({ std::chrono::system_clock::now(), level, std::move(area), std::move(event), std::move(fields) });
}

} // namespace cygnus::log
