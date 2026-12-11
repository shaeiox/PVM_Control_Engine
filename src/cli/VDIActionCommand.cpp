#include <pvm/core/Error.hpp>
#include <pvm/cli/VDIActionCommand.hpp>

#include <pvm/services/PowerActionRunner.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <string>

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

    PowerFamily own{"Desktop", "vdis", Error::noVirtualDesktops(), {}};

    for (const DesktopRecord& d : list.records) {
        own.items.push_back({d.index, d.name, d.uuid});
    }

    // Error payloads go out untouched so the user sees exactly what
    // sbell said; an expired session throws SessionExpired upstream.
    return PowerActionRunner::execute(
        client,
        own,
        list.failureRaw,
        action,
        id,
        assumeYes
    );
}

}
