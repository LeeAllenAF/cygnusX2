#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace cygnus {

// A plain value: what a setting holds, or a field of a log entry.
using Value = std::variant<bool, std::int64_t, double, std::string>;

// How a value reads in a message: true, 3, 0.5, "Bass".
std::string describe(const Value& value);

} // namespace cygnus
