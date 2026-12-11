#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/services/PowerActionRunner.hpp>

#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>
#include <pvm/sbell/Constants.hpp>

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

namespace {

// True for actions that can damage state and must be confirmed.
bool isDestructive(const string& action) {
    return action == "start"
        || action == "stop"
        || action == "pause"
        || action == "resume"
        || action == "reset"
        || action == "kill";
}

// Asks "<action> VM #3 'Oracle'? [y/N]" on stdin.
// Throws "Action aborted." unless the answer is yes (EOF counts as no).
void confirm(
    const string& noun,
    const string& action,
    int number,
    const string& name,
    PromptReader* prompts
) {
    LogSpan wait("confirmation.wait", LogLevel::Info);
    string question = action + " " + noun + " #" + to_string(number) + " '" + name + "'? [y/N] ";
    string answer;
    if (prompts) {
        try { answer = prompts->readPrompt(question, false); }
        catch (...) { wait.finish("cancelled"); throw; }
    } else {
        cout << question << flush;
        if (!getline(cin, answer)) {
            wait.finish("cancelled");
            throw ActionCancelled();
        }
    }

    const string trimmed = Format::toLower(Xml::trim(answer));

    if (trimmed != "y" && trimmed != "yes") {
        wait.finish("cancelled");
        throw ActionCancelled();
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

string PowerActionRunner::execute(
    SbellClient& client,
    const PowerFamily& own,
    const string& fetchFailure,
    const string& action,
    const string& id,
    bool assumeYes
) {
    LogSpan preparation("action.prepare", LogLevel::Debug, {{"action", action}});
    if (!fetchFailure.empty()) {
        throw BackendFailure(fetchFailure);
    }

    // Row numbers and names resolve within the caller's own list; a
    // UUID-shaped id may name an object in any family, so fetch the
    // others then.
    vector<PowerFamily> others;

    if (ActionTargetResolver::usesGlobalSearch(id)) {
        ActionTargetResolver::FamilyFetch fetched =
            ActionTargetResolver::fetchOtherFamilies(client, own.noun);

        if (!fetched.failureRaw.empty()) {
            throw BackendFailure(fetched.failureRaw);
        }

        others = fetched.families;
    }

    PowerTarget target = ActionTargetResolver::resolve(own, others, id);

    preparation.finish();
    return run(
        client,
        target.noun,
        action,
        target.number,
        target.name,
        target.uuid,
        assumeYes
    );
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
    // UUID is stable; user names and row identifiers are deliberately omitted.
    LogSpan operation("action", LogLevel::Info,
        {{"action", action}, {"family", noun}, {"target_uuid", uuid},
         {"confirmation", assumeYes ? "assume_yes" : "interactive"}});
    try {
        if (!assumeYes && isDestructive(action)) confirm(noun, action, number, name, client.prompts());
    } catch (const ActionCancelled&) {
        operation.finish("cancelled");
        throw;
    }

    string response = client.execute(
        sbell::kModuleVm,
        action,
        buildParams(action, uuid)
    );

    if (!SbellClient::isSuccess(response)) {
        throw BackendFailure(
            "sbell '" + action + "' failed for " + noun + " #"
            + to_string(number) + " '" + name + "':\n"
            + response
        );
    }

    operation.finish("request_succeeded", {{"state_verified", false}});
    return noun + " #" + to_string(number) + " '" + name
        + "' - " + action + " request succeeded (VM state not verified)";
}

}
