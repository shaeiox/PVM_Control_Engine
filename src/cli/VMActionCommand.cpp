#include <pvm/cli/VMActionCommand.hpp>

#include <pvm/services/ActionTarget.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>
#include <pvm/services/PowerActionRunner.hpp>

#include <string>
#include <vector>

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

    // UnAuthorized / error payloads go out untouched so CliApp can react.
    if (!ObjectsQuery::isSuccess(xml)) {
        return xml;
    }

    PowerFamily own{"VM", "vms", "No virtual machines found.", {}};

    for (const VmRecord& vm : ObjectsQuery::parseVms(xml)) {
        own.items.push_back({vm.index, vm.name, vm.uuid});
    }

    // Row numbers and names resolve within the VM list; a UUID-shaped id
    // may name an object in any family, so fetch the others then.
    vector<PowerFamily> others;

    if (ActionTargetResolver::usesGlobalSearch(id)) {
        ActionTargetResolver::FamilyFetch fetched =
            ActionTargetResolver::fetchOtherFamilies(client, own.noun);

        if (!fetched.failureRaw.empty()) {
            return fetched.failureRaw;
        }

        others = fetched.families;
    }

    PowerTarget target = ActionTargetResolver::resolve(own, others, id);

    return PowerActionRunner::run(
        client,
        target.noun,
        action,
        target.number,
        target.name,
        target.uuid,
        assumeYes
    );
}

}
