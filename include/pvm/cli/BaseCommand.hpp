#pragma once

#include <pvm/sbell/SbellClient.hpp>

#include <string>

namespace pvm {

// Base class for all sbell-backed commands. Holds a reference to the SbellClient.
class BaseCommand {
protected:
    SbellClient& client;

public:
    // Brief:
    // Constructs a BaseCommand with a reference to an SbellClient.
    //
    // Algorithm:
    // 1. Stores the client reference.
    //
    // Parameters:
    // - client: The SbellClient to use for backend communication.
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    explicit BaseCommand(SbellClient& client)
        : client(client) {}

    // Brief:
    // Virtual destructor for safe polymorphic deletion.
    //
    // Algorithm:
    // - None (default).
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    virtual ~BaseCommand() = default;

    // Brief:
    // Executes the command and returns its output as a string.
    //
    // Algorithm:
    // - Pure virtual; implemented by derived command classes.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - The command output as a string.
    //
    // Errors:
    // - Depends on the derived implementation.
    //
    // Side Effects:
    // - Depends on the derived implementation.
    //
    // Dependencies:
    // - None.
    virtual std::string execute() = 0;
};

}
