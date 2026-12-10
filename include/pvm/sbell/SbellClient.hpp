#pragma once

#include <string>

namespace pvm {

class SbellClient {
private:
    std::string token;

public:
    explicit SbellClient(const std::string& token);

    std::string execute(
        const std::string& module,
        const std::string& command,
        const std::string& params = ""
    );

    // True when sbell rejected the request because
    // there is no valid session for our token.
    static bool isUnauthorized(const std::string& output);
};

}
