#pragma once

#include <string>
#include <cstddef>
#include <pvm/sbell/SbellClient.hpp>
#include <vector>

namespace pvm {

class CliApp {
public:
    // Brief:
    // Constructs a CliApp with query concurrency, optional inventory sink, and optional prompt reader.
    //
    // Algorithm:
    // 1. Stores queryConcurrency, inventory, and prompts.
    //
    // Parameters:
    // - queryConcurrency: Maximum parallel inventory queries (default SbellClient::defaultQueryConcurrency = 3).
    // - inventory: Optional inventory sink for publishing parsed records.
    // - prompts: Optional prompt reader for interactive confirmation.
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
    // - SbellClient::defaultQueryConcurrency.
    explicit CliApp(std::size_t queryConcurrency = SbellClient::defaultQueryConcurrency,
                    InventorySink* inventory = nullptr, PromptReader* prompts = nullptr)
        : queryConcurrency_(queryConcurrency), inventory_(inventory), prompts_(prompts) {}

    // Brief:
    // Parses command-line arguments, runs the matching command, and returns the exit code.
    //
    // Algorithm:
    // 1. Converts argv[1..argc) into a vector of strings.
    // 2. Expands command aliases via CommandAliases::expand().
    // 3. When no args remain: shows help usage and returns 2.
    // 4. Handles built-in commands: help/--help/-h, version/--version/-V, commands, login.
    // 5. When the name is a known sbell command: delegates to runSbellCommand().
    // 6. Otherwise: shows unknown command error and returns 2.
    //
    // Parameters:
    // - argc: The argument count.
    // - argv: The argument vector (argv[0] is the program name).
    //
    // Returns:
    // - The exit code (0 = success, 2 = usage/unknown command).
    //
    // Errors:
    // - May throw from TokenStore::load() when no token is available.
    // - May throw from command execute() methods.
    //
    // Side Effects:
    // - Reads the token file.
    // - Writes command output to stdout.
    // - Spawns sbell processes via commands.
    //
    // Dependencies:
    // - CommandAliases::expand(), HelpCommand, VersionCommand, ListCommandsCommand,
    //   LoginCommand, SbellCommands::exists(), SbellCommands::create(),
    //   TokenStore::load(), runSbellCommand(), unknownCommand().
    int run(int argc, char* argv[]);

private:
    // Brief:
    // Runs an sbell-backed command: loads the token, creates the command, executes it, and prints output.
    //
    // Algorithm:
    // 1. Loads the session token via TokenStore::load() (throws TokenUnavailable when none).
    // 2. Constructs an SbellClient with the token and configured concurrency/inventory/prompts.
    // 3. Creates the command via SbellCommands::create().
    // 4. Executes the command and logs a "command.execute" span.
    // 5. Prints the command output to stdout.
    // 6. Returns 0.
    //
    // Parameters:
    // - args: The full argument list (args[0] is the command name).
    //
    // Returns:
    // - 0 on success.
    //
    // Errors:
    // - Throws TokenUnavailable when no token is stored.
    // - May throw from SbellClient constructor (empty token, invalid concurrency).
    // - May throw from SbellCommands::create() when the name is unknown.
    // - May throw from command->execute().
    //
    // Side Effects:
    // - Reads the token file.
    // - Spawns sbell processes.
    // - Writes to stdout.
    //
    // Dependencies:
    // - TokenStore::load(), SbellClient, SbellCommands::create(), LogSpan,
    //   std::cout.
    int runSbellCommand(const std::vector<std::string>& args);

    // Brief:
    // Shows an unknown command error and usage hint, then returns 2.
    //
    // Algorithm:
    // 1. Shows the unknown command message via Error::show().
    // 2. Prints usage via HelpCommand::printUsage().
    // 3. Returns 2.
    //
    // Parameters:
    // - name: The unknown command name.
    //
    // Returns:
    // - 2.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Writes to standard error.
    //
    // Dependencies:
    // - Error::unknownCliCommand(), Error::show(), HelpCommand::printUsage().
    int unknownCommand(const std::string& name);

    std::size_t queryConcurrency_;
    InventorySink* inventory_;
    PromptReader* prompts_;
};

}
