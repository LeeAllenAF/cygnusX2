#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// Small helpers for the JSON the port reads and writes, with JUCE's reader and writer, as src/files uses them.
namespace cygnus::agent::json {

// Builds a JSON object a key at a time, in order.
class Object
{
public:
    Object& set(const char* key, const juce::var& value)
    {
        object_->setProperty(key, value);
        return *this;
    }

    operator juce::var() const { return juce::var(object_.get()); }

private:
    juce::DynamicObject::Ptr object_ { new juce::DynamicObject() };
};

inline juce::String text(std::string_view from)
{
    return juce::String::fromUTF8(from.data(), static_cast<int>(from.size()));
}

inline juce::var whole(std::int64_t value)
{
    return juce::var(static_cast<juce::int64>(value));
}

inline std::string str(const juce::var& value)
{
    return value.toString().toStdString();
}

// One line of JSON, for a response, an event or a log.
std::string line(const juce::var& value);

// An object or a list read from text, or why it could not be.
std::optional<juce::var> parse(std::string_view text, std::string& problem);

// Whether an object has a key: JSON's null counts as having none.
bool has(const juce::var& object, const char* key);

// A number that is whole, such as 3 or 3.0, as a whole number.
std::optional<std::int64_t> asWhole(const juce::var& value);
bool isNumber(const juce::var& value);

} // namespace cygnus::agent::json
