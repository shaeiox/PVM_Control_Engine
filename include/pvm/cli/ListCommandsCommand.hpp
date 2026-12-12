#pragma once

namespace pvm {

class ListCommandsCommand {
public:
    // Brief:
    // Prints the list of all available commands to stdout.
    //
    // Algorithm:
    // 1. Calls CommandCatalog::help() with no arguments to get the full help text.
    // 2. Writes the text to stdout.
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
    // - Writes to standard output.
    //
    // Dependencies:
    // - CommandCatalog::help(), std::cout.
    void printCommands();

    // Brief:
    // Prints the command list and returns 0.
    //
    // Algorithm:
    // 1. Calls printCommands().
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
    // - Writes to standard output (via printCommands()).
    //
    // Dependencies:
    // - printCommands().
    int run();
};

}
