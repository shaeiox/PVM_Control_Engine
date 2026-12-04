#include "VMActionCommand.hpp"

#include "IdentifierResolver.hpp"
#include "ObjectsQuery.hpp"
#include "PowerActionRunner.hpp"

#include <string>
#include <vector>

using namespace std;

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

    // UnAuthorized / error payloads go out untouched so CliApp can react.
    if (!ObjectsQuery::isSuccess(xml)) {
        return xml;
    }

    vector<VmRecord> vms = ObjectsQuery::parseVms(xml);

    vector<Identifiable> items;

    for (const VmRecord& vm : vms) {
        items.push_back({vm.index, vm.name, vm.uuid});
    }

    // Throws with a helpful message when the identifier does not resolve.
    int index = IdentifierResolver::resolve(
        items,
        id,
        "VM",
        "vms",
        "No virtual machines found."
    );

    const VmRecord& vm = vms[index];

    return PowerActionRunner::run(
        client,
        "VM",
        action,
        vm.index,
        vm.name,
        vm.uuid,
        assumeYes
    );
}