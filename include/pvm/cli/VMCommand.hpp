#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vm <action> ...` — the single entry point for VM management.
//
//   vm status                           power/resource table (old vm-status)
//   vm info <id>                        one VM in detail (old vm-info)
//   vm start|stop|pause|resume|reset|kill <id> [--yes]
//   vm <id>                             shorthand for `vm info <id>`
//
// Disambiguation is keyword-first: `vm <token>` treats the token as an
// id only when it is not one of the keywords above — the same rule
// `vdi template <id>` vs `vdi template <action> <id>` already uses.
//
// The old `vm-status` / `vm-info` names keep working as hidden aliases,
// expanded by CommandAliases before this command is reached.
//
// 'args' is the full argv-style list: args[0] == "vm".
class VMCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VMCommand with a client and the full argument list.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores the args vector.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - args: The full argv-style argument list (args[0] == "vm").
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
    // - BaseCommand.
    VMCommand(SbellClient& client, const std::vector<std::string>& args);

    // Brief:
    // Executes the `vm` command by dispatching to the appropriate subcommand.
    //
    // Algorithm:
    // 1. Throws a usage error when args has fewer than 2 elements.
    // 2. When args[1] is "status":
    //    - Rejects extra arguments.
    //    - Delegates to VMStatusCommand.
    // 3. When args[1] is "info":
    //    - Requires exactly 3 arguments.
    //    - Delegates to VMInfoCommand with args[2] as the id.
    // 4. When args[1] is a power action:
    //    - Delegates to runPowerAction().
    // 5. When args has exactly 2 elements and args[1] is not a keyword:
    //    - Treats args[1] as a VM id and delegates to VMInfoCommand.
    // 6. Otherwise throws a usage error.
    //
    // Parameters:
    // - None (uses the stored args and client).
    //
    // Returns:
    // - The command output string.
    //
    // Errors:
    // - Throws std::runtime_error with usage info on invalid arguments.
    // - May throw from subcommand execute() methods.
    //
    // Side Effects:
    // - Dispatches to subcommands which communicate with sbell.
    //
    // Dependencies:
    // - VMStatusCommand, VMInfoCommand, VMActionCommand, PowerActionRunner,
    //   Error::vmUsage(), Error::vmStatusUsage(), Error::vmInfoUsage().
    std::string execute() override;

private:
    // Brief:
    // Validates power action arguments and runs VMActionCommand.
    //
    // Algorithm:
    // 1. Parses args starting at index 2 using PowerArgsParser.
    // 2. Constructs and executes a VMActionCommand with the parsed action, id, and assumeYes flag.
    //
    // Parameters:
    // - action: The power action name.
    //
    // Returns:
    // - The VMActionCommand output string.
    //
    // Errors:
    // - May throw from PowerArgsParser::parse() or VMActionCommand::execute().
    //
    // Side Effects:
    // - Sends a power action request to sbell (via VMActionCommand).
    //
    // Dependencies:
    // - PowerArgsParser::parse(), VMActionCommand, Error::powerUsage().
    std::string runPowerAction(const std::string& action);

    std::vector<std::string> args;
};

}
