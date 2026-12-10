#pragma once

#include <stdexcept>

namespace pvm {

class ProcessInterrupted : public std::runtime_error {
public:
    explicit ProcessInterrupted(int signal)
        : std::runtime_error("Interrupted while waiting for sbell; operation outcome may be unknown."),
          signalNumber(signal) {}
    const int signalNumber;
};

class ActionCancelled : public std::runtime_error {
public:
    ActionCancelled() : std::runtime_error("Action aborted.") {}
};

class BackendFailure : public std::runtime_error {
public:
    explicit BackendFailure(const std::string& message) : std::runtime_error(message) {}
};


// Thrown when sbell has no valid session for our token (expired or
// revoked). SbellClient::execute() classifies the response and throws
// this; main() reports it with its usual "Error: ..." line and exit 1.
//
// The message is the user-facing hint and matches the wording the CLI
// has always shown for expired sessions.
class SessionExpired : public std::runtime_error {
public:
    SessionExpired()
        : std::runtime_error(
            "UnAuthorized. Please run 'pce login <username>' first."
        ) {}
};

}
