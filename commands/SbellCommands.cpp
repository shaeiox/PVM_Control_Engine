#include "SbellCommands.hpp"

#include "ClusterCommand.hpp"
#include "ListVMsCommand.hpp"
#include "VMCommand.hpp"
#include "WhoAmICommand.hpp"

#include <stdexcept>

using namespace std;

bool SbellCommands::exists(const string& name) {
    return name == "whoami"
        || name == "vms"
        || name == "vm"
        || name == "cluster";
}

unique_ptr<BaseCommand> SbellCommands::create(
    const string& name,
    SbellClient& client,
    const vector<string>& args
) {
    if (name == "whoami") {
        return make_unique<WhoAmICommand>(client);
    }

    if (name == "vms") {
        return make_unique<ListVMsCommand>(client);
    }

    if (name == "vm") {
        return make_unique<VMCommand>(client, args);
    }

    if (name == "cluster") {
        return make_unique<ClusterCommand>(client);
    }

    throw runtime_error("Unknown sbell command: " + name);
}
