#include <pvm/core/Error.hpp>
#include <pvm/cli/VMActionCommand.hpp>

#include <pvm/services/PowerActionRunner.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>

#include <string>

using namespace std;

namespace pvm {

VMActionCommand::VMActionCommand(
    SbellClient& client,
    const string& action,
    const string& id,
    bool assumeYes
)
    : BaseCommand(client),
      action(action),
      id(id),
      assumeYes(assumeYes) {

}

string VMActionCommand::execute() {
    string xml = ObjectsQuery::fetch(client);
    const bool ok = SbellClient::isSuccess(xml);

    PowerFamily own{"VM", "vms", Error::noVirtualMachines(), {}};

    if (ok) {
        for (const VmRecord& vm : ObjectsQuery::parseVms(xml, client.inventory())) {
            own.items.push_back({vm.index, vm.name, vm.uuid});
        }
    }

    // Error payloads go out untouched so the user sees exactly what
    // sbell said; an expired session throws SessionExpired upstream.
    return PowerActionRunner::execute(
        client,
        own,
        ok ? "" : xml,
        action,
        id,
        assumeYes
    );
}

}
