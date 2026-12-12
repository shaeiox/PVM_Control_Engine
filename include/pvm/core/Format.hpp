#pragma once

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

namespace pvm {

// Small display-formatting helpers shared by the command formatters.
// Header-only on purpose: the functions are tiny and inline.
//
// Lenient number parsing lives in Convert.hpp.
namespace Format {

// Brief:
// Pads a string on the right with spaces up to a given width.
//
// Algorithm:
// 1. Returns the value unchanged if its size is already >= width.
// 2. Appends (width - value.size()) spaces to the value.
//
// Parameters:
// - value: The string to pad.
// - width: The minimum total width.
//
// Returns:
// - The padded string.
//
// Errors:
// - None.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
inline std::string padRight(const std::string& value, std::size_t width) {
    if (value.size() >= width) {
        return value;
    }

    return value + std::string(width - value.size(), ' ');
}

// Brief:
// Pads a string on the left with spaces up to a given width.
//
// Algorithm:
// 1. Returns the value unchanged if its size is already >= width.
// 2. Prepends (width - value.size()) spaces to the value.
//
// Parameters:
// - value: The string to pad.
// - width: The minimum total width.
//
// Returns:
// - The padded string.
//
// Errors:
// - None.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
inline std::string padLeft(const std::string& value, std::size_t width) {
    if (value.size() >= width) {
        return value;
    }

    return std::string(width - value.size(), ' ') + value;
}

// Brief:
// Converts a string to lowercase.
//
// Algorithm:
// 1. Copies the input string.
// 2. Transforms each character to lowercase using tolower().
// 3. Returns the lowercase copy.
//
// Parameters:
// - value: The string to convert.
//
// Returns:
// - A new lowercase string.
//
// Errors:
// - None.
//
// Side Effects:
// - None.
//
// Dependencies:
// - std::tolower(), std::transform().
inline std::string toLower(const std::string& value) {
    std::string out = value;

    std::transform(
        out.begin(),
        out.end(),
        out.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        }
    );

    return out;
}

// Brief:
// Formats a byte count into a human-readable string (GiB or MiB).
//
// Algorithm:
// 1. Returns "-" when bytes is zero or negative.
// 2. Computes GiB and MiB divisors.
// 3. If bytes / GiB >= 1.0, formats with one decimal place as "X.X GiB".
// 4. Otherwise formats with zero decimal places as "X MiB".
//
// Parameters:
// - bytes: The byte count to format.
//
// Returns:
// - A human-readable string like "50.0 GiB" or "512 MiB", or "-" for zero/negative.
//
// Errors:
// - None.
//
// Side Effects:
// - None.
//
// Dependencies:
// - snprintf().
// 53687091200 -> "50.0 GiB"; 0 / negative -> "-"
inline std::string formatBytes(long long bytes) {
    if (bytes <= 0) {
        return "-";
    }

    const double gib = 1024.0 * 1024.0 * 1024.0;
    const double mib = 1024.0 * 1024.0;

    char buffer[32];

    if ((double) bytes / gib >= 1.0) {
        snprintf(
            buffer,
            sizeof(buffer),
            "%.1f GiB",
            (double) bytes / gib
        );
    }
    else {
        snprintf(
            buffer,
            sizeof(buffer),
            "%.0f MiB",
            (double) bytes / mib
        );
    }

    return buffer;
}

}

}
