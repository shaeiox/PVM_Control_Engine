#pragma once

namespace pvm {

class HelpCommand {
public:
    // Brief:
    // Prints the full help text to stdout.
    //
    // Algorithm:
    // 1. Writes the application header and usage information.
    // 2. Calls ListCommandsCommand::printCommands() to list all commands.
    // 3. Writes options and examples.
    // 4. Returns 0.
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
    // - ListCommandsCommand, std::cout.
    int run();

    // Brief:
    // Prints the short usage message to stderr (used after an input error).
    //
    // Algorithm:
    // 1. Shows "Usage: pce <command> [arguments]".
    // 2. Shows "Run 'pce help' for more information."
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
    // - Writes to standard error.
    //
    // Dependencies:
    // - Error::cliUsage(), Error::helpHint().
    void printUsage();
};

}
