#include "agent/Json.h"

#include <cmath>
#include <limits>

namespace cygnus::agent::json {

std::string line(const juce::var& value)
{
    // No spaces, and numbers as short as they can be while reading back the same: -17.3, not -17.300000000000001. Agents
    // pay for every character.
    const auto format = juce::JSON::FormatOptions {}.withSpacing(juce::JSON::Spacing::none).withMaxDecimalPlaces(0);
    return juce::JSON::toString(value, format).toStdString();
}

std::optional<juce::var> parse(std::string_view text, std::string& problem)
{
    juce::var parsed;
    const auto result = juce::JSON::parse(json::text(text), parsed);
    if (result.failed())
    {
        problem = result.getErrorMessage().toStdString();
        return std::nullopt;
    }
    if (!parsed.isObject() && !parsed.isArray())
    {
        problem = "The body should be a JSON object.";
        return std::nullopt;
    }
    return parsed;
}

bool has(const juce::var& object, const char* key)
{
    return !object[key].isVoid();
}

bool isNumber(const juce::var& value)
{
    return value.isInt() || value.isInt64() || value.isDouble();
}

std::optional<std::int64_t> asWhole(const juce::var& value)
{
    if (value.isInt() || value.isInt64())
        return static_cast<juce::int64>(value);
    if (value.isDouble())
    {
        const auto number = static_cast<double>(value);
        constexpr auto limit = static_cast<double>(std::numeric_limits<std::int64_t>::max() / 2);
        if (std::isfinite(number) && number == std::floor(number) && std::abs(number) < limit)
            return static_cast<std::int64_t>(number);
    }
    return std::nullopt;
}

} // namespace cygnus::agent::json
