#pragma once

#include <string>

namespace pvm {

// Drives the external 'sbell' binary with our session token.
class SbellClient {
private:
    std::string token;

public:
    explicit SbellClient(const std::string& token);

    // Runs `sbell <module> <command> <params> <token>` and returns sbell's
    // raw response.
    //
    // Throws SessionExpired when sbell has no valid session for our token:
    // this is the single classification point for that answer, so commands
    // never sniff for it and just let the exception reach main()'s report.
    // Also throws runtime_error when the 'sbell' binary cannot be started.
    std::string execute(
        const std::string& module,
        const std::string& command,
        const std::string& params = ""
    );

    // True when the response carries <status>success</status>. Commands
    // use it to tell a good answer from an error payload — error payloads
    // are displayed raw so the user sees exactly what sbell said.
    static bool isSuccess(const std::string& output);
};

}
