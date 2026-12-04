#include "VDIActionCommand.hpp"

#include "IdentifierResolver.hpp"
#include "PowerActionRunner.hpp"
#include "VdiQuery.hpp"

#include <string>
#include <vector>

using namespace std;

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

    vector<Identifiable> items;

    for (const DesktopRecord& d : list.records) {
        items.push_back({d.index, d.name, d.uuid});
    }

    // Throws with a helpful message when the identifier does not resolve.
    int index = IdentifierResolver::resolve(
        items,
        id,
        "Desktop",
        "vdis",
        "No virtual desktops found."
    );

    const DesktopRecord& d = list.records[index];

    return PowerActionRunner::run(
        client,
        "Desktop",
        action,
        d.index,
        d.name,
        d.uuid,
        assumeYes
    );
}