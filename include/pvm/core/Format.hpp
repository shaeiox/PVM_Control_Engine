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

inline std::string padRight(const std::string& value, std::size_t width) {
    if (value.size() >= width) {
        return value;
    }

    return value + std::string(width - value.size(), ' ');
}

inline std::string padLeft(const std::string& value, std::size_t width) {
    if (value.size() >= width) {
        return value;
    }

    return std::string(width - value.size(), ' ') + value;
}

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
