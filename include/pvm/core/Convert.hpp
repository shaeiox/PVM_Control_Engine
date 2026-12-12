#pragma once

#include <string>

namespace pvm {

// Lenient number conversions: empty / malformed text falls back
// instead of throwing, because sbell omits optional fields rather
// than always sending them.
//
// Formatting of numbers for display lives in Format.hpp.
namespace Convert {

// Brief:
// Converts a string to an int, falling back to a default on failure.
//
// Algorithm:
// 1. Returns the fallback if the string is empty.
// 2. Tries std::stoi() on the string.
// 3. Returns the parsed value on success.
// 4. Returns the fallback if std::stoi() throws any exception.
//
// Parameters:
// - value: The string to convert.
// - fallback: The value to return when conversion fails (default 0).
//
// Returns:
// - The parsed integer, or fallback when the string is empty or unparseable.
//
// Errors:
// - None. All exceptions are caught internally.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
inline int toInt(const std::string& value, int fallback = 0) {
    if (value.empty()) {
        return fallback;
    }

    try {
        return std::stoi(value);
    }
    catch (...) {
        return fallback;
    }
}

// Brief:
// Converts a string to a long long, falling back to a default on failure.
//
// Algorithm:
// 1. Returns the fallback if the string is empty.
// 2. Tries std::stoll() on the string.
// 3. Returns the parsed value on success.
// 4. Returns the fallback if std::stoll() throws any exception.
//
// Parameters:
// - value: The string to convert.
// - fallback: The value to return when conversion fails (default 0).
//
// Returns:
// - The parsed long long, or fallback when the string is empty or unparseable.
//
// Errors:
// - None. All exceptions are caught internally.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
inline long long toLongLong(const std::string& value, long long fallback = 0) {
    if (value.empty()) {
        return fallback;
    }

    try {
        return std::stoll(value);
    }
    catch (...) {
        return fallback;
    }
}

// Brief:
// Converts a string to a double, falling back to a default on failure.
//
// Algorithm:
// 1. Returns the fallback if the string is empty.
// 2. Tries std::stod() on the string.
// 3. Returns the parsed value on success.
// 4. Returns the fallback if std::stod() throws any exception.
//
// Parameters:
// - value: The string to convert.
// - fallback: The value to return when conversion fails (default 0.0).
//
// Returns:
// - The parsed double, or fallback when the string is empty or unparseable.
//
// Errors:
// - None. All exceptions are caught internally.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
inline double toDouble(const std::string& value, double fallback = 0.0) {
    if (value.empty()) {
        return fallback;
    }

    try {
        return std::stod(value);
    }
    catch (...) {
        return fallback;
    }
}

}

}
