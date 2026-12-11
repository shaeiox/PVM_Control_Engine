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


// Token loading and server rejection are distinct typed authentication errors.
// The interactive engine exposes them as authenticationRequired; one-shot CLI
// keeps its existing exit-code/message behavior.
class TokenUnavailable : public std::runtime_error {
public:
    TokenUnavailable() : std::runtime_error(
        "Not logged in. Please run 'pce login <username>' first.") {}
};

class SessionExpired : public std::runtime_error {
public:
    SessionExpired()
        : std::runtime_error(
            "UnAuthorized. Please run 'pce login <username>' first."
        ) {}
};

}
