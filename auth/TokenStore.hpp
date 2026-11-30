#pragma once

#include <string>

using namespace std;

// Keeps the session token in a file only readable by the current user,
// so later commands can reuse it without logging in again.
class TokenStore {
public:
    // Returns the stored token; throws runtime_error if there is none.
    static string load();

    static void save(const string& token);
};
