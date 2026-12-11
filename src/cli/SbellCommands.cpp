#include <pvm/core/Error.hpp>
#include <pvm/cli/SbellCommands.hpp>

#include <pvm/cli/ClusterCommand.hpp>
#include <pvm/cli/ListVDIsCommand.hpp>
#include <pvm/cli/ListVMsCommand.hpp>
#include <pvm/cli/VDICommand.hpp>
#include <pvm/cli/VMCommand.hpp>
#include <pvm/cli/WhoAmICommand.hpp>

#include <stdexcept>

using namespace std;

namespace pvm {

bool SbellCommands::exists(const string& name) {
    return name == "whoami"
        || name == "vms"
        || name == "vm"
        || name == "vdis"
        || name == "vdi"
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

    if (name == "vdis") {
        return make_unique<ListVDIsCommand>(client);
    }

    if (name == "vdi") {
        return make_unique<VDICommand>(client, args);
    }

    if (name == "cluster") {
        return make_unique<ClusterCommand>(client);
    }

    throw runtime_error(Error::unknownSbellCommand(name));
}

}
