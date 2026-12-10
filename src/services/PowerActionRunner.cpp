#include <pvm/services/PowerActionRunner.hpp>

#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>

#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

namespace pvm {

namespace {

// True for actions that can damage state and must be confirmed.
bool isDestructive(const string& action) {
    return action == "kill"
        || action == "reset"
        || action == "stop";
}

// Asks "<action> VM #3 'Oracle'? [y/N]" on stdin.
// Throws "Action aborted." unless the answer is yes (EOF counts as no).
void confirm(
    const string& noun,
    const string& action,
    int number,
    const string& name
) {
    cout << action << " " << noun << " #" << number << " '" << name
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

// Builds the sbell params for this action: start carries the full
// <vm_start> payload (values fixed for now), the rest just the <vm_key>.
string buildParams(const string& action, const string& uuid) {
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

}

bool PowerActionRunner::isPowerAction(const string& action) {
    return action == "start"
        || action == "stop"
        || action == "pause"
        || action == "resume"
        || action == "reset"
        || action == "kill";
}

string PowerActionRunner::run(
    SbellClient& client,
    const string& noun,
    const string& action,
    int number,
    const string& name,
    const string& uuid,
    bool assumeYes
) {
    if (!assumeYes && isDestructive(action)) {
        confirm(noun, action, number, name);
    }

    string response = client.execute(
        "vm",
        action,
        buildParams(action, uuid)
    );

    // Let CliApp show its login hint for expired sessions.
    if (SbellClient::isUnauthorized(response)) {
        return response;
    }

    if (response.find("<status>success</status>") == string::npos) {
        throw runtime_error(
            "sbell '" + action + "' failed for " + noun + " #"
            + to_string(number) + " '" + name + "':\n"
            + response
        );
    }

    return noun + " #" + to_string(number) + " '" + name
        + "' - " + action + " completed";
}

}
