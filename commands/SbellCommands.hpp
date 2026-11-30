#pragma once

#include "BaseCommand.hpp"

#include <memory>
#include <string>

using namespace std;

// The sbell commands this client knows about.
//
// Adding a new one:
//   1. create commands/XCommand.{hpp,cpp} (see WhoAmICommand)
//   2. add its name to exists()
//   3. construct it in create()
//   4. add a line to ListCommandsCommand::printCommands()
class SbellCommands {
public:
    static bool exists(const string& name);

    // Throws runtime_error if the name is unknown.
    static unique_ptr<BaseCommand> create(
        const string& name,
        SbellClient& client
    );
};
