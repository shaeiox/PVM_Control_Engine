#include <pvm/cli/VDIActionCommand.hpp>

#include <pvm/services/ActionTarget.hpp>
#include <pvm/services/PowerActionRunner.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <string>
#include <vector>

using namespace std;

namespace pvm {

VDIActionCommand::VDIActionCommand(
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

string VDIActionCommand::execute() {
    VdiQuery::DesktopList list = VdiQuery::fetchAllDesktops(client);

    // UnAuthorized / error payloads go out untouched so CliApp can react.
    if (!list.failureRaw.empty()) {
        return list.failureRaw;
    }

    PowerFamily own{"Desktop", "vdis", "No virtual desktops found.", {}};

    for (const DesktopRecord& d : list.records) {
        own.items.push_back({d.index, d.name, d.uuid});
    }

    // Row numbers and names resolve within the desktop list; a
    // UUID-shaped id may name an object in any family.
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
