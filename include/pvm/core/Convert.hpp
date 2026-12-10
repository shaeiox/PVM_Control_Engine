#pragma once

#include <string>

namespace pvm {

// Lenient number conversions: empty / malformed text falls back
// instead of throwing, because sbell omits optional fields rather
// than always sending them.
//
// Formatting of numbers for display lives in Format.hpp.
namespace Convert {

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
