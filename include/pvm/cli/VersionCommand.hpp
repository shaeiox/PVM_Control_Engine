#pragma once
#include <string>

namespace pvm {

class VersionCommand {
public:
    // The application version string.
    static constexpr const char* VERSION = "1.0.0";

    // Brief:
    // Prints the application version to stdout.
    //
    // Algorithm:
    // 1. Writes "pce <VERSION>" to stdout followed by a newline.
    // 2. Returns 0.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - 0 on success.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Writes to standard output.
    //
    // Dependencies:
    // - VERSION constant, std::cout.
    int run();
};

}
