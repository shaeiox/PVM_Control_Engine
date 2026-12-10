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
    static bool exists(const std::string& name);

    // Throws std::runtime_error if the name is unknown.
    // 'args' is the full argv-style list: args[0] == name.
    static std::unique_ptr<BaseCommand> create(
        const std::string& name,
        SbellClient& client,
        const std::vector<std::string>& args
    );
};

}
