#pragma once

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

using namespace std;

// Small text/parsing helpers shared by the command formatters.
// Header-only on purpose: the functions are tiny and inline.
namespace Format {

inline string padRight(const string& value, size_t width) {
    if (value.size() >= width) {
        return value;
    }

    return value + string(width - value.size(), ' ');
}

inline string padLeft(const string& value, size_t width) {
    if (value.size() >= width) {
        return value;
    }

    return string(width - value.size(), ' ') + value;
}

inline string toLower(const string& value) {
    string out = value;

    transform(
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
inline string formatBytes(long long bytes) {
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

// Lenient conversions: empty / malformed text falls back instead of throwing,
// because sbell omits optional fields rather than always sending them.
inline int toInt(const string& value, int fallback = 0) {
    if (value.empty()) {
        return fallback;
    }

    try {
        return stoi(value);
    }
    catch (...) {
        return fallback;
    }
}

inline long long toLongLong(const string& value, long long fallback = 0) {
    if (value.empty()) {
        return fallback;
    }

    try {
        return stoll(value);
    }
    catch (...) {
        return fallback;
    }
}

inline double toDouble(const string& value, double fallback = 0.0) {
    if (value.empty()) {
        return fallback;
    }

    try {
        return stod(value);
    }
    catch (...) {
        return fallback;
    }
}

}
