#pragma once

#include <string>

namespace pvm {

// Keeps the session token in a file only readable by the current user,
// so later commands can reuse it without logging in again.
class TokenStore {
public:
    // Returns the stored token; throws std::runtime_error if there is none.
    static std::string load();

    static void clear();
    // Local stat-based revision, no token contents. Used at shell prompt boundaries.
    static std::string revision();

    static void save(const std::string& token);
};

}
