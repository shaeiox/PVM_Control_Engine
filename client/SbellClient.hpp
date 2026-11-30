#pragma once

#include <string>

using namespace std;

class SbellClient {
private:
    string token;

public:
    explicit SbellClient(const string& token);

    string execute(
        const string& module,
        const string& command,
        const string& params = ""
    );

    // True when sbell rejected the request because
    // there is no valid session for our token.
    static bool isUnauthorized(const string& output);
};
