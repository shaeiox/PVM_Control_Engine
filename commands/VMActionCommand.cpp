#include "VMActionCommand.hpp"

#include "ObjectsQuery.hpp"
#include "VMInfoCommand.hpp"

#include "../utils/Format.hpp"
#include "../utils/Xml.hpp"

#include <iostream>
#include <stdexcept>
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
    // The object list resolves the identifier and provides the UUID.
    string xml = ObjectsQuery::fetch(client);

    // UnAuthorized / error payloads go out untouched so CliApp can react.
    if (!ObjectsQuery::isSuccess(xml)) {
        return xml;
    }

    vector<VmRecord> vms = ObjectsQuery::parseVms(xml);

    // Throws with a helpful message when the identifier does not resolve.
    int index = VMInfoCommand::resolve(vms, id);

    const VmRecord& vm = vms[index];

    if (!assumeYes && isDestructive(action)) {
        confirm(action, vm.index, vm.name);
    }

    string response = client.execute(
        "vm",
        action,
        buildParams(vm.uuid)
    );

    // Let CliApp show its login hint for expired sessions.
    if (SbellClient::isUnauthorized(response)) {
        return response;
    }

    if (!ObjectsQuery::isSuccess(response)) {
        throw runtime_error(
            "sbell '" + action + "' failed for VM #"
            + to_string(vm.index) + " '" + vm.name + "':\n"
            + response
        );
    }

    return "VM #" + to_string(vm.index) + " '" + vm.name
        + "' - " + action + " completed";
}

bool VMActionCommand::isDestructive(const string& action) {
    return action == "kill"
        || action == "reset"
        || action == "stop";
}

void VMActionCommand::confirm(
    const string& action,
    int number,
    const string& name
) {
    cout << action << " VM #" << number << " '" << name
        << "'? [y/N] " << flush;

    string answer;

    // EOF (e.g. a script without --yes) counts as "no".
    if (!getline(cin, answer)) {
        throw runtime_error("Action aborted.");
    }

    const string trimmed = Format::toLower(Xml::trim(answer));

    if (trimmed != "y" && trimmed != "yes") {
        throw runtime_error("Action aborted.");
    }
}

string VMActionCommand::buildParams(const string& uuid) const {
    if (action == "start") {
        // Fixed for now: host auto, no version pinning, leave replicate.
        // Made configurable later.
        return "<vm_start>"
            "<vm_key>" + uuid + "</vm_key>"
            "<host>auto</host>"
            "<version_start>"
            "<version_enable>no</version_enable>"
            "<version_vkey></version_vkey>"
            "</version_start>"
            "<exit_from_replicate>yes</exit_from_replicate>"
            "</vm_start>";
    }

    return "<vm_key>" + uuid + "</vm_key>";
}
