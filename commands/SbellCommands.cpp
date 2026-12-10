#include "SbellCommands.hpp"

#include "ClusterCommand.hpp"
#include "ListVDIsCommand.hpp"
#include "ListVMsCommand.hpp"
<<<<<<< HEAD
=======
#include "VDICommand.hpp"
>>>>>>> arena/bc9d2222-pvm-control-engine
#include "VMCommand.hpp"
#include "WhoAmICommand.hpp"

#include <stdexcept>

using namespace std;

bool SbellCommands::exists(const string& name) {
    return name == "whoami"
        || name == "vms"
        || name == "vm"
<<<<<<< HEAD
=======
        || name == "vdis"
        || name == "vdi"
>>>>>>> arena/bc9d2222-pvm-control-engine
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
<<<<<<< HEAD
=======
    }

    if (name == "vdis") {
        return make_unique<ListVDIsCommand>(client);
    }

    if (name == "vdi") {
        return make_unique<VDICommand>(client, args);
>>>>>>> arena/bc9d2222-pvm-control-engine
    }

    if (name == "cluster") {
        return make_unique<ClusterCommand>(client);
    }

    throw runtime_error("Unknown sbell command: " + name);
}