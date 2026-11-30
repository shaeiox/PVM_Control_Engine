#include "SbellCommands.hpp"

#include "WhoAmICommand.hpp"

#include <stdexcept>

using namespace std;

bool SbellCommands::exists(const string& name) {
    return name == "whoami";
}

unique_ptr<BaseCommand> SbellCommands::create(
    const string& name,
    SbellClient& client
) {
    if (name == "whoami") {
        return make_unique<WhoAmICommand>(client);
    }

    throw runtime_error("Unknown sbell command: " + name);
}
