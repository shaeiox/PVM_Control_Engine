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
};
