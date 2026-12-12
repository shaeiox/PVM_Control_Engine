#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <memory>
#include <string>
#include <vector>

namespace pvm {

// The sbell commands this client knows about.
//
// Adding a new one:
//   1. create include/pvm/cli/XCommand.hpp + src/cli/XCommand.cpp
//      (see WhoAmICommand)
//   2. add its name to exists()
//   3. construct it in create() — pass 'args' when the command takes
//      parameters (see VMCommand)
//   4. add a line to ListCommandsCommand::printCommands()
class SbellCommands {
public:
    // Brief:
    // Checks whether a command name is a known sbell command.
    //
    // Algorithm:
    // 1. Compares the name against the known set: whoami, vms, vm, vdis, vdi, cluster.
    //
    // Parameters:
    // - name: The command name to check.
    //
    // Returns:
    // - true when the name is a known sbell command.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static bool exists(const std::string& name);

    // Brief:
    // Creates a command object for the given name.
    //
    // Algorithm:
    // 1. Matches the name against known commands.
    // 2. Constructs the corresponding command object, passing args when needed.
    // 3. Throws when the name is unknown.
    //
    // Parameters:
    // - name: The command name.
    // - client: The SbellClient to pass to the command.
    // - args: The full argv-style argument list (args[0] == name).
    //
    // Returns:
    // - A unique_ptr<BaseCommand> for the requested command.
    //
    // Errors:
    // - Throws std::runtime_error when the name is unknown (Error::unknownSbellCommand()).
    //
    // Side Effects:
    // - Allocates a command object on the heap.
    //
    // Dependencies:
    // - WhoAmICommand, ListVMsCommand, VMCommand, ListVDIsCommand, VDICommand,
    //   ClusterCommand, Error::unknownSbellCommand().
    static std::unique_ptr<BaseCommand> create(
        const std::string& name,
        SbellClient& client,
        const std::vector<std::string>& args
    );
};

}
